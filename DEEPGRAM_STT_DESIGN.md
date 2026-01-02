# Deepgram WebSocket STT 実装設計書

## 📋 API仕様

### エンドポイント
```
wss://api.deepgram.com/v1/listen?language=ja&encoding=linear16&sample_rate=16000&model=nova-2
```

### クエリパラメータ
- `language=ja`: 日本語認識
- `encoding=linear16`: PCM 16-bit リニアエンコーディング
- `sample_rate=16000`: 16kHz（M5EchoBaseの標準）
- `model=nova-2`: 最新の高精度モデル（推奨）

### 認証
```
Authorization: Token YOUR_DEEPGRAM_API_KEY
```

ESP32のWebSocketライブラリでは、カスタムヘッダーが使えない場合：
```cpp
// Sec-WebSocket-Protocol を使用
webSocket.setExtraHeaders("Sec-WebSocket-Protocol: token, YOUR_API_KEY");
```

または
```cpp
// URLに含める（非推奨だが、ArduinoWebsocketsで動作する可能性）
wss://api.deepgram.com/v1/listen?...&Authorization=Token%20YOUR_API_KEY
```

---

## 🎯 実装アーキテクチャ

### リアルタイムストリーミング方式

```
M5EchoBase録音 (並行)
    ↓ 200ms毎
WebSocket送信（バイナリフレーム）
    ↓ リアルタイム
Deepgram認識（ストリーミング）
    ↓ JSON受信
中間結果 → 最終結果
```

### メモリ使用量見積もり

| 項目 | サイズ | 備考 |
|------|--------|------|
| **ArduinoWebsocketsライブラリ** | ~10KB Flash | |
| **DeepgramAPIClient コード** | ~5KB Flash | |
| **音声バッファ** | 6.4KB | 200ms @ 16kHz (3200サンプル×2バイト) |
| **WebSocketバッファ** | 4KB | 受信用 |
| **合計RAM増加** | ~10KB | |
| **合計Flash増加** | ~15KB | |

### メモリ安全性
- 現在: RAM 15.1%, Flash 79.4%
- 追加後: RAM 18%, Flash 80% ← **問題なし** ✅

---

## 🔧 実装詳細

### 1. DeepgramAPIClient クラス

**ヘッダー** (`include/DeepgramAPIClient.h`):
```cpp
#ifndef DEEPGRAM_API_CLIENT_H
#define DEEPGRAM_API_CLIENT_H

#include <Arduino.h>
#include <ArduinoWebsockets.h>
#include <functional>

using namespace websockets;

// Deepgram response structure
struct DeepgramResponse {
  bool success;
  String transcript;      // Recognized text
  bool is_final;          // Final result flag
  float confidence;       // Confidence score
  String error;           // Error message
};

// Callback for streaming results
typedef std::function<void(const DeepgramResponse&)> DeepgramCallback;

class DeepgramAPIClient {
public:
  DeepgramAPIClient();
  ~DeepgramAPIClient();

  // API configuration
  void setAPIKey(const char* apiKey);

  // Connect to Deepgram WebSocket
  bool connect();

  // Disconnect
  void disconnect();

  // Send audio chunk (PCM 16-bit, 16kHz, mono)
  bool sendAudio(const int16_t* audioData, size_t sampleCount);

  // Process incoming messages (call in loop)
  void loop();

  // Set callback for streaming results
  void setCallback(DeepgramCallback callback);

  // Get last error
  String getLastError() const { return lastError; }

  // Check connection status
  bool isConnected() const;

private:
  String apiKey;
  String lastError;
  WebsocketsClient wsClient;
  DeepgramCallback resultCallback;

  // WebSocket event handlers
  void onMessage(WebsocketsMessage message);
  void onEvent(WebsocketsEvent event, String data);

  // Build WebSocket URL
  String buildURL();
};

// Global instance
extern DeepgramAPIClient DeepgramClient;

#endif // DEEPGRAM_API_CLIENT_H
```

