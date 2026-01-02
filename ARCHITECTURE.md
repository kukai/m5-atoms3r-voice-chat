# System Architecture - M5Stack AtomS3R AI Talk Device

このドキュメントは、現在のシステム設計と実装の全体像を記載します。

**Current Status**: Phase 1B+ (2026-01-02)

---

## システム概要

**完全スタンドアロンAI会話デバイス**
- デバイス単体でOpenAI API直接呼び出し
- バックエンドサーバー不要
- オンデバイスTTS（AquesTalk-ESP32）

### アーキテクチャ図

```
[User] ← → [M5Stack AtomS3R + ATOMIC Echo Base]
              ↓
         [Recording with VAD]
         (10s max, auto-stop after 2s silence)
              ↓
         [Deepgram WebSocket STT]
         wss://api.deepgram.com (12.8s)
              ↓
         [OpenAI GPT-4o-mini Streaming]
         https://api.openai.com (2.0s first token)
              ↓
         [AquesTalk-ESP32 TTS]
         (On-device, sentence-by-sentence)
              ↓
         [User] (15.7s total time to first speech)
```

---

## ハードウェア構成

- **デバイス**: M5Stack AtomS3R (ESP32-S3)
  - CPU: 240MHz デュアルコア
  - RAM: 512KB SRAM + 8MB PSRAM
  - Flash: 8MB (4MBアプリケーションパーティション)
- **オーディオ**: ATOMIC Echo Base
  - スピーカー: I2S出力
  - マイク: I2S入力 (16kHz, ステレオ)
- **接続**: WiFi 2.4GHz

---

## ソフトウェアスタック

### フレームワーク
- **プラットフォーム**: PlatformIO + Arduinoフレームワーク
- **ライブラリ**:
  - M5Unified v0.2.11
  - M5Atomic-EchoBase v1.0.1
  - ArduinoJson v6.21.5
  - ArduinoWebsockets v0.5.4 (SSLパッチ適用)
  - AquesTalk-ESP32 (商用ライブラリ)

### メモリ使用状況
- **Flash**: 80.1% (3,256,625 bytes / 4,063,232 bytes)
- **RAM**: 15.2% (49,760 bytes / 327,680 bytes)
- **PSRAM**: 約7.9MB空き

---

## コアコンポーネント

### 1. AudioRecorder

**目的**: VAD（音声アクティビティ検出）機能付き音声録音

**主な機能**:
- 非ブロッキング録音（10msチャンク、160サンプル）
- VAD: RMSベースの無音検出
  - 閾値: 150
  - 無音時間: 2000ms
- 録音時間: 5秒 → 10秒最大（VAD自動停止）
- 出力: 16kHz モノラル PCM

**メソッド**:
```cpp
bool startRecording();                    // 録音初期化
bool record();                            // 1チャンク処理（完了時false返却）
void stopRecording();                     // 録音終了処理
std::vector<uint8_t> getWAVData();       // WAV形式データ取得

// VADメソッド
void enableVAD(bool enabled);
void setVADParams(float rmsThreshold, uint32_t silenceDurationMs);
bool shouldStopByVAD();
float calculateRMS(size_t sampleCount);
```

**ファイル**: `include/AudioRecorder.h`, `src/AudioRecorder.cpp`

---

### 2. DeepgramAPIClient

**目的**: WebSocketによるリアルタイム音声認識

**主な機能**:
- Deepgram APIへのWebSocket接続
- バイナリ音声ストリーミング（4096サンプル/チャンク）
- コールバックベースの結果処理
- 複数final results連結

**API詳細**:
- Endpoint: `wss://api.deepgram.com/v1/listen`
- Parameters: `language=ja`, `model=nova-2`, `encoding=linear16`, `sample_rate=16000`
- Authentication: `Sec-WebSocket-Protocol: token, API_KEY`
- Cost: $0.0043/minute (~$0.0007 for 10 seconds)

**Methods**:
```cpp
void setAPIKey(const char* apiKey);
bool connect();                           // Establish WebSocket connection
void sendAudio(const int16_t* audioData, size_t sampleCount);
void sendClose();                         // Signal end of audio
void loop();                              // Process incoming messages
void setCallback(DeepgramCallback callback);
void disconnect();
```

