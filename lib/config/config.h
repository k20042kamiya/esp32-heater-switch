// 設定値はすべてここにまとめる（docs/design.md「制御仕様」）
#pragma once

#include <stdint.h>

namespace config {

// ---- ピン ----
constexpr uint8_t kPinI2cSda = 33;
constexpr uint8_t kPinI2cScl = 32;
constexpr uint8_t kPinIrRecv = 26;
constexpr uint8_t kPinIrSend = 25;

// ---- しきい値 ----
constexpr float kHeatOnAtOrBelowC = 15.0f;   // これ以下で暖房ON
constexpr float kHeatOffAtOrAboveC = 25.0f;  // これ以上で暖房OFF
constexpr float kMinValidC = -20.0f;         // これ未満は読み取り失敗扱い
constexpr float kMaxValidC = 50.0f;          // これ超は読み取り失敗扱い

// ---- 時間 ----
constexpr uint32_t kMeasureIntervalMs = 60UL * 1000UL;          // 測定間隔
constexpr uint32_t kResendCheckMs = 30UL * 60UL * 1000UL;       // 届いたかの確認
constexpr uint32_t kManualPauseMs = 8UL * 60UL * 60UL * 1000UL; // 手動OFF後の一時停止
constexpr uint32_t kBurstGapMs = 1000;                          // 2回送るときの間隔
constexpr uint32_t kIgnoreOwnSignalMs = 3000;                   // 自分の送信を無視する時間

// ---- 回数・幅 ----
constexpr uint8_t kAverageSamples = 3;     // 直近何回の平均で判定するか
constexpr uint8_t kSensorFailLimit = 3;    // 何回続けて失敗したら異常か
constexpr uint8_t kMaxResends = 2;         // 再送の上限
constexpr float kDeliveredDeltaC = 1.0f;   // 届いたとみなす温度変化

// ---- 送る内容（ステップ3で純正リモコンに合わせる） ----
constexpr uint8_t kHeatSetpointC = 20;
// IRSharpAc のモデル。ステップ3で特定した値に変える（1:A907, 2:A705, 3:A903）
constexpr uint8_t kSharpModel = 1;

// ---- 受信 ----
constexpr uint16_t kIrCaptureBufferSize = 1024;  // エアコンの信号は約210個
constexpr uint8_t kIrTimeoutMs = 50;

// ---- その他 ----
constexpr uint16_t kI2cTimeoutMs = 100;
constexpr uint32_t kSerialBaud = 115200;

}  // namespace config
