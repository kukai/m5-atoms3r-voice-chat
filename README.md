# M5 AtomS3R 買い物リスト音声エージェント

M5Stack AtomS3R + ATOMIC Echo Baseを使った買い物リスト音声エージェントプロジェクトです。

## 現在の状態

**✅ Week 1: デバイス側実装完了**

このプロジェクトは段階的に実装を進めています。現在、デバイス側のファームウェア実装が完了しました。

### 完了項目
- [x] プロジェクト設計完了（PROJECT_SPEC.md、DECISIONS.md参照）
- [x] PlatformIO環境セットアップ
- [x] プロジェクト構造作成
- [x] **Day 1: AquesTalk-ESP32 TTS動作確認** ✅
  - [x] M5Speaker基本テスト（ビープ音）
  - [x] AquesTalk初期化・音声合成
  - [x] 音声再生テスト
  - [x] 漢字/ひらがな直接入力対応（辞書組み込み）
- [x] **Week 1: デバイス側実装** ✅
  - [x] 録音処理実装（AudioRecorder クラス）
  - [x] WAV形式エンコード
  - [x] WiFi接続処理
  - [x] HTTP通信実装（VoiceAPIClient クラス）
  - [x] 状態管理実装（IDLE/RECORDING/PROCESSING/SPEAKING/ERROR）
  - [x] AquesTalk統合
  - [x] LED表示による状態可視化
  - [x] エラーハンドリング

### 次のステップ
- [ ] バックエンドAPI実装（Week 1-2）
  - [ ] FastAPI基礎構築
  - [ ] Whisper API統合（STT）
  - [ ] Claude API統合（LLM + Function Calling）
  - [ ] DynamoDB連携
  - [ ] FCM通知
- [ ] 統合テスト（Week 2）
- [ ] 家族テスト（Week 3-4）

## プロジェクト概要

### 目的
家族が毎日使える実用的な買い物リスト音声ガジェット

### 主な機能（予定）
1. 音声でアイテムを追加
2. リストの読み上げ
3. アイテムの削除
4. リスト全削除

### システム構成
- **デバイス**: M5Stack AtomS3R + ATOMIC Echo Base
- **TTS**: AquesTalk-ESP32（デバイス組み込み、完全無料）
- **STT**: OpenAI Whisper API（バックエンド）
- **LLM**: Anthropic Claude API (Haiku 4.5)（バックエンド）
- **データストア**: AWS DynamoDB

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

## セットアップ手順

### 1. PlatformIO環境のセットアップ

```bash
# VS CodeでPlatformIO拡張機能をインストール
# このプロジェクトを開く
```

### 2. AquesTalk-ESP32ライブラリの配置

上記の「ライブラリの配置」セクションを参照してください。

### 3. 設定ファイルの作成

```bash
# 設定ファイルのテンプレートをコピー
cp include/config.h.example include/config.h

# config.hを編集してWiFi認証情報とAPIエンドポイントを設定
```

`include/config.h` を編集：

```cpp
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASSWORD "your_wifi_password"
#define API_ENDPOINT "http://your_backend_ip:8000/api/voice"
#define USER_ID "user_12345"
```

### 4. ビルドとアップロード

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

## 使い方

1. **起動**: デバイスを接続すると自動的に初期化が始まります
   - WiFi接続
   - TTS初期化
   - 録音機能初期化

2. **録音開始**: ボタンを押す
   - LEDが赤色に点灯
   - ビープ音が鳴る
   - 録音開始

3. **録音停止**:
   - もう一度ボタンを押す（手動停止）
   - または5秒経過（自動停止）
   - ダブルビープ音が鳴る

4. **処理中**:
   - LEDが黄色に点灯
   - バックエンドAPIに音声を送信
   - レスポンスを受信

5. **応答再生**:
   - LEDが青色に点灯
   - TTSで応答を読み上げ

6. **待機状態に戻る**:
   - LEDが緑色に点灯
   - 次の録音待ち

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