**Response Format**:
```json
{
  "is_final": true,
  "speech_final": true,
  "channel": {
    "alternatives": [{
      "transcript": "こんにちは",
      "confidence": 0.98
    }]
  }
}
```

**Files**: `include/DeepgramAPIClient.h`, `src/DeepgramAPIClient.cpp`

**Known Issue**: ArduinoWebsockets v0.5.4 SSL bug requires library patch
- See: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/websockets_client.cpp:227`
- See: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/tiny_websockets/network/esp32/esp32_tcp.hpp`

---

### 3. ChatAPIClient

**目的**: Streaming対応のOpenAI Chat API

**主な機能**:
- Streaming API (SSE format)
- Sentence-based callback (。！？)
- Incremental token accumulation
- TCP optimization (`setNoDelay(true)`)

**API Details**:
- Endpoint: `https://api.openai.com/v1/chat/completions`
- Model: `gpt-4o-mini`
- Parameters: `stream=true`, `temperature=0.7`, `max_tokens=150`
- Cost: ~$0.0002/interaction

**Methods**:
```cpp
void setAPIKey(const char* apiKey);
void setSystemPrompt(const String& prompt);
ChatResponse chatStreaming(const String& userMessage,
                          std::function<void(const String&)> onSentence);
ChatResponse chat(const String& userMessage);  // Non-streaming (legacy)
```

**Streaming Flow**:
1. Send POST with `"stream": true`
2. Receive SSE events: `data: {"choices":[{"delta":{"content":"token"}}]}`
3. Accumulate tokens into sentences
4. Call callback on sentence completion (。！？)
5. Continue until `data: [DONE]`

**Files**: `include/ChatAPIClient.h`, `src/ChatAPIClient.cpp`

---

### 4. AquesTalkTTS

**Purpose**: On-device Japanese text-to-speech

**Key Features**:
- Frame-based synthesis (160 samples/frame at 8kHz)
- Kanji/Hiragana → Roman phonetic conversion
- Dictionary: 1.97MB embedded (aqdic_m_l.h)
- Output: 8kHz mono PCM (upsampled to 16kHz for playback)

**Methods**:
```cpp
int createK();                            // Initialize with Kanji2Roman
int playK(const char* text, int speed);  // Synthesize and play (auto-converts Kanji)
void releaseK();                          // Clean up
```

**Dictionary Functions**:
```cpp
size_t aqdic_open();                      // Returns dictionary base address
int aqdic_read(size_t pos, int size, void* buf);  // pos = memory address
void aqdic_close(size_t handle);
```

**Files**: `include/AquesTalkTTS.h`, `src/AquesTalkTTS.cpp`, `lib/aquestalk-esp32_s/`

---

## アプリケーションフロー

### 状態機械

```
INIT → IDLE → RECORDING → PROCESSING → SPEAKING → IDLE
         ↑                                           ↓
         └─────────────── ERROR ←───────────────────┘
```

**States**:
1. **INIT**: Hardware initialization, WiFi connection, API setup
2. **IDLE**: Wait for button press (LED: Green)
3. **RECORDING**: Capture audio with VAD (LED: Red, max 10s)
4. **PROCESSING**: Send to Deepgram + GPT-4o-mini (LED: Yellow)
5. **SPEAKING**: Incremental TTS playback (LED: Blue)
6. **ERROR**: Error handling, retry logic (LED: Purple)

### Main Loop (main.cpp)

**Initialization**:
```cpp
// M5Unified configuration
auto cfg = M5.config();
cfg.external_speaker.atomic_echo = true;  // CRITICAL
M5.begin(cfg);

// Component initialization
Recorder.begin(&echoBase, 16000, MAX_RECORDING_DURATION * 1000);
TTS.createK();
DeepgramClient.setAPIKey(DEEPGRAM_API_KEY);
ChatClient.setAPIKey(OPENAI_API_KEY);

// VAD configuration
Recorder.enableVAD(true);
Recorder.setVADParams(150.0f, 2000);  // RMS: 150, silence: 2000ms
```

**State Handlers**:
- `handleStateInit()`: System initialization
- `handleStateIdle()`: Button detection, start recording
- `handleStateRecording()`: Non-blocking recording loop with VAD
- `handleStateProcessing()`: Deepgram STT + GPT-4o-mini Streaming
- `handleStateSpeaking()`: (handled in PROCESSING via streaming callback)
- `handleStateError()`: Error display, retry logic

