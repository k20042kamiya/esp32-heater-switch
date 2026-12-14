// ESP32エアコン自動ON/OFF装置（設計: docs/design.md）
#include <Arduino.h>
#include <Wire.h>

#include "AcRemote.h"
#include "Controller.h"
#include "Logger.h"
#include "RemoteWatcher.h"
#include "StateStore.h"
#include "TempSensor.h"
#include "config.h"

TempSensor tempSensor(Wire);
Controller controller;
AcRemote acRemote;
RemoteWatcher remoteWatcher;
StateStore store;

uint32_t lastMeasureMs = 0;
bool measuredOnce = false;

void handle(Action action, uint32_t nowMs) {
  switch (action) {
    case Action::SendHeatOn: acRemote.sendHeatOn(nowMs); break;
    case Action::SendOff: acRemote.sendOff(nowMs); break;
    case Action::None: break;
  }
  store.saveIfChanged(controller.persisted());
}

void measure(uint32_t nowMs) {
  Action action = Action::None;
  switch (tempSensor.read()) {
    case TempSensor::Result::Ok:
      action = controller.onTemperature(tempSensor.averageC(), nowMs);
      Logger::tick(tempSensor.averageC(), tempSensor.lastC(), controller.state(), action);
      break;
    case TempSensor::Result::Warming:
      Logger::warming(tempSensor.lastC());  // 3回そろうまで判定しない
      break;
    case TempSensor::Result::Failed:
      action = controller.onSensorFailure(nowMs);
      Logger::sensorFailed(controller.state(), action);
      break;
  }
  handle(action, nowMs);
}

void setup() {
  Logger::begin(config::kSerialBaud);

  // loop() が固まったら再起動する（arduino-esp32では標準で無効）
  enableLoopWDT();

  Wire.begin(config::kPinI2cSda, config::kPinI2cScl);
  Wire.setTimeOut(config::kI2cTimeoutMs);  // I2Cの応答待ちで固まらないように

  tempSensor.begin();
  acRemote.begin();
  remoteWatcher.begin();
  store.begin();

  const uint32_t nowMs = millis();
  PersistedState saved;
  const bool restored = store.load(saved);
  if (restored) controller.restore(saved, nowMs);
  Logger::boot(restored, controller.state());
}

void loop() {
  const uint32_t nowMs = millis();

  // 2回目の送信（1秒後）
  acRemote.update(nowMs);

  // リモコンの手動操作はいつ来るか分からないので毎回見る
  ManualOp op;
  if (remoteWatcher.poll(nowMs, acRemote.lastEmitMs(), op)) {
    handle(controller.onManual(op, nowMs), nowMs);
    Logger::manual(op, controller.state());
  }

  // 温度は1分ごと（引き算で判定するので millis() が0に戻っても大丈夫）
  if (!measuredOnce || static_cast<uint32_t>(nowMs - lastMeasureMs) >= config::kMeasureIntervalMs) {
    measuredOnce = true;
    lastMeasureMs = nowMs;
    measure(nowMs);
  }
}
