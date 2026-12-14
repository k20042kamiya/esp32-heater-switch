#include "Controller.h"

Controller::Controller(const ControllerParams& params) : p_(params) {}

void Controller::restore(const PersistedState& saved, uint32_t nowMs) {
  s_ = saved;
  // 異常は再起動後にもう一度検知させる（読めなければ3回でまた異常になり、OFFを送る）
  if (s_.state == State::SensorError) s_.state = s_.errorReturn;
  sendMs_ = nowMs;        // 届いたかの確認は、再起動から30分を数え直す
  pauseStartMs_ = nowMs;  // 一時停止は、再起動から8時間を数え直す（止める側に倒す）
  failCount_ = 0;
  hasTemp_ = false;
}

Action Controller::onTemperature(float tC, uint32_t nowMs) {
  failCount_ = 0;
  lastTempC_ = tC;
  hasTemp_ = true;
  if (s_.state == State::SensorError) {
    // 読めるようになったら、異常の前（または異常中の手動操作を反映した）状態に戻る
    s_.state = s_.errorReturn;
  }
  return evaluate(tC, nowMs);
}

Action Controller::onSensorFailure(uint32_t /*nowMs*/) {
  if (failCount_ < 255) failCount_++;
  if (s_.state == State::SensorError || failCount_ < p_.sensorFailLimit) return Action::None;

  const State prev = s_.state;
  s_.errorReturn = (prev == State::Paused || prev == State::Manual) ? prev : State::HeatOff;
  s_.state = State::SensorError;
  s_.offCheckActive = false;
  // 手動運転中（冷房など）は人が使っているので止めない。それ以外は、実際はついている
  // 可能性があるので、消えているはずの状態でもOFFを送る。
  return prev == State::Manual ? Action::None : Action::SendOff;
}

Action Controller::onManual(ManualOp op, uint32_t nowMs) {
  // 異常中は戻り先にだけ反映する（OFFを送り直したりはしない）
  State& target = (s_.state == State::SensorError) ? s_.errorReturn : s_.state;

  switch (op) {
    case ManualOp::Off:
      target = State::Paused;
      pauseStartMs_ = nowMs;
      break;
    case ManualOp::HeatOn:
      target = State::HeatOn;
      if (hasTemp_) s_.sendTempC = lastTempC_;
      // 人がつけたので、まだ暖まっていなければ「15℃以下に戻った」の送り直しはしない
      s_.wasWarm = hasTemp_ && lastTempC_ >= p_.heatOnAtOrBelowC + p_.deliveredDeltaC;
      break;
    case ManualOp::OtherOn:
      target = State::Manual;
      break;
  }
  // 人が操作したので、自分の送信の確認・再送はやめる
  s_.delivered = true;
  s_.resends = 0;
  s_.offCheckActive = false;
  return Action::None;
}

Action Controller::evaluate(float tC, uint32_t nowMs) {
  switch (s_.state) {
    case State::Paused:
      if (!elapsed(pauseStartMs_, nowMs, p_.manualPauseMs)) return Action::None;
      s_.state = State::HeatOff;
      s_.delivered = true;
      s_.offCheckActive = false;
      // 一時停止が明けたら、そのまま暖房OFF中として判定する
      return evaluate(tC, nowMs);

    case State::Manual:
    case State::SensorError:
      return Action::None;

    case State::HeatOff:
      if (tC <= p_.heatOnAtOrBelowC) return sendHeatOn(tC, nowMs);
      if (s_.offCheckActive) {
        if (tC <= s_.sendTempC - p_.deliveredDeltaC) {
          s_.delivered = true;
          s_.offCheckActive = false;
        } else if (elapsed(sendMs_, nowMs, p_.resendCheckMs)) {
          if (s_.resends < p_.maxResends) {
            s_.resends++;
            sendMs_ = nowMs;
            return Action::SendOff;
          }
          s_.offCheckActive = false;  // 上限に達したら確認をやめる
        }
      }
      return Action::None;

    case State::HeatOn:
      if (tC >= p_.heatOffAtOrAboveC) return sendOff(tC, nowMs);
      if (!s_.delivered && tC >= s_.sendTempC + p_.deliveredDeltaC) {
        s_.delivered = true;
      }
      if (tC >= p_.heatOnAtOrBelowC + p_.deliveredDeltaC) s_.wasWarm = true;
      if (!s_.delivered) {
        if (elapsed(sendMs_, nowMs, p_.resendCheckMs) && s_.resends < p_.maxResends) {
          s_.resends++;
          sendMs_ = nowMs;
          return Action::SendHeatOn;  // 届かなかったとみなして再送
        }
        return Action::None;
      }
      // 一度暖まったあとに15℃以下へ戻った：手で消されたか暖房が止まったので、送り直す
      if (s_.wasWarm && tC <= p_.heatOnAtOrBelowC) return sendHeatOn(tC, nowMs);
      return Action::None;
  }
  return Action::None;
}

Action Controller::sendHeatOn(float tC, uint32_t nowMs) {
  s_.state = State::HeatOn;
  s_.sendTempC = tC;
  s_.resends = 0;
  s_.delivered = false;
  s_.offCheckActive = false;
  s_.wasWarm = false;
  sendMs_ = nowMs;
  return Action::SendHeatOn;
}

Action Controller::sendOff(float tC, uint32_t nowMs) {
  s_.state = State::HeatOff;
  s_.sendTempC = tC;
  s_.resends = 0;
  s_.delivered = false;
  s_.offCheckActive = true;
  s_.wasWarm = false;
  sendMs_ = nowMs;
  return Action::SendOff;
}

const char* toString(State s) {
  switch (s) {
    case State::HeatOff: return "HeatOff";
    case State::HeatOn: return "HeatOn";
    case State::Paused: return "Paused";
    case State::Manual: return "Manual";
    case State::SensorError: return "SensorError";
  }
  return "?";
}

const char* toString(Action a) {
  switch (a) {
    case Action::None: return "None";
    case Action::SendHeatOn: return "SendHeatOn";
    case Action::SendOff: return "SendOff";
  }
  return "?";
}
