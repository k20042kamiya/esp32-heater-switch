#include "RemoteWatcher.h"

#include "config.h"

RemoteWatcher::RemoteWatcher()
    // エアコンの信号は約210個あるので、標準の100では入りきらない
    : irrecv_(config::kPinIrRecv, config::kIrCaptureBufferSize, config::kIrTimeoutMs, true),
      // ピン番号は使わない（begin() を呼ばないので送信もしない）
      decoder_(config::kPinIrSend) {}

void RemoteWatcher::begin() { irrecv_.enableIRIn(); }

bool RemoteWatcher::poll(uint32_t nowMs, uint32_t lastOwnEmitMs, ManualOp& op) {
  if (!irrecv_.decode(&results_)) return false;

  bool found = false;
  const bool ownSignal =
      static_cast<uint32_t>(nowMs - lastOwnEmitMs) < config::kIgnoreOwnSignalMs;

  // あふれた信号・テレビなどほかのリモコン・自分の送信は無視する
  if (!results_.overflow && results_.decode_type == SHARP_AC && !ownSignal) {
    decoder_.setRaw(results_.state);
    const stdAc::state_t s = decoder_.toCommon();
    if (!s.power) {
      op = ManualOp::Off;
    } else if (s.mode == stdAc::opmode_t::kHeat) {
      op = ManualOp::HeatOn;
    } else {
      op = ManualOp::OtherOn;  // 冷房・除湿・送風など
    }
    found = true;
  }
  irrecv_.resume();
  return found;
}
