// シャープの「暖房ON」「切」の信号を組み立てて送る。1回の送信で、1秒あけて2回出す。
#pragma once

#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Sharp.h>

class AcRemote {
 public:
  AcRemote();

  void begin();

  // 送信を始める（1回目はすぐ、2回目は update() の中で1秒後に出す）
  void sendHeatOn(uint32_t nowMs);
  void sendOff(uint32_t nowMs);

  // loop() から毎回呼ぶ。2回目の送信を millis() で待つ
  void update(uint32_t nowMs);

  // 最後に光った時刻（自分の信号を受信で無視するのに使う）
  uint32_t lastEmitMs() const { return lastEmitMs_; }

 private:
  void emit(uint32_t nowMs);

  IRSharpAc ac_;
  bool secondPending_ = false;
  uint32_t firstMs_ = 0;
  uint32_t lastEmitMs_ = 0;
};
