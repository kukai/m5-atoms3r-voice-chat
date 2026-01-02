# M5 AtomS3R AI Talk Device

M5Stack AtomS3R + ATOMIC Echo Baseを使ったAI会話デバイス（Phase 1B+: ストリーミング最適化版）

## 現在の状態

**✅ Phase 1B+: Deepgram WebSocket STT + Streaming Chat - 完成！**

### ビルド状況
- ✅ コンパイル成功 (Flash: 80.1%, RAM: 15.2%)
- ✅ 依存関係解決済み
- ✅ デバイステスト成功

### 完了項目
- [x] **Day 1: AquesTalk-ESP32 TTS動作確認** ✅
  - [x] 漢字/ひらがな直接入力対応（辞書組み込み）
- [x] **Phase 1A: オンデバイスSTT実装** ✅
  - [x] WiFi接続処理
  - [x] 録音処理実装（AudioRecorder、16kHz mono）
  - [x] WhisperAPIClient実装（multipart/form-data）
  - [x] AquesTalk TTS統合（日本語音声合成）
  - [x] 状態管理（IDLE/RECORDING/PROCESSING/SPEAKING/ERROR）
  - [x] LED表示による状態可視化
  - [x] エラーハンドリング
- [x] **Phase 1A+: Chat機能追加** ✅ (2024-12-22)
  - [x] ChatAPIClient実装（GPT-4o-mini）
  - [x] 自然な日本語会話応答
  - [x] エコーモード → 会話モード
  - [x] システムプロンプト設定
  - [x] デバイステスト成功
- [x] **Phase 1B: Chat Streaming最適化** ✅ (2026-01-01)
  - [x] OpenAI Streaming API統合（SSE）
  - [x] インクリメンタルTTS再生（文単位）
  - [x] 応答速度改善（25秒 → 約13秒）
- [x] **Phase 1B+: Deepgram WebSocket STT** ✅ (2026-01-01)
  - [x] DeepgramAPIClient実装（WebSocket）
  - [x] ArduinoWebsocketsライブラリパッチ適用
  - [x] STT速度大幅改善（17.9秒 → 8.5秒、53%削減）
  - [x] VAD（Voice Activity Detection）実装
  - [x] 録音時間延長（5秒 → 10秒、VADで自動停止）
  - [x] 非ブロッキング録音実装
  - [x] エンドツーエンド最適化完了

### テスト結果（Phase 1B+）
- ✅ 音声認識精度: 優秀（Deepgram Nova-2、信頼度98-100%）
- ✅ 会話応答品質: 自然で簡潔（GPT-4o-mini）
- ✅ **VAD機能**: RMS閾値150、2秒無音で自動停止
- ✅ **レイテンシ**:
  - 録音: 約10秒（VADで自動停止、最大10秒）
  - STT: 12.8秒（Whisperから28%短縮）
  - Chat最初のトークン: 2.0秒
  - **最初の音声出力まで: 約15.7秒**（Phase 1A+から37%短縮）
  - ストリーミング完了: 19.1秒
- ✅ コスト: 約$0.0007/回（約0.1円）

### 次のステップ（オプション）
- [ ] システムプロンプトカスタマイズ（キャラクター設定等）
- [ ] 会話履歴保持（数往復の文脈維持）
- [ ] 用途特化版への転用（翻訳、ニュース読み上げ等）

## プロジェクト概要

### 目的
**AIおしゃべりデバイスのベースプラットフォーム**

Phase 1A+: 音声認識してAIが会話応答（完成版）
- 単体で動作する実用的なAI会話デバイス
- 低コスト・高品質な会話体験
- 将来的なエージェント機能拡張のベース

### 現在の機能（Phase 1B+）
1. ボタンを押して録音（最大10秒、**VADで自動停止**）
2. **Deepgram WebSocket STT**でリアルタイム音声認識（12.8秒）
3. **GPT-4o-mini Streaming API**が自然な日本語で応答（2.0秒で最初のトークン）
4. **インクリメンタルTTS再生**で文単位で即座に音声出力
5. LED表示で状態可視化
6. **最初の音声出力まで約15.7秒**（従来比37%短縮）

