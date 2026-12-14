// 直近N回の平均を持つ。Arduinoに依存しないので、PC上でテストできる。
#pragma once

#include <stdint.h>

#include "config.h"

class TempAverage {
 public:
  // 読めた値を足す。範囲外の値は足さずに false を返す（失敗1回として扱う）
  bool add(float tC) {
    if (tC < config::kMinValidC || tC > config::kMaxValidC) return false;
    buf_[next_] = tC;
    next_ = (next_ + 1) % config::kAverageSamples;
    if (count_ < config::kAverageSamples) count_++;
    return true;
  }

  // 起動直後は、そろうまで判定しない
  bool ready() const { return count_ >= config::kAverageSamples; }

  float average() const {
    float sum = 0.0f;
    for (uint8_t i = 0; i < count_; i++) sum += buf_[i];
    return count_ ? sum / count_ : 0.0f;
  }

 private:
  float buf_[config::kAverageSamples] = {};
  uint8_t next_ = 0;
  uint8_t count_ = 0;
};
