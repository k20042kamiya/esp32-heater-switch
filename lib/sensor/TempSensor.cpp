#include "TempSensor.h"

TempSensor::Result TempSensor::read() {
  if (dht_.read() != DHT20_OK) return Result::Failed;  // 読めなかった回は平均に入れない
  last_ = dht_.getTemperature();
  if (!avg_.add(last_)) return Result::Failed;         // ありえない値も失敗1回
  return avg_.ready() ? Result::Ok : Result::Warming;
}
