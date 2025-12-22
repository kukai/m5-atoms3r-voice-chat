# M5 AtomS3R AI Talk Device

M5Stack AtomS3R + ATOMIC Echo Baseを使ったAI会話デバイス（Phase 1A+: 完成版）

## 現在の状態

**✅ Phase 1A+: Whisper STT + GPT-4o-mini Chat - 完成！**

### ビルド状況
- ✅ コンパイル成功 (Flash: 79.3%, RAM: 15.1%)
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

### テスト結果
- ✅ 音声認識精度: 良好
- ✅ 会話応答品質: 自然で簡潔
- ✅ レイテンシ: 約25秒（録音→応答完了）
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

### 現在の機能（Phase 1A+）
1. ボタンを押して5秒間録音
2. Whisper APIで音声認識
3. GPT-4o-miniが自然な日本語で応答
4. AquesTalkで音声合成・再生
5. LED表示で状態可視化

### システム構成（Phase 1A+）
- **デバイス**: M5Stack AtomS3R + ATOMIC Echo Base
- **TTS**: AquesTalk-ESP32（デバイス組み込み、完全無料）
- **STT**: OpenAI Whisper API（直接呼び出し）
- **LLM**: OpenAI GPT-4o-mini（コスパ最強）
- **接続**: WiFi必須
- **コスト**: 約$0.0007/回 (約0.1円)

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

## セットアップ手順（Phase 1A）

### 1. PlatformIO環境のセットアップ

```bash
# VS CodeでPlatformIO拡張機能をインストール
# このプロジェクトを開く
```

### 2. AquesTalk-ESP32ライブラリの配置

上記の「ライブラリの配置」セクションを参照してください。

### 3. 設定ファイルの作成

**CRITICAL**: `include/config.h` に認証情報を設定する必要があります。

`include/config.h` を編集：

```cpp
#define WIFI_SSID "your_wifi_network"
#define WIFI_PASSWORD "your_wifi_password"
#define OPENAI_API_KEY "sk-proj-..."  // https://platform.openai.com/api-keys から取得
```

**注意**: `config.h` は `.gitignore` に含まれており、Gitにコミットされません。

### 4. OpenAI API Key取得

1. https://platform.openai.com/api-keys にアクセス
2. 新しいAPIキーを作成
3. `sk-proj-` で始まるキーをコピー
4. `include/config.h` の `OPENAI_API_KEY` に貼り付け

**コスト**: $0.006/分 (5秒録音で約$0.005)

### 5. ビルドとアップロード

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

## 使い方（Phase 1A: エコーモード）

### 基本フロー

1. **起動**: デバイスを接続すると自動的に初期化
   - WiFi接続
   - Whisper API設定
   - TTS初期化
   - 「準備完了。ボタンを押してください」と音声案内

2. **録音開始**: ボタンを押す
   - LEDが赤色に点灯
   - ビープ音が鳴る
   - 5秒間録音（自動停止）

3. **録音完了**:
   - ダブルビープ音
   - 録音した音声を確認用に再生

4. **音声認識中**:
   - LEDが黄色に点灯
   - Whisper APIに送信
   - テキストに変換

5. **応答再生**:
   - LEDが青色に点灯
   - 認識したテキストをAquesTalkで読み上げ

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
│   ├── VoiceAPIClient.h       # WiFi/HTTP通信クラス
│   ├── AquesTalkTTS.h         # TTSラッパークラス
│   └── config.h.example       # 設定テンプレート
├── src/
│   ├── main.cpp               # メインアプリケーション
│   ├── AudioRecorder.cpp      # 録音処理実装
│   ├── VoiceAPIClient.cpp     # WiFi/HTTP通信実装
│   └── AquesTalkTTS.cpp       # TTS実装
├── lib/
│   └── aquestalk-esp32_s/     # AquesTalk-ESP32ライブラリ（要配置）
├── platformio.ini             # PlatformIO設定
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

### VoiceAPIClient
WiFi接続、HTTP通信、Base64エンコード

- `connectWiFi()`: WiFi接続
- `setAPIEndpoint()`: APIエンドポイント設定
- `sendAudio()`: 音声データ送信
- `parseResponse()`: JSONレスポンス解析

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

**Last Updated**: 2024-12-16 (Week 1デバイス側実装完了)