**実装** (`src/DeepgramAPIClient.cpp`):
```cpp
#include "DeepgramAPIClient.h"
#include <ArduinoJson.h>

DeepgramAPIClient DeepgramClient;

// WebSocket endpoint
const char* DEEPGRAM_WS_HOST = "api.deepgram.com";
const int DEEPGRAM_WS_PORT = 443;  // WSS

DeepgramAPIClient::DeepgramAPIClient()
  : apiKey("")
  , lastError("")
  , resultCallback(nullptr) {
}

DeepgramAPIClient::~DeepgramAPIClient() {
  disconnect();
}

void DeepgramAPIClient::setAPIKey(const char* key) {
  apiKey = String(key);
  Serial.println("[DEEPGRAM] API key configured");
}

void DeepgramAPIClient::setCallback(DeepgramCallback callback) {
  resultCallback = callback;
}

String DeepgramAPIClient::buildURL() {
  String url = "wss://";
  url += DEEPGRAM_WS_HOST;
  url += "/v1/listen";
  url += "?language=ja";
  url += "&encoding=linear16";
  url += "&sample_rate=16000";
  url += "&model=nova-2";
  url += "&interim_results=true";  // 中間結果も受信
  return url;
}

bool DeepgramAPIClient::connect() {
  if (apiKey.length() == 0) {
    Serial.println("[DEEPGRAM] ERROR: API key not set");
    lastError = "API key not set";
    return false;
  }

  Serial.println("[DEEPGRAM] Connecting to WebSocket...");
  Serial.printf("[DEEPGRAM] URL: %s\n", buildURL().c_str());

  // Set authentication header using Sec-WebSocket-Protocol
  wsClient.addHeader("Sec-WebSocket-Protocol", "token, " + apiKey);

  // Set event handlers
  wsClient.onMessage([this](WebsocketsMessage msg) {
    this->onMessage(msg);
  });

  wsClient.onEvent([this](WebsocketsEvent event, String data) {
    this->onEvent(event, data);
  });

  // Connect
  bool connected = wsClient.connect(buildURL());

  if (connected) {
    Serial.println("[DEEPGRAM] ✓ WebSocket connected");
    return true;
  } else {
    Serial.println("[DEEPGRAM] ✗ WebSocket connection failed");
    lastError = "WebSocket connection failed";
    return false;
  }
}

void DeepgramAPIClient::disconnect() {
  if (wsClient.available()) {
    wsClient.close();
    Serial.println("[DEEPGRAM] WebSocket disconnected");
  }
}

bool DeepgramAPIClient::sendAudio(const int16_t* audioData, size_t sampleCount) {
  if (!wsClient.available()) {
    Serial.println("[DEEPGRAM] ERROR: WebSocket not connected");
    return false;
  }

  // Send binary data (PCM 16-bit)
  size_t byteCount = sampleCount * sizeof(int16_t);
  wsClient.sendBinary((const char*)audioData, byteCount);

  return true;
}

void DeepgramAPIClient::loop() {
  if (wsClient.available()) {
    wsClient.poll();
  }
}

bool DeepgramAPIClient::isConnected() const {
  return wsClient.available();
}

void DeepgramAPIClient::onMessage(WebsocketsMessage message) {
  if (message.isText()) {
    // Parse JSON response
    StaticJsonDocument<2048> doc;
    DeserializationError error = deserializeJson(doc, message.data());

    if (error) {
      Serial.printf("[DEEPGRAM] JSON parse error: %s\n", error.c_str());
      return;
    }

    // Extract transcript
    const char* transcript = doc["channel"]["alternatives"][0]["transcript"];
    bool is_final = doc["is_final"] | false;
    float confidence = doc["channel"]["alternatives"][0]["confidence"] | 0.0f;

    if (transcript != nullptr && strlen(transcript) > 0) {
      DeepgramResponse response;
      response.success = true;
      response.transcript = String(transcript);
      response.is_final = is_final;
      response.confidence = confidence;

      // Log
      if (is_final) {
        Serial.printf("[DEEPGRAM] ✓ Final: %s (conf: %.2f)\n",
                     transcript, confidence);
      } else {
        Serial.printf("[DEEPGRAM] Interim: %s\n", transcript);
      }

      // Call callback
      if (resultCallback) {
        resultCallback(response);
      }
    }
  }
}

void DeepgramAPIClient::onEvent(WebsocketsEvent event, String data) {
  switch (event) {
    case WebsocketsEvent::ConnectionOpened:
      Serial.println("[DEEPGRAM] WebSocket opened");
      break;

    case WebsocketsEvent::ConnectionClosed:
      Serial.println("[DEEPGRAM] WebSocket closed");
      break;

    case WebsocketsEvent::GotPing:
      Serial.println("[DEEPGRAM] Got ping");
      break;

    case WebsocketsEvent::GotPong:
      Serial.println("[DEEPGRAM] Got pong");
      break;
  }
}
```

---

