// 受信モジュールで純正リモコンの信号を拾い、手動操作（切・暖房ON・それ以外のON）を読み取る
#pragma once

#include <IRrecv.h>
#include <IRremoteESP8266.h>
#include <ir_Sharp.h>

#include "Controller.h"

class RemoteWatcher {
 public:
  RemoteWatcher();

  void begin();

  // loop() から毎回呼ぶ。手動操作を拾ったら true を返し、op に入れる。
  // lastOwnEmitMs から3秒以内に拾った信号は、自分の送信として無視する。
  bool poll(uint32_t nowMs, uint32_t lastOwnEmitMs, ManualOp& op);

 private:
  IRrecv irrecv_;
  IRSharpAc decoder_;  // 中身を読むためだけに使う（送信はしない）
  decode_results results_;
};