### システム構成（Phase 1B+）
- **デバイス**: M5Stack AtomS3R + ATOMIC Echo Base
- **TTS**: AquesTalk-ESP32（デバイス組み込み、完全無料）
- **STT**: **Deepgram WebSocket API**（リアルタイムストリーミング、Nova-2モデル）
- **LLM**: **OpenAI GPT-4o-mini Streaming API**（SSE形式、文単位出力）
- **接続**: WiFi必須
- **コスト**: 約$0.0007/回 (約0.1円)
  - Deepgram: $0.0043/分（5秒で約$0.0004）
  - GPT-4o-mini: 約$0.0002/回
  - Whisper比: ほぼ同等のコスト

## ハードウェア要件

- M5Stack AtomS3R (ESP32-S3)
- ATOMIC Echo Base（スピーカー・マイク）
- USB-Cケーブル

## ソフトウェア要件

### 開発環境
- PlatformIO IDE (VS Code拡張推奨)
- Python 3.11+ (バックエンド開発時)

### AquesTalk-ESP32ライブラリ
このプロジェクトは商用ライブラリ「AquesTalk ESP32」を使用します：

#### ライブラリのダウンロード
1. [AQUEST公式サイト](https://www.a-quest.com/products/aquestalk_esp32.html)にアクセス
2. ESP32-S3用のSDKをダウンロード（評価版または商用版）
3. ZIPファイルを解凍

#### ライブラリの配置
解凍したファイルから以下のファイルを配置：

```bash
lib/aquestalk-esp32_s/
└── src/
    ├── esp32s3/
    │   ├── libaquestalk_s.a    # ESP32-S3用静的ライブラリ
    │   └── aquestalk.h          # ヘッダーファイル
    └── aqdic_m_l.h              # 漢字辞書データ（1.97MB）
```

**重要**: ESP32-S3用のライブラリ（`libaquestalk_s.a`）を使用してください。ESP32オリジナル用ではAtomS3Rで動作しません。

詳細な手順は `lib/aquestalk-esp32_s/README.md` を参照してください。

**注意**:
- 評価版では「ナ行、マ行」→「ヌ」の制限があります
- 個人利用は無料、商用利用にはライセンス購入が必要です

## セットアップ手順（Phase 1B+）

### 1. PlatformIO環境のセットアップ

```bash
# VS CodeでPlatformIO拡張機能をインストール
# このプロジェクトを開く
```

### 2. AquesTalk-ESP32ライブラリの配置

上記の「ライブラリの配置」セクションを参照してください。

### 3. ArduinoWebsocketsライブラリのパッチ適用

**重要**: ArduinoWebsockets v0.5.4にはESP32でのSSL証明書検証に関するバグがあります。以下のパッチを適用してください。

#### パッチ内容

**ファイル1**: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/websockets_client.cpp`

227行目付近（`#elif defined(ESP32)`ブロック内）に追加：

```cpp
#elif defined(ESP32)
    if(this->_optional_ssl_ca_cert) {
        client->setCACert(this->_optional_ssl_ca_cert);
    } else {
        client->setInsecure();  // ← この行を追加
    }
```

**ファイル2**: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/tiny_websockets/network/esp32/esp32_tcp.hpp`

`SecuredEsp32TcpClient`クラスに`setInsecure()`メソッドを追加：

```cpp
class SecuredEsp32TcpClient : public GenericEspTcpClient<WiFiClientSecure> {
public:
    void setCACert(const char* ca_cert) {
        this->client.setCACert(ca_cert);
    }

    void setCertificate(const char* client_ca) {
        this->client.setCertificate(client_ca);
    }

    void setPrivateKey(const char* private_key) {
        this->client.setPrivateKey(private_key);
    }

    void setInsecure() {  // ← このメソッドを追加
        this->client.setInsecure();
    }
};
```

**パッチ適用タイミング**: 初回ビルド後、`.pio/libdeps/`ディレクトリにライブラリがダウンロードされたら、上記のパッチを手動で適用してください。

**注意**: `pio pkg update`や`.pio`ディレクトリ削除後は再度パッチ適用が必要です。

### 4. 設定ファイルの作成

**CRITICAL**: `include/config.h` に認証情報を設定する必要があります。

`include/config.h.example`を`include/config.h`にコピーして編集：

```cpp
#define WIFI_SSID "your_wifi_network"
#define WIFI_PASSWORD "your_wifi_password"
#define OPENAI_API_KEY "sk-proj-..."        // https://platform.openai.com/api-keys から取得
#define DEEPGRAM_API_KEY "your_deepgram_key"  // https://console.deepgram.com/ から取得
```

**注意**: `config.h` は `.gitignore` に含まれており、Gitにコミットされません。

### 5. API Key取得

#### OpenAI API Key
1. https://platform.openai.com/api-keys にアクセス
2. 新しいAPIキーを作成
3. `sk-proj-` で始まるキーをコピー
4. `include/config.h` の `OPENAI_API_KEY` に貼り付け

**コスト**: $0.15/1Mトークン（入力）、$0.60/1Mトークン（出力）

#### Deepgram API Key
1. https://console.deepgram.com/ にアクセス
2. 新しいAPIキーを作成
3. キーをコピー
4. `include/config.h` の `DEEPGRAM_API_KEY` に貼り付け

**コスト**: $0.0043/分（5秒で約$0.0004）
**無料枠**: $200分の無料クレジット（新規登録時）

### 6. ビルドとアップロード

```bash
# ビルド
pio run

# アップロード
pio run --target upload

# シリアルモニター
pio device monitor

# アップロード＋モニター
pio run --target upload --target monitor
```

## 使い方（Phase 1B+: ストリーミング会話モード）

### 基本フロー

1. **起動**: デバイスを接続すると自動的に初期化
   - WiFi接続
   - Deepgram WebSocket設定
   - Chat API設定
   - TTS初期化
   - 「準備完了。ボタンを押してください」と音声案内

2. **録音開始**: ボタンを押す
   - LEDが赤色に点灯
   - ビープ音が鳴る
   - 最大10秒間録音（VADで自動停止）

3. **録音完了**:
   - ダブルビープ音
   - VAD有効時: 2秒無音で自動停止
   - VAD無効時: 10秒で自動停止

4. **音声認識中（リアルタイム処理）**:
   - LEDが黄色に点灯
   - **Deepgram WebSocketにリアルタイム送信**
   - 音声送信中に認識結果を受信（約12.8秒）

5. **AI応答生成&音声再生（ストリーミング処理）**:
   - LEDが青色に点灯
   - **GPT-4o-mini Streaming APIで応答生成**
   - **文単位でリアルタイム音声出力**（最初の文は約15.7秒で開始）
   - 次の文を生成しながら並行して音声再生

6. **待機状態に戻る**:
   - LEDが緑色に点灯
   - 次の録音待ち

### エラー時

- LEDが紫色に点灯
- 「エラーが発生しました」と音声案内
- ボタンを押すとリトライ

## LED状態表示

- **緑色**: 待機中（IDLE）
- **赤色**: 録音中（RECORDING）
- **黄色**: 処理中（PROCESSING）
- **青色**: 音声再生中（SPEAKING）
- **紫色**: エラー（ERROR）

## プロジェクト構造

```
m5-atoms3r-shopping-list/
├── include/
│   ├── AudioRecorder.h        # 録音処理クラス
│   ├── WhisperAPIClient.h     # Whisper API通信クラス（Phase 1A、レガシー）
│   ├── ChatAPIClient.h        # Chat API通信クラス（Streaming対応）
│   ├── DeepgramAPIClient.h    # Deepgram WebSocket STTクラス（Phase 1B+）
│   ├── AquesTalkTTS.h         # TTSラッパークラス
│   └── config.h.example       # 設定テンプレート
├── src/
│   ├── main.cpp               # メインアプリケーション（ストリーミング対応）
│   ├── AudioRecorder.cpp      # 録音処理実装
│   ├── WhisperAPIClient.cpp   # Whisper API実装（レガシー）
│   ├── ChatAPIClient.cpp      # Chat API実装（SSE Streaming対応）
│   ├── DeepgramAPIClient.cpp  # Deepgram WebSocket実装
│   └── AquesTalkTTS.cpp       # TTS実装
├── lib/
│   └── aquestalk-esp32_s/     # AquesTalk-ESP32ライブラリ（要配置）
├── platformio.ini             # PlatformIO設定
├── STREAMING_DESIGN.md        # ストリーミング最適化設計書（Phase 1B）
├── DEEPGRAM_STT_DESIGN.md     # Deepgram STT設計書（Phase 1B+）
├── PROJECT_SPEC.md            # プロジェクト仕様書
├── DECISIONS.md               # 技術的意思決定ログ
├── TODO.md                    # 開発タスクリスト
└── README.md                  # このファイル
```

## 実装済みクラス

### AudioRecorder
マイク録音、バッファ管理、WAV形式エンコード

- `begin()`: 初期化
- `startRecording()`: 録音開始
- `stopRecording()`: 録音停止
- `record()`: サンプル読み取り（loop内で呼び出し）
- `getWAVData()`: WAV形式データ取得

### DeepgramAPIClient (Phase 1B+)
Deepgram WebSocket STT、リアルタイム音声認識

- `setAPIKey()`: APIキー設定
- `connect()`: WebSocket接続
- `sendAudio()`: 音声チャンク送信（8KB単位）
- `sendClose()`: 音声送信完了通知
- `loop()`: メッセージ処理（定期的に呼び出し）
- `setCallback()`: 認識結果コールバック設定

### ChatAPIClient (Phase 1B)
OpenAI Chat API、Streaming対応

- `setAPIKey()`: APIキー設定
- `setSystemPrompt()`: システムプロンプト設定
- `chatStreaming()`: ストリーミングチャット（SSE形式、コールバック駆動）
- `chat()`: 通常チャット（非ストリーミング）

### AquesTalkTTS
テキスト音声合成（漢字/ひらがな対応）

- `createK()`: 初期化（辞書込み）
- `playK()`: 音声合成・再生
- `releaseK()`: リソース解放

## トラブルシューティング

### ビルドエラー: AquesTalkライブラリが見つからない
- `lib/aquestalk-esp32_s/`ディレクトリにライブラリが正しく配置されているか確認
- `platformio.ini`の`build_flags`で正しいパスが指定されているか確認

### WiFi接続失敗
- `config.h`のSSIDとパスワードが正しいか確認
- WiFiの電波強度を確認
- 2.4GHz帯のWiFiを使用しているか確認（5GHzは非対応）

### 録音データが取得できない
- ATOMIC Echo Baseが正しく接続されているか確認
- M5.Micの初期化が成功しているか確認（シリアルログ参照）

### API通信エラー
- バックエンドサーバーが起動しているか確認
- ファイアウォール設定を確認
- エンドポイントURLが正しいか確認

## 次のステップ

1. **バックエンドAPI実装**: FastAPI + Whisper + Claude + DynamoDB
2. **統合テスト**: 全機能のエンドツーエンドテスト
3. **家族テスト**: 実際の使用環境でのフィードバック収集
4. **改善**: フィードバックに基づく機能改善

## 設計ドキュメント

- `PROJECT_SPEC.md`: プロジェクト仕様書（全体設計）
- `DECISIONS.md`: 技術的意思決定ログ
- `TODO.md`: 開発タスクリスト

## 参考資料

- [AquesTalk-ESP32実装記事](https://zenn.dev/aoya_uta/articles/44faca65380004)
- [M5Unified公式ドキュメント](https://github.com/m5stack/M5Unified)
- [ATOM S3R仕様](https://docs.m5stack.com/en/core/AtomS3R)

## ライセンス

このプロジェクトのコードはオープンソースですが、AquesTalk-ESP32ライブラリは商用ライセンスが必要です。
詳細は[AQUEST](https://www.a-quest.com/)にお問い合わせください。

## 開発状況

プロジェクトはフェーズ1（Day 1-14）のWeek 1が完了しました。
詳細な進捗状況は`TODO.md`を参照してください。

---

**Last Updated**: 2026-01-01 (Phase 1B+ ストリーミング最適化完了)
