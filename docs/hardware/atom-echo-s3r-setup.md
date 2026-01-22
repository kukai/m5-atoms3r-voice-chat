# Atom Echo S3R はじめに

## 概要

このガイドでは、M5Stack Atom Echo S3Rの基本的な使い方とセットアップ方法について説明します。

## 必要なもの

### ハードウェア

- M5Stack Atom Echo S3R 本体
- USB-Cケーブル
- PC（開発用）

### ソフトウェア

以下のいずれかの開発環境：
- [Arduino IDE](https://www.arduino.cc/en/software)（推奨バージョン: 2.0以降）
- [UiFlow2](https://uiflow2.m5stack.com/)（ビジュアルプログラミング）
- [PlatformIO](https://platformio.org/)
- ESP-IDF

## セットアップ手順

### 1. 開発環境の準備

#### Arduino IDE を使用する場合

1. Arduino IDEをインストール
2. ボードマネージャーからESP32ボードサポートを追加
   - `ファイル` → `環境設定` → `追加のボードマネージャのURL`に以下を追加:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. `ツール` → `ボード` → `ボードマネージャ`から`ESP32`を検索してインストール
4. M5Stack ライブラリをインストール
   - `スケッチ` → `ライブラリをインクルード` → `ライブラリを管理`
   - "M5Unified"を検索してインストール

#### UiFlow2 を使用する場合

1. [UiFlow2 Webサイト](https://uiflow2.m5stack.com/)にアクセス
2. デバイスをUSB接続
3. ブラウザベースのビジュアルプログラミング環境を使用

### 2. デバイスの接続

1. USB-Cケーブルを使ってAtom Echo S3RをPCに接続
2. デバイスドライバが自動的にインストールされることを確認
3. シリアルポートを確認（Arduino IDEの`ツール` → `ポート`）

### 3. 最初のプログラム

#### 基本的なテストプログラム（Arduino）

```cpp
#include <M5Unified.h>

void setup() {
    M5.begin();
    Serial.begin(115200);
    Serial.println("Atom Echo S3R - Ready!");
}

void loop() {
    M5.update();
    delay(100);
}
```

## 基本的な機能

### 音声録音

```cpp
// 音声録音の基本例（実装詳細は別途参照）
// ES8311コーデックとMEMSマイクを使用した録音
```

### 音声再生

```cpp
// 音声再生の基本例（実装詳細は別途参照）
// NS4150Bアンプとスピーカーを使用した再生
```

### Wi-Fi接続

```cpp
#include <WiFi.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

void setup() {
    M5.begin();
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
}
```

## よくある使用例

### 1. AI音声アシスタント

- ChatGPTやGeminiとの連携
- ローカルLLMの使用
- Home Assistantとの統合

### 2. スマートホーム制御

- 音声コマンドによるIoTデバイス制御
- MQTTプロトコルを使用したデバイス連携

### 3. 音声認識

- Whisper APIの使用
- Google Speech-to-Textとの連携
- ローカル音声認識エンジン

## トラブルシューティング

### デバイスが認識されない

1. USB-Cケーブルを確認（データ転送対応のものを使用）
2. ドライバの再インストール
3. 別のUSBポートを試す

### コンパイルエラー

1. ボード設定を確認
   - ボード: "ESP32S3 Dev Module"
   - Flash Size: "8MB"
   - PSRAM: "OPI PSRAM"
2. ライブラリのバージョンを確認
3. Arduino ESP32コアを最新版に更新

### 音声が出ない

1. スピーカー接続を確認
2. ボリューム設定を確認
3. ES8311の初期化コードを確認

## 次のステップ

1. 公式サンプルコードを試す
2. オーディオコーデックの詳細設定を学ぶ
3. 音声認識APIとの連携を実装する
4. カスタムプロジェクトを開発する

## 参考リソース

- [M5Stack公式ドキュメント](https://docs.m5stack.com/en/core/Atom_EchoS3R)
- [Arduino ESP32 API リファレンス](https://espressif-docs.readthedocs-hosted.com/projects/arduino-esp32/)
- [M5Stack コミュニティフォーラム](https://community.m5stack.com/)
- [ESP32-S3 データシート](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)

## サンプルプロジェクト

今後、以下のサンプルプロジェクトを追加予定：
- [ ] 基本的な音声録音・再生
- [ ] Whisper APIを使った音声認識
- [ ] OpenAI APIを使った音声アシスタント
- [ ] Home Assistantとの連携
- [ ] MQTTを使ったスマートホーム制御
