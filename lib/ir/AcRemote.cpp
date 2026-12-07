#include "AcRemote.h"

#include "config.h"

AcRemote::AcRemote() : ac_(config::kPinIrSend) {}

void AcRemote::begin() {
  ac_.begin();
  ac_.setModel(static_cast<sharp_ac_remote_model_t>(config::kSharpModel));
}

void AcRemote::sendHeatOn(uint32_t nowMs) {
  ac_.setMode(kSharpAcHeat);
  ac_.setTemp(config::kHeatSetpointC);
  ac_.setFan(kSharpAcFanAuto);
  // シャープは「電源ON」と「設定変更」で中身が違う。消えている状態からつける信号にする
  ac_.setPower(true, false);
  emit(nowMs);
}

void AcRemote::sendOff(uint32_t nowMs) {
  ac_.setPower(false);
  emit(nowMs);
}

void AcRemote::update(uint32_t nowMs) {
  if (secondPending_ && static_cast<uint32_t>(nowMs - firstMs_) >= config::kBurstGapMs) {
    secondPending_ = false;
    ac_.send();
    lastEmitMs_ = nowMs;
  }
}

void AcRemote::emit(uint32_t nowMs) {
  ac_.send();
  firstMs_ = nowMs;
  lastEmitMs_ = nowMs;
  secondPending_ = true;
}
