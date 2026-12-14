// DHT20から温度を読み、直近3回の平均を返す
#pragma once

#include <DHT20.h>
#include <Wire.h>

#include "TempAverage.h"

class TempSensor {
 public:
  enum class Result { Ok, Warming, Failed };

  explicit TempSensor(TwoWire& wire) : dht_(&wire) {}

  void begin() { dht_.begin(); }

  // 1回読む。Ok のときだけ averageC() が使える
  Result read();

  float averageC() const { return avg_.average(); }
  float lastC() const { return last_; }

 private:
  DHT20 dht_;
  TempAverage avg_;
  float last_ = 0.0f;
};
