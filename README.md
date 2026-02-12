# M5 AtomS3R AI Voice Chat Device

M5Stack AtomS3R + ATOMIC Echo Baseを使った、スタンドアロンで動作するAI会話デバイスです。

ボタンを押して話しかけると、AIが日本語で応答します。

## 機能

### 音声認識（Deepgram WebSocket）
- リアルタイムストリーミングで高速認識
- VAD（Voice Activity Detection）で無音検出・自動録音停止
- 認識精度98-100%（Nova-2モデル）

### AI会話（OpenAI GPT-4o-mini）
- ストリーミングAPIで低遅延応答
- 文単位でリアルタイム音声出力
- 自然な日本語会話

### 音声合成（AquesTalk-ESP32）
- デバイス組み込みで完全オフライン動作
- 漢字・ひらがな直接入力対応（辞書内蔵）

### パフォーマンス
| 項目 | 値 |
|-----|-----|
| 最初の音声出力まで | 約15.7秒 |
| 音声認識時間 | 約12.8秒 |
| コスト | 約0.1円/回 |
| メモリ使用量 | Flash 80.1%, RAM 15.2% |

## 必要なもの

### ハードウェア
- M5Stack AtomS3R (ESP32-S3)
- ATOMIC Echo Base（スピーカー・マイク内蔵）
- USB-Cケーブル

