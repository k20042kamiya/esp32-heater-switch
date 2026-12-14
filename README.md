# esp32-heater-switch

室温が15℃以下になったらシャープのエアコンを赤外線で暖房ONにし、25℃以上になったら暖房OFFにする装置です。ESP32-DevKitC-32E と DHT20 で動かします。

設計は [docs/design.md](docs/design.md) にまとめています。

## 構成

PlatformIO のプロジェクトです。用途ごとに `lib/` の下に分けています。

| パス | 中身 |
| --- | --- |
| `platformio.ini` | ビルド設定。ESP32コアとライブラリのバージョンはここで固定 |
| `src/main.cpp` | 本体（全部をつなぐ） |
| `lib/config/` | ピン・しきい値・時間などの設定値（`config.h`） |
| `lib/control/` | 状態遷移の判定と温度の平均。Arduinoに依存しないのでPCでテストできる |
| `lib/sensor/` | DHT20から温度を読む |
| `lib/ir/` | エアコンへの送信（`AcRemote`）と、リモコンの監視（`RemoteWatcher`） |
| `lib/storage/` | 状態を Preferences に保存する |
| `lib/logger/` | シリアルへのログ |
| `test/` | `lib/control` のテスト（Unity） |
| `docs/design.md` | 概要設計 |

## 使っているバージョン

| もの | バージョン | 備考 |
| --- | --- | --- |
| プラットフォーム | pioarduino 55.03.39（Arduino-ESP32 3.3.9） | 公式の espressif32 は Arduino コア 3.x 非対応のため、フォーク版を使う |
| IRremoteESP8266 | 2.9.0 | v2.8.6以前はESP32コア3.xでビルドできない |
| DHT20（Rob Tillaart） | 0.3.3 | |

Arduino-ESP32 4.x は、ライブラリが対応しているかを確かめてから上げます。

## 準備

VS Code に PlatformIO の拡張機能を入れるか、CLI を入れます。

```sh
pip install platformio
```

ライブラリやESP32コアは、最初のビルドのときに `platformio.ini` のバージョンで自動的に入ります。

## ビルドと書き込み

```sh
pio run                  # ビルド
pio run -t upload        # 書き込み
pio device monitor       # シリアル（115200bps）
```

書き込みが「Connecting...」で止まるときは、ボードの BOOT ボタンを押しながら書き込みます。

## テスト

```sh
pio test -e native
```

## CI

main 向けの PR と main へのマージで、GitHub Actions が次を実行します（`.github/workflows/ci.yml`）。中身は共通ワークフロー [k20042kamiya/ci-workflows](https://github.com/k20042kamiya/ci-workflows) です。

- テスト（`pio test -e native`）と、実機向けのビルド（`pio run`）。RAM とフラッシュの使用量はジョブのサマリーに出ます
- ワークフローの検査（actionlint、zizmor）と、秘密情報の混入チェック（gitleaks）

main は CI が通らないとマージできません。

## 実機で確かめる前に

- `lib/config/config.h` の `kSharpModel` は仮の値（A907）です。設計書の開発ステップ3で純正リモコンの信号を読み、モデルを特定してから変えてください
- 送る設定（暖房・20℃・風量自動）も、純正リモコンの信号と合わせてください
- ステップ3で `SHARP_AC` と判定されない場合は、設計書の「ライブラリで解読できなかった場合（予備案）」に切り替えます（まだ実装していません）
