// 温度・状態・送信・手動操作をシリアルに出す
#pragma once

#include <Arduino.h>

#include "Controller.h"

class Logger {
 public:
  static void begin(uint32_t baud) { Serial.begin(baud); }

  static void boot(bool restored, State s) {
    Serial.printf("[boot] state=%s (%s)\n", toString(s), restored ? "restored" : "default");
  }

  static void tick(float avgC, float lastC, State s, Action a) {
    Serial.printf("[tick] avg=%.2fC last=%.2fC state=%s action=%s\n", avgC, lastC,
                  toString(s), toString(a));
  }

  static void warming(float lastC) { Serial.printf("[tick] warming up, last=%.2fC\n", lastC); }

  static void sensorFailed(State s, Action a) {
    Serial.printf("[tick] sensor read failed state=%s action=%s\n", toString(s), toString(a));
  }

  static void manual(ManualOp op, State s) {
    const char* name = op == ManualOp::Off ? "Off" : op == ManualOp::HeatOn ? "HeatOn" : "OtherOn";
    Serial.printf("[remote] manual=%s -> state=%s\n", name, toString(s));
  }
};
