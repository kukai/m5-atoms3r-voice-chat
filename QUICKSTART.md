# クイックスタートガイド - Week 1完成版

このガイドでは、Week 1で完成したデバイス側実装を最速でセットアップする手順を説明します。

## 🎯 Week 1で実装された機能

- ✅ 録音処理（AudioRecorder）
- ✅ WiFi接続とHTTP通信（VoiceAPIClient）
- ✅ WAV形式エンコード
- ✅ 状態管理（IDLE/RECORDING/PROCESSING/SPEAKING/ERROR）
- ✅ LED表示による状態可視化
- ✅ TTS音声フィードバック（AquesTalk）
- ✅ エラーハンドリング

## 📋 必要なもの

### ハードウェア
- M5Stack AtomS3R
- ATOMIC Echo Base
- USB-Cケーブル

### ソフトウェア
- PlatformIO IDE (VS Code拡張)
- AquesTalk-ESP32ライブラリ（要ダウンロード）

## 🚀 5分でセットアップ

### 1. プロジェクトのクローン

```bash
git clone https://github.com/kukai/workspace.git
cd workspace/m5-atoms3r-shopping-list
```

### 2. AquesTalk-ESP32ライブラリの配置

詳細は[SETUP.md](SETUP.md)を参照してください。

**クイック手順**:
1. [AQUEST公式サイト](https://www.a-quest.com/products/aquestalk_esp32.html)からESP32-S3版をダウンロード
2. 以下のように配置：
   ```
   lib/aquestalk-esp32_s/src/
   ├── esp32s3/libaquestalk_s.a
   ├── aquestalk.h
   └── aqdic_m_l.h
   ```

### 3. WiFi設定

```bash
cp include/config.h.example include/config.h
```

`include/config.h`を編集：
```cpp
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASSWORD "your_wifi_password"
#define API_ENDPOINT "http://192.168.1.100:8000/api/voice"  // バックエンド未実装なら任意
```

### 4. ビルド & アップロード

```bash
pio run --target upload --target monitor
```

### 5. 動作確認

デバイス起動後、以下を確認：
- ✅ LED緑色点灯（待機中）
- ✅ 音声「準備完了。ボタンを押してください」
- ✅ WiFi接続成功ログ

## 🎮 使い方

1. **ボタンを押す** → 録音開始（LED赤色）
2. **話す**（例：「牛乳を追加」）
3. **5秒待つ or もう一度ボタン** → 録音停止
4. **自動処理** → バックエンドAPIへ送信（LED黄色）
5. **応答再生** → TTSで読み上げ（LED青色）
6. **待機に戻る** → LED緑色

## 🔧 バックエンド未実装の場合

現在、バックエンドAPIは未実装です。以下まで確認できます：

### テストできること
- ✅ WiFi接続
- ✅ TTS動作（「準備完了」など）
- ✅ 録音機能（シリアルログで録音サイズ確認）
- ✅ LED状態表示

### テストできないこと
- ❌ API通信（エラーになります）
- ❌ 音声認識
- ❌ 買い物リスト操作

### 録音テスト方法
1. ボタンを押して録音開始
2. 何か話す
3. シリアルモニターで以下を確認：
   ```
   [RECORDING] Recording complete
   [PROCESSING] WAV size: 160044 bytes  ← 録音成功
   [API] ERROR: Not connected to WiFi or endpoint not set  ← バックエンド未起動
   ```

## 📊 シリアルログの見方

### 正常起動ログ
```
[INIT] ✓ TTS initialized
[INIT] ✓ Audio recorder initialized
[WIFI] ✓ Connected successfully
[WIFI] IP Address: 192.168.x.x
[READY] Press button to start recording
```

### 録音ログ
```
[IDLE] Button pressed, starting recording
[RECORDING] Recording complete
[PROCESSING] WAV size: 160044 bytes
[PROCESSING] Sending to backend API...
```

### エラーログ
```
[ERROR] WiFi接続失敗  ← SSID/パスワード確認
[ERROR] TTS初期化失敗  ← AquesTalkライブラリ確認
[ERROR] API通信失敗    ← バックエンド未起動（Week 2で実装予定）
```

## 🐛 トラブルシューティング

### WiFi接続失敗
- SSID/パスワードが正しいか確認
- 2.4GHz WiFi使用（5GHzは非対応）

### TTS初期化失敗
- AquesTalkライブラリが正しく配置されているか確認
- [SETUP.md](SETUP.md)を参照

### 録音データが0バイト
- ATOMIC Echo Baseが正しく接続されているか確認

## 📁 プロジェクト構造

```
m5-atoms3r-shopping-list/
├── include/
│   ├── AudioRecorder.h         # 録音処理
│   ├── VoiceAPIClient.h        # WiFi/HTTP通信
│   ├── AquesTalkTTS.h          # TTS
│   └── config.h.example        # 設定テンプレート
├── src/
│   ├── main.cpp                # メインアプリケーション
│   ├── AudioRecorder.cpp
│   ├── VoiceAPIClient.cpp
│   └── AquesTalkTTS.cpp
├── lib/
│   └── aquestalk-esp32_s/      # AquesTalkライブラリ（要配置）
└── platformio.ini
```

## 🔜 次のステップ

### Week 2: バックエンド実装
1. FastAPI基礎構築
2. Whisper API統合（STT）
3. Claude API統合（LLM + Function Calling）
4. DynamoDB連携
5. 統合テスト

バックエンド実装が完了すると、完全な音声買い物リストシステムとして動作します。

## 📚 関連ドキュメント

- [README.md](README.md): プロジェクト概要
- [SETUP.md](SETUP.md): AquesTalk詳細セットアップ
- [PROJECT_SPEC.md](PROJECT_SPEC.md): プロジェクト仕様書
- [DECISIONS.md](DECISIONS.md): 技術的意思決定ログ
- [TODO.md](TODO.md): 開発タスクリスト

---

**更新日**: 2024-12-16 (Week 1完了)
