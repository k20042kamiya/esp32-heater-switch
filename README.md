# esp32-heater-switch

室温が15℃以下になったらシャープのエアコンを赤外線で暖房ONにし、25℃以上になったら暖房OFFにする装置です。ESP32-DevKitC-32E と DHT20 で動かします。

設計は [docs/design.md](docs/design.md) にまとめています。

## 構成

| パス | 中身 |
| --- | --- |
| `firmware/` | ESP32のスケッチ（arduino-cli / Arduino IDE でビルド） |
| `firmware/config.h` | ピン・しきい値・時間などの設定値 |
| `test/` | Controller（状態遷移）と温度の平均のテスト。PC上で動く |
| `docs/design.md` | 概要設計 |

## 必要なもの

- arduino-cli（または Arduino IDE 2）
- ESP32コア（`esp32:esp32`、3.x）
- ライブラリ
  - IRremoteESP8266 **v2.9.0以上**（v2.8.6以前はESP32コア3.xでビルドできない）
  - DHT20（Rob Tillaart）

## ビルドと書き込み

```sh
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install "IRremoteESP8266@2.9.0" "DHT20"

arduino-cli compile firmware
arduino-cli upload -p <ポート> firmware
arduino-cli monitor -p <ポート> -c baudrate=115200
```

書き込みが「Connecting...」で止まるときは、ボードの BOOT ボタンを押しながら書き込みます。

## テスト

```sh
make -C test
```

## 実機で確かめる前に

- `firmware/config.h` の `kSharpModel` は仮の値（A907）です。設計書の開発ステップ3で純正リモコンの信号を読み、モデルを特定してから変えてください
- 送る設定（暖房・20℃・風量自動）も、純正リモコンの信号と合わせてください
- ステップ3で `SHARP_AC` と判定されない場合は、設計書の「ライブラリで解読できなかった場合（予備案）」に切り替えます（まだ実装していません）