### 2. リアルタイム録音＋送信

**main.cpp の修正**:
```cpp
// 録音中にDeepgramへストリーミング送信
void handleStateRecording() {
  static unsigned long recordingStart = 0;
  static unsigned long lastSendTime = 0;
  const unsigned long SEND_INTERVAL = 200;  // 200ms毎に送信
  const int CHUNK_SAMPLES = 3200;  // 200ms @ 16kHz

  if (!recordingStart) {
    // 録音開始
    DeepgramClient.connect();
    recordingStart = millis();
    lastSendTime = millis();

    // 非ブロッキング録音開始（要AudioRecorder改修）
    Recorder.startStreamingRecording();
  }

  // 200ms毎に音声チャンクを送信
  if (millis() - lastSendTime >= SEND_INTERVAL) {
    int16_t chunk[CHUNK_SAMPLES];
    size_t samplesRead = Recorder.readChunk(chunk, CHUNK_SAMPLES);

    if (samplesRead > 0) {
      DeepgramClient.sendAudio(chunk, samplesRead);
    }

    lastSendTime = millis();
  }

  // Deepgramからのレスポンス処理
  DeepgramClient.loop();

  // 5秒経過で録音終了
  if (millis() - recordingStart >= 5000) {
    Recorder.stopStreamingRecording();

    // KeepAlive送信して最終結果待ち
    DeepgramClient.sendAudio(nullptr, 0);

    recordingStart = 0;
    currentState = STATE_PROCESSING;
  }
}
```

---

## 📊 期待される改善

### レイテンシ比較

| フェーズ | 現在 (Whisper) | Deepgram | 削減 |
|---------|----------------|----------|------|
| 録音 | 5秒 | 5秒（並行処理）| - |
| STT処理 | 5.4秒（完了後） | ~1秒（並行）| -4.4秒 |
| GPT-4o初回トークン | 2.6秒 | 2.6秒 | - |
| **体感速度** | **8.9秒** | **6-7秒** | **-2~3秒** |

---

## 🚀 実装ステップ

1. ✅ Deepgram API仕様調査
2. → platformio.iniにArduinoWebsocketsを追加
3. → DeepgramAPIClientクラス実装
4. → config.hにDEEPGRAM_API_KEY追加
5. → main.cppで動作確認（まず接続テスト）
6. → リアルタイム録音実装
7. → ビルド＆テスト

---

## 📝 参考資料

- [Deepgram WebSocket API](https://developers.deepgram.com/docs/lower-level-websockets)
- [ArduinoWebsockets Library](https://github.com/gilmaimon/ArduinoWebsockets)
- [Using Sec-WebSocket-Protocol](https://developers.deepgram.com/docs/using-the-sec-websocket-protocol)

---

## ✅ 実装完了状況（2026-01-02）

### Phase 1B+: Deepgram WebSocket STT + VAD 実装完了

**実装済み機能:**
- ✅ DeepgramAPIClient完全実装（WebSocket STT）
- ✅ ArduinoWebsocketsライブラリパッチ適用（SSL対応）
- ✅ **VAD (Voice Activity Detection) 実装**
  - RMS-based silence detection (threshold: 150)
  - 2秒無音で自動停止
  - 非ブロッキング録音（10msチャンク処理）
- ✅ AudioRecorder改修（VAD対応）
- ✅ 複数final results連結処理
- ✅ エンドツーエンドテスト成功

**実測パフォーマンス:**
- Recording: ~10 seconds (VAD auto-stop after 2s silence)
- STT: 12.8 seconds (28% faster than Whisper 17.9s)
- Recognition accuracy: 98-100% confidence (Deepgram Nova-2)
- **Time to first speech: 15.7 seconds** (37% faster than Phase 1A+ 25s)
- Cost: ~$0.0007/interaction (~0.1円)

**技術的知見:**
- ArduinoWebsockets v0.5.4: `setInsecure()`バグ → ライブラリパッチで解決
- Deepgram: 複数final results返却 → 連結処理で対応
- VAD: RMS閾値150、2秒無音判定で実用レベルの精度
- 非ブロッキング録音: 10msチャンクでCPU負荷minimal

**設計との差異:**
- 当初設計: リアルタイム録音＋並行送信（200ms単位）
- 実装: 録音完了後に一括送信（シンプル化）
  - 理由: デバイスメモリに余裕あり、実装簡素化優先
  - 結果: STT 12.8秒で十分高速、リアルタイム送信不要と判断
