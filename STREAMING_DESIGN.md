# Phase 1B: ストリーミング最適化 設計書

## 📋 調査結果サマリー

### OpenAI Streaming API仕様

**参考資料**:
- [Streaming events | OpenAI API Reference](https://platform.openai.com/docs/api-reference/responses-streaming)
- [Streaming API responses | OpenAI API](https://platform.openai.com/docs/guides/streaming-responses)
- [GitHub: openai-cookbook/How_to_stream_completions](https://github.com/openai/openai-cookbook/blob/main/examples/How_to_stream_completions.ipynb)

### SSE（Server-Sent Events）形式

#### 基本構造
```
data: {"id":"chatcmpl-xxx",...}
data: {"id":"chatcmpl-xxx",...}
data: [DONE]
```

#### チャンクの種類

**1. 初回チャンク（role設定）**
```json
data: {
  "id": "chatcmpl-123",
  "object": "chat.completion.chunk",
  "created": 1694268190,
  "model": "gpt-4o-mini",
  "choices": [{
    "index": 0,
    "delta": {
      "role": "assistant",
      "content": ""
    },
    "finish_reason": null
  }]
}
```

**2. コンテンツチャンク（テキスト片）**
```json
data: {
  "id": "chatcmpl-123",
  "object": "chat.completion.chunk",
  "created": 1694268190,
  "model": "gpt-4o-mini",
  "choices": [{
    "index": 0,
    "delta": {
      "content": "こん"
    },
    "finish_reason": null
  }]
}
```

**3. 最終チャンク（finish_reason設定）**
```json
data: {
  "id": "chatcmpl-123",
  "object": "chat.completion.chunk",
  "created": 1694268190,
  "model": "gpt-4o-mini",
  "choices": [{
    "index": 0,
    "delta": {},
    "finish_reason": "stop"
  }]
}
```

**4. ストリーム終了**
```
data: [DONE]
```

---

## 🏗️ ESP32実装設計

### 1. HTTPストリーム取得

```cpp
// ChatAPIClient::chatStreaming()
HTTPClient http;
http.begin(secureClient, CHAT_API_URL);
http.addHeader("Authorization", "Bearer " + apiKey);
http.addHeader("Content-Type", "application/json");

// stream: true を含むリクエスト
String requestBody = createStreamingRequestBody(userMessage);
int httpCode = http.POST(requestBody);

if (httpCode == HTTP_CODE_OK) {
  // ストリームポインタ取得
  WiFiClient* stream = http.getStreamPtr();

  // ストリーム処理ループ
  while (http.connected()) {
    if (stream->available()) {
      String line = stream->readStringUntil('\n');
      processSSELine(line);
    }
  }
}
```

### 2. SSEパース処理

```cpp
void processSSELine(const String& line) {
  // 空行はスキップ
  if (line.length() == 0) return;

  // "data: " プレフィックスをチェック
  if (!line.startsWith("data: ")) return;

  // "data: " を除去
  String jsonStr = line.substring(6);

  // [DONE] チェック
  if (jsonStr == "[DONE]") {
    streamComplete = true;
    return;
  }

  // JSON パース
  StaticJsonDocument<1024> doc;
  DeserializationError error = deserializeJson(doc, jsonStr);

  if (!error) {
    // delta.content を抽出
    const char* content = doc["choices"][0]["delta"]["content"];
    if (content != nullptr) {
      // コンテンツを蓄積
      accumulatedText += String(content);

      // 句点チェック
      if (checkSentenceEnd(accumulatedText)) {
        // TTS再生キューに追加
        enqueueTTS(accumulatedText);
        accumulatedText = "";
      }
    }

    // finish_reason チェック
    const char* finishReason = doc["choices"][0]["finish_reason"];
    if (finishReason != nullptr) {
      streamComplete = true;
    }
  }
}
```

### 3. 文区切り検出

```cpp
bool checkSentenceEnd(const String& text) {
  // 句点「。」で区切る
  return text.endsWith("。") ||
         text.endsWith("！") ||
         text.endsWith("？");
}
```

---

## 💾 メモリ使用量見積もり

### 現在のメモリ使用状況
- Flash: 79.3% (約1.4MB使用）
- RAM: 15.1% (約50KB使用）
- Free PSRAM: 約7.9MB

### ストリーミング追加による増加量

| 項目 | サイズ | 備考 |
|------|--------|------|
| **コード増加** | 約3-5KB | 新規メソッド、SSEパース処理 |
| **StaticJsonDocument** | 1KB×2 | パース用バッファ（スタック） |
| **蓄積バッファ** | 512B | accumulatedText（ヒープ） |
| **TTSキュー** | 2KB×3 | 3文バッファリング（ヒープ） |
| **合計（RAM）** | 約10KB | |

### メモリ安全性
- ✅ **Flash**: 79.3% → 約80% (余裕あり）
- ✅ **RAM**: 15.1% → 約18% (余裕あり）
- ✅ **PSRAM**: 7.9MB利用可能（大量のバッファリング可能）

---

## 🚀 実装計画

### Step 1: ChatAPIClient改修（コア機能）

**ファイル**: `ChatAPIClient.cpp`, `ChatAPIClient.h`

1. **新規メソッド追加**
   ```cpp
   // ストリーミング版chatメソッド
   ChatResponse chatStreaming(
     const String& userMessage,
     std::function<void(const String&)> onChunk
   );
   ```

2. **リクエストボディ生成**
   ```cpp
   String createStreamingRequestBody(const String& userMessage) {
     // stream: true を追加
     doc["stream"] = true;
   }
   ```

3. **SSEパース実装**
   - `processSSELine()`
   - `extractDeltaContent()`

### Step 2: 段階的TTS再生（メインループ統合）

**ファイル**: `main.cpp`, 新規 `TTSQueue.cpp`

1. **TTSQueue クラス**
   ```cpp
   class TTSQueue {
     std::queue<String> sentences;
     bool isPlaying = false;

     void enqueue(const String& text);
     void playNext();
     bool isEmpty();
   };
   ```

2. **メインループ統合**
   ```cpp
   // ストリーミング中にTTS再生
   ChatClient.chatStreaming(text, [](const String& chunk) {
     ttsQueue.enqueue(chunk);
   });

   // 並行処理
   while (!ttsQueue.isEmpty()) {
     ttsQueue.playNext();
   }
   ```

### Step 3: TCP最適化

**ファイル**: `ChatAPIClient.cpp`, `WhisperAPIClient.cpp`

```cpp
// コンストラクタで設定
secureClient.setNoDelay(true);
```

### Step 4: テスト・測定

1. **初回トークン到着時間**: `millis()` で測定
2. **TTS開始時間**: 最初の文再生開始まで
3. **全体レイテンシ**: 録音開始→最後のTTS終了

---

## 📊 期待される効果

### レイテンシ削減

| フェーズ | 現在 | 改善後 | 削減 |
|---------|------|--------|------|
| 録音 | 5秒 | 5秒 | - |
| Whisper | 4秒 | 3.5秒 | -0.5秒 (TCP最適化) |
| **GPT-4o-mini** | **12秒** | **3秒** | **-9秒** (初回トークン) |
| TTS（最初の文） | - | 2秒 | 早期開始 |
| **合計（体感）** | **25秒** | **10秒** | **-15秒** |

### ユーザー体験

- ✅ 録音終了から約10秒で最初の応答音声
- ✅ 長い応答でも段階的に聞こえる（待ち時間短縮）
- ✅ レスポンシブな印象

---

## 🔧 実装優先順位

1. **High**: ChatAPIClient ストリーミング実装
2. **High**: 基本的なTTS キュー（1文ずつ再生）
3. **Medium**: TCP最適化 (setNoDelay)
4. **Low**: 高度なバッファリング戦略（3文先読み等）

---

## 🚨 リスクと対策

### リスク1: メモリ不足
- **対策**: StaticJsonDocument使用、バッファサイズ制限

### リスク2: WiFi切断
- **対策**: タイムアウト設定、リトライロジック

### リスク3: TTS再生中の次チャンク処理
- **対策**: FreeRTOS タスク or ポーリングループ

---

## 次のステップ

1. ✅ 調査完了
2. → **ChatAPIClient::chatStreaming() 実装**
3. → 基本的なTTSキュー実装
4. → テスト・測定