---

## パフォーマンス指標

### レイテンシ（Phase 1B+）

| Phase | Time | Notes |
|-------|------|-------|
| Recording | ~10s | VAD auto-stop after 2s silence |
| Deepgram STT | 12.8s | 28% faster than Whisper (17.9s) |
| GPT-4o-mini first token | 2.0s | Streaming API |
| **Time to first speech** | **15.7s** | **37% faster than Phase 1A+ (25s)** |
| Streaming completion | 19.1s | Total LLM generation time |

### 認識精度
- Deepgram Nova-2: 98-100%信頼度
- 言語: 日本語
- テストケース: "こんにちは今日はいい天気ですね。ところでクイズを出してください"

### 1回あたりのコスト
- Deepgram STT: 約$0.0004（10秒音声）
- GPT-4o-mini: 約$0.0002
- AquesTalk TTS: $0（オンデバイス）
- **合計: 約$0.0007**（約0.1円）

---

## 設定

### config.h（gitignore対象）

```cpp
#define WIFI_SSID "your_wifi_network"
#define WIFI_PASSWORD "your_wifi_password"
#define OPENAI_API_KEY "sk-proj-..."
#define DEEPGRAM_API_KEY "your_deepgram_key"

// Recording settings
#define MAX_RECORDING_DURATION 10  // seconds
```

### platformio.ini

**Key settings**:
```ini
[env:m5stack-atoms3]
platform = espressif32
board = m5stack-atoms3
framework = arduino

lib_deps =
    m5stack/M5Unified
    m5stack/M5Atomic-EchoBase
    bblanchon/ArduinoJson
    gilmaimon/ArduinoWebsockets

build_flags =
    -DBOARD_HAS_PSRAM
    -mfix-esp32-psram-cache-issue
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
    -L$PROJECT_DIR/lib/aquestalk-esp32_s/src/esp32s3/
    -laquestalk_s

board_build.partitions = max_app_4MB.csv
```

---

## ビルドとデプロイ

### 前提条件
1. PlatformIO IDE（VS Code拡張機能）
2. AquesTalk-ESP32ライブラリ（AQUESTからダウンロード）
3. WiFi認証情報とAPIキー

### ビルドコマンド
```bash
# Build
pio run

# Upload to device
pio run --target upload

# Monitor serial output
pio device monitor

# Upload and monitor
pio run --target upload --target monitor
```

### シリアルモニタ設定
- ボーレート: 115200
- エンコーディング: UTF-8

---

## 技術的制約と設計判断

### なぜオンデバイスTTS？
- **コスト**: $0 vs クラウドTTS料金
- **レイテンシ**: 音声応答のネットワーク転送不要
- **信頼性**: バックエンドダウン時も動作

### なぜWhisperではなくDeepgram？
- **速度**: 12.8秒 vs 17.9秒（28%高速化）
- **リアルタイム**: WebSocket vs HTTP POST
- **精度**: 98-100%信頼度
- **コスト**: ほぼ同等（約$0.0007/回）

### なぜVAD？
- **UX**: 自然な会話フロー
- **柔軟性**: 短い発話は早く終わる
- **シンプルさ**: RMSベース、CPU負荷低

### なぜStreamingLLM？
- **UX**: 最初の音声が15.7秒 vs 25秒（Phase 1A+）
- **コスト**: 非Streamingと同じ
- **実装**: SSEパースは簡単

---

## 既知の問題と回避策

### 1. ArduinoWebsockets SSL バグ
**問題**: ESP32で`setInsecure()`が機能しない
**回避策**: ライブラリへの手動パッチ（README.md参照）

### 2. Deepgram 複数final results
**問題**: 複数の`is_final:true`結果を返す
**回避策**: 空でないすべてのfinal transcriptを連結

### 3. M5Unified ATOMIC Echo Base
**問題**: 正しい設定なしで音が出ない
**解決策**: `M5.begin()`の前に`cfg.external_speaker.atomic_echo = true`を設定必須

---

## 今後の拡張（未実装）

- [ ] 会話履歴（複数ターン対話）
- [ ] ウェイクワード検出（常時リスニング）
- [ ] バックエンドサーバー（ユーザー管理、会話ログ）
- [ ] 買い物リストエージェント機能（Phase 2）

---

**Last Updated**: 2026-01-02 (Phase 1B+ completion)