### ソフトウェア・サービス
- PlatformIO IDE（VS Code拡張推奨）
- OpenAI APIキー（[取得](https://platform.openai.com/api-keys)）
- Deepgram APIキー（[取得](https://console.deepgram.com/)、$200無料クレジット付き）
- AquesTalk-ESP32ライブラリ（[ダウンロード](https://www.a-quest.com/products/aquestalk_esp32.html)）

## セットアップ

### 1. AquesTalk-ESP32ライブラリの配置

[AQUEST公式サイト](https://www.a-quest.com/products/aquestalk_esp32.html)からESP32-S3用SDKをダウンロードし、以下の構成で配置：

```
lib/aquestalk-esp32_s/
└── src/
    ├── esp32s3/
    │   ├── libaquestalk_s.a    # ESP32-S3用静的ライブラリ
    │   └── aquestalk.h
    └── aqdic_m_l.h              # 漢字辞書データ
```

> **注意**: ESP32-S3用（`libaquestalk_s.a`）を使用してください。ESP32オリジナル用では動作しません。

漢字辞書データ（`aqdic_m_l.h`）はSDK同梱の `aqdic_m.bin` から生成が必要です：

```bash
xxd -i aqdic_m.bin aqdic_m_l.h
```

生成後、ファイル1行目を以下に書き換えてください：

```cpp
alignas(4) static constexpr uint8_t aqdic_m_bin[] = {
```

詳しい手順は[AquesTalk ESP32実装記事（Zenn）](https://zenn.dev/aoya_uta/articles/44faca65380004)を参照してください。

### 2. 設定ファイルの作成

`include/config.h.example`を`include/config.h`にコピーして編集：

```cpp
#define WIFI_SSID "your_wifi_network"
#define WIFI_PASSWORD "your_wifi_password"
#define OPENAI_API_KEY "sk-proj-..."
#define DEEPGRAM_API_KEY "your_deepgram_key"
```

> `config.h`は`.gitignore`に含まれており、Gitにコミットされません。

### 3. ビルドとアップロード

```bash
# ビルド
pio run

# アップロード
pio run --target upload

# シリアルモニター
pio device monitor
```

### 4. ArduinoWebsocketsパッチ（自動適用）

Deepgram WebSocket接続に必要なライブラリパッチは、ビルド時に自動適用されます。手動での対応は不要です。

パッチの詳細や、自動適用が失敗した場合の手動手順は [docs/PATCH_INSTRUCTIONS.md](docs/PATCH_INSTRUCTIONS.md) を参照してください。

## 使い方

### 基本操作

1. **起動**: USB接続で自動初期化、「準備完了」と音声案内
2. **録音**: ボタンを押す → LED赤点灯 → 話しかける
3. **認識**: 2秒無音で自動停止（または最大10秒）→ LED黄点灯
4. **応答**: AIが応答生成 → LED青点灯 → 音声再生
5. **待機**: LED緑点灯 → 次の録音待ち

### LED表示

| 色 | 状態 |
|----|------|
| 緑 | 待機中 |
| 赤 | 録音中 |
| 黄 | 処理中 |
| 青 | 音声再生中 |
| 紫 | エラー |

### エラー時

LED紫点灯、「エラーが発生しました」と音声案内。ボタンを押してリトライ。

## 技術的な選択

このプロジェクトで採用した技術と、その理由です。

### なぜDeepgram？（音声認識）

| 比較項目 | Deepgram | OpenAI Whisper API |
|---------|----------|-------------------|
| 方式 | WebSocketストリーミング | REST（録音完了後送信） |
| 速度 | リアルタイム | 録音後一括処理 |
| 結果 | **53%高速化**（17.9秒→8.5秒） | - |

WebSocketで音声を送信しながら認識結果を受け取れるため、体感速度が大幅に向上。

### なぜAquesTalk？（音声合成）

| 比較項目 | AquesTalk-ESP32 | クラウドTTS |
|---------|-----------------|------------|
| 動作 | オフライン（デバイス内） | オンライン |
| 遅延 | なし | ネットワーク遅延あり |
| コスト | 無料（個人利用） | 従量課金 |
| 日本語 | 漢字直接入力可 | - |

組み込みで動作するため、ネットワーク遅延なしで即座に発話開始できる。

### なぜStreaming API？（AI応答）

通常のAPIは応答全体を待つ必要があるが、Streaming APIは生成途中からトークンを受け取れる。文単位で音声合成を開始することで、最初の発話までの時間を短縮。

## トラブルシューティング

### ビルドエラー: AquesTalkライブラリが見つからない
- `lib/aquestalk-esp32_s/`にライブラリが配置されているか確認
- ESP32-S3用（`libaquestalk_s.a`）を使用しているか確認

### WiFi接続失敗
- SSIDとパスワードが正しいか確認
- 2.4GHz帯のWiFiを使用（5GHzは非対応）

### Deepgram接続エラー
- ビルドログで`[PATCHED]`または`[OK] already patched`が表示されているか確認
- `[WARN]`が表示されている場合は手動パッチが必要（[手順](docs/PATCH_INSTRUCTIONS.md)）
- APIキーが正しいか確認

### 録音できない
- ATOMIC Echo Baseが正しく接続されているか確認
- シリアルログでM5.Micの初期化状態を確認

## プロジェクト構造

```
m5-atoms3r-voice-chat/
├── src/
│   ├── main.cpp               # メインアプリケーション
│   ├── AudioRecorder.cpp      # 録音処理
│   ├── DeepgramAPIClient.cpp  # 音声認識（WebSocket）
│   ├── ChatAPIClient.cpp      # AI会話（Streaming）
│   └── AquesTalkTTS.cpp       # 音声合成
├── include/
│   ├── config.h.example       # 設定テンプレート
│   └── *.h                    # ヘッダーファイル
├── lib/
│   └── aquestalk-esp32_s/     # AquesTalkライブラリ（要配置）
├── docs/
│   ├── hardware/              # ハードウェア情報
│   └── PATCH_INSTRUCTIONS.md  # パッチ手順
├── platformio.ini
├── LICENSE
└── README.md
```

## 関連ドキュメント

- [TODO.md](TODO.md) - 開発履歴・完了項目
- [DECISIONS.md](DECISIONS.md) - 技術的意思決定ログ
- [docs/hardware/](docs/hardware/) - ハードウェア仕様・セットアップ

## 参考資料

- [AquesTalk-ESP32実装記事](https://zenn.dev/aoya_uta/articles/44faca65380004)
- [M5Unified公式ドキュメント](https://github.com/m5stack/M5Unified)
- [ATOM S3R仕様](https://docs.m5stack.com/en/core/AtomS3R)
- [Deepgram API](https://developers.deepgram.com/)

## ライセンス

MIT License（[LICENSE](LICENSE)参照）

**注意**: AquesTalk-ESP32は商用ライブラリです。
- 評価版: 「ナ行、マ行」→「ヌ」の制限あり
- 本格利用には[AQUEST](https://www.a-quest.com/)からライセンス購入が必要
