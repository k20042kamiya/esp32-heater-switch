// Controller と TempAverage のテスト（PC上で実行する）
//   make -C test
#include <cstdio>
#include <vector>

#include "../firmware/Controller.h"
#include "../firmware/TempAverage.h"

static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond)                                                    \
  do {                                                                 \
    g_checks++;                                                        \
    if (!(cond)) {                                                     \
      g_failed++;                                                      \
      std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
    }                                                                  \
  } while (0)

#define TEST(name) static void name()
#define RUN(name)                      \
  do {                                 \
    std::printf("%s\n", #name);        \
    name();                            \
  } while (0)

constexpr uint32_t kMin = 60UL * 1000UL;

// 温度の並びを1分ごとに渡し、送った信号を集める
static std::vector<Action> feed(Controller& c, const std::vector<float>& temps, uint32_t& now) {
  std::vector<Action> sent;
  for (float t : temps) {
    now += kMin;
    Action a = c.onTemperature(t, now);
    if (a != Action::None) sent.push_back(a);
  }
  return sent;
}

TEST(sends_on_and_off_once_each) {
  Controller c;
  uint32_t now = 0;
  auto sent = feed(c, {16, 15, 14, 18, 22, 25, 26, 20}, now);
  CHECK(sent.size() == 2);
  CHECK(sent[0] == Action::SendHeatOn);
  CHECK(sent[1] == Action::SendOff);
  CHECK(c.state() == State::HeatOff);
}

TEST(resends_on_when_temperature_does_not_rise_and_stops_at_two) {
  Controller c;
  uint32_t now = 0;
  CHECK(c.onTemperature(14, now += kMin) == Action::SendHeatOn);
  int resends = 0;
  for (int i = 0; i < 200; i++) {  // 200分間、温度が動かない
    if (c.onTemperature(14, now += kMin) == Action::SendHeatOn) resends++;
  }
  CHECK(resends == 2);
}

TEST(no_resend_when_temperature_rose) {
  Controller c;
  uint32_t now = 0;
  CHECK(c.onTemperature(14, now += kMin) == Action::SendHeatOn);
  auto sent = feed(c, std::vector<float>(60, 15.5f), now);  // +1.5℃で効いている
  CHECK(sent.empty());
}

TEST(resends_on_when_back_to_15_after_warming_up) {
  Controller c;
  uint32_t now = 0;
  CHECK(c.onTemperature(14, now += kMin) == Action::SendHeatOn);
  auto sent = feed(c, {17, 19, 20, 18, 16, 15}, now);  // 暖まったあと15℃に戻った
  CHECK(sent.size() == 1);
  CHECK(sent[0] == Action::SendHeatOn);
}

TEST(resends_off_when_temperature_does_not_drop) {
  ControllerParams p;
  Controller c(p);
  uint32_t now = 0;
  c.onManual(ManualOp::HeatOn, now);
  CHECK(c.onTemperature(25, now += kMin) == Action::SendOff);
  int resends = 0;
  for (int i = 0; i < 200; i++) {
    if (c.onTemperature(25.5f, now += kMin) == Action::SendOff) resends++;
  }
  CHECK(resends == 2);
}

TEST(manual_off_pauses_auto_on_for_8_hours) {
  Controller c;
  uint32_t now = 0;
  c.onManual(ManualOp::Off, now);
  CHECK(c.state() == State::Paused);
  // 8時間未満は15℃以下でもつけない
  auto sent = feed(c, std::vector<float>(8 * 60 - 1, 10), now);
  CHECK(sent.empty());
  // 8時間たったらつける
  CHECK(c.onTemperature(10, now += kMin) == Action::SendHeatOn);
}

TEST(manual_heat_on_is_not_overridden_while_cold) {
  Controller c;
  uint32_t now = 0;
  c.onTemperature(14, now += kMin);   // 自動ONを送る
  c.onManual(ManualOp::Off, now);     // 人が消す
  c.onManual(ManualOp::HeatOn, now);  // 人が自分でつける（まだ14℃）
  auto sent = feed(c, {14, 14.5f, 15}, now);
  CHECK(sent.empty());
  CHECK(c.state() == State::HeatOn);
}

TEST(manual_cooling_stops_auto_control) {
  Controller c;
  uint32_t now = 0;
  c.onManual(ManualOp::OtherOn, now);
  CHECK(c.state() == State::Manual);
  auto sent = feed(c, {30, 10, 30}, now);
  CHECK(sent.empty());
}

TEST(sensor_error_sends_off_except_in_manual_mode) {
  {
    Controller c;  // 暖房OFF中でも送る
    uint32_t now = 0;
    CHECK(c.onSensorFailure(now) == Action::None);
    CHECK(c.onSensorFailure(now) == Action::None);
    CHECK(c.onSensorFailure(now) == Action::SendOff);
    CHECK(c.state() == State::SensorError);
    CHECK(c.onSensorFailure(now) == Action::None);  // 送るのは1回だけ
  }
  {
    Controller c;  // 一時停止中でも送る
    c.onManual(ManualOp::Off, 0);
    c.onSensorFailure(0);
    c.onSensorFailure(0);
    CHECK(c.onSensorFailure(0) == Action::SendOff);
  }
  {
    Controller c;  // 手動運転中（冷房など）は送らない
    c.onManual(ManualOp::OtherOn, 0);
    c.onSensorFailure(0);
    c.onSensorFailure(0);
    CHECK(c.onSensorFailure(0) == Action::None);
    CHECK(c.state() == State::SensorError);
  }
}

TEST(sensor_error_recovers_to_previous_or_manual_state) {
  {
    Controller c;
    uint32_t now = 0;
    c.onTemperature(14, now += kMin);  // 暖房ON中
    for (int i = 0; i < 3; i++) c.onSensorFailure(now);
    // 読めたら暖房OFF中に戻り、15℃以下なのでまたつける
    CHECK(c.onTemperature(14, now += kMin) == Action::SendHeatOn);
  }
  {
    Controller c;
    uint32_t now = 0;
    for (int i = 0; i < 3; i++) c.onSensorFailure(now);
    c.onManual(ManualOp::OtherOn, now);  // 異常の間に冷房をつけた
    CHECK(c.onTemperature(30, now += kMin) == Action::None);
    CHECK(c.state() == State::Manual);
  }
}

TEST(failures_reset_after_a_good_reading) {
  Controller c;
  uint32_t now = 0;
  c.onSensorFailure(now);
  c.onSensorFailure(now);
  c.onTemperature(20, now += kMin);
  CHECK(c.onSensorFailure(now) == Action::None);
  CHECK(c.state() == State::HeatOff);
}

TEST(restore_restarts_pause_from_boot) {
  Controller c;
  uint32_t now = 1000;
  c.onManual(ManualOp::Off, now);
  PersistedState saved = c.persisted();

  Controller rebooted;
  uint32_t boot = 5;
  rebooted.restore(saved, boot);
  CHECK(rebooted.state() == State::Paused);
  uint32_t t = boot;
  auto sent = feed(rebooted, std::vector<float>(8 * 60 - 1, 10), t);
  CHECK(sent.empty());
}

TEST(millis_wraparound_is_handled) {
  Controller c;
  uint32_t now = 0xFFFFFFFFu - 10 * kMin;  // 0に戻る直前
  CHECK(c.onTemperature(14, now += kMin) == Action::SendHeatOn);
  int resends = 0;
  for (int i = 0; i < 40; i++) {  // 途中で0に戻る
    if (c.onTemperature(14, now += kMin) == Action::SendHeatOn) resends++;
  }
  CHECK(resends == 1);  // 30分後に1回だけ
}

TEST(average_waits_for_three_and_skips_invalid) {
  TempAverage a;
  CHECK(a.add(10));
  CHECK(!a.ready());
  CHECK(!a.add(60));   // 範囲外は足さない
  CHECK(!a.add(-30));
  CHECK(a.add(12));
  CHECK(!a.ready());
  CHECK(a.add(14));
  CHECK(a.ready());
  CHECK(a.average() == 12.0f);
  CHECK(a.add(16));  // 一番古い10が抜ける
  CHECK(a.average() == 14.0f);
}

int main() {
  RUN(sends_on_and_off_once_each);
  RUN(resends_on_when_temperature_does_not_rise_and_stops_at_two);
  RUN(no_resend_when_temperature_rose);
  RUN(resends_on_when_back_to_15_after_warming_up);
  RUN(resends_off_when_temperature_does_not_drop);
  RUN(manual_off_pauses_auto_on_for_8_hours);
  RUN(manual_heat_on_is_not_overridden_while_cold);
  RUN(manual_cooling_stops_auto_control);
  RUN(sensor_error_sends_off_except_in_manual_mode);
  RUN(sensor_error_recovers_to_previous_or_manual_state);
  RUN(failures_reset_after_a_good_reading);
  RUN(restore_restarts_pause_from_boot);
  RUN(millis_wraparound_is_handled);
  RUN(average_waits_for_three_and_skips_invalid);
  std::printf("\n%d checks, %d failed\n", g_checks, g_failed);
  return g_failed == 0 ? 0 : 1;
}
