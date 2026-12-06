// 状態遷移の判定だけを受け持つ。Arduinoに依存しないので、PC上でテストできる。
#pragma once

#include <stdint.h>

#include "config.h"

enum class State : uint8_t {
  HeatOff = 0,      // 暖房OFF中
  HeatOn = 1,       // 暖房ON中
  Paused = 2,       // 一時停止（手動OFFのあと）
  Manual = 3,       // 手動運転中（冷房など）
  SensorError = 4,  // センサー異常
};

enum class Action : uint8_t {
  None = 0,
  SendHeatOn,
  SendOff,
};

enum class ManualOp : uint8_t {
  Off,      // リモコンで切
  HeatOn,   // リモコンで暖房をつけた
  OtherOn,  // リモコンで冷房・除湿・送風などをつけた
};

struct ControllerParams {
  float heatOnAtOrBelowC = config::kHeatOnAtOrBelowC;
  float heatOffAtOrAboveC = config::kHeatOffAtOrAboveC;
  uint32_t resendCheckMs = config::kResendCheckMs;
  uint32_t manualPauseMs = config::kManualPauseMs;
  uint8_t sensorFailLimit = config::kSensorFailLimit;
  uint8_t maxResends = config::kMaxResends;
  float deliveredDeltaC = config::kDeliveredDeltaC;
};

// 電源が切れても残す情報。時刻（millis）は再起動で意味がなくなるので持たない。
struct PersistedState {
  State state = State::HeatOff;
  State errorReturn = State::HeatOff;  // センサー異常から戻る先
  float sendTempC = 0.0f;              // 最後に送ったときの温度
  uint8_t resends = 0;                 // 再送した回数
  bool delivered = true;               // 送った信号が効いたと確認できたか
  bool offCheckActive = false;         // 自動OFFのあと、届いたかを見ている途中か
  bool wasWarm = false;                // 暖房ON中に、ONの温度＋1℃以上まで暖まったことがあるか

  bool operator==(const PersistedState& o) const {
    return state == o.state && errorReturn == o.errorReturn &&
           sendTempC == o.sendTempC && resends == o.resends &&
           delivered == o.delivered && offCheckActive == o.offCheckActive &&
           wasWarm == o.wasWarm;
  }
  bool operator!=(const PersistedState& o) const { return !(*this == o); }
};

class Controller {
 public:
  explicit Controller(const ControllerParams& params = ControllerParams());

  // 再起動後に保存しておいた状態を戻す。時間は now から数え直す。
  void restore(const PersistedState& saved, uint32_t nowMs);

  // 平均温度が出たとき（1分ごと）
  Action onTemperature(float avgC, uint32_t nowMs);

  // 温度が読めなかったとき（1分ごと）
  Action onSensorFailure(uint32_t nowMs);

  // リモコンの手動操作を拾ったとき（いつでも）
  Action onManual(ManualOp op, uint32_t nowMs);

  State state() const { return s_.state; }
  const PersistedState& persisted() const { return s_; }

 private:
  Action evaluate(float tC, uint32_t nowMs);
  Action sendHeatOn(float tC, uint32_t nowMs);
  Action sendOff(float tC, uint32_t nowMs);
  bool elapsed(uint32_t sinceMs, uint32_t nowMs, uint32_t intervalMs) const {
    return static_cast<uint32_t>(nowMs - sinceMs) >= intervalMs;  // 49日の巻き戻りに強い
  }

  ControllerParams p_;
  PersistedState s_;
  uint32_t sendMs_ = 0;
  uint32_t pauseStartMs_ = 0;
  uint8_t failCount_ = 0;
  float lastTempC_ = 0.0f;
  bool hasTemp_ = false;
};

const char* toString(State s);
const char* toString(Action a);
