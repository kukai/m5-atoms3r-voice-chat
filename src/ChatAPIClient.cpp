/*
 * ChatAPIClient.cpp
 *
 * Implementation of OpenAI Chat Completion API client
 */

#include "ChatAPIClient.h"
#include <ArduinoJson.h>

// Global ChatAPIClient instance
ChatAPIClient ChatClient;

// Chat API endpoint
const char* ChatAPIClient::CHAT_API_URL = "https://api.openai.com/v1/chat/completions";

// Default system prompt - simple and natural Japanese conversation
const char* ChatAPIClient::DEFAULT_SYSTEM_PROMPT =
  "あなたは親しみやすいAIアシスタントです。"
  "簡潔で自然な日本語で答えてください。"
  "回答は2-3文程度に抑えてください。";

ChatAPIClient::ChatAPIClient()
  : apiKey("")
  , systemPrompt(DEFAULT_SYSTEM_PROMPT)
  , lastError("") {
  // Configure secure client to skip certificate verification
  secureClient.setInsecure();

  // TCP optimization: disable Nagle's algorithm for lower latency
  secureClient.setNoDelay(true);

  // Note: Don't reserve PSRAM vector - it can cause issues during early init
  // conversationHistory will grow dynamically as needed
}

ChatAPIClient::~ChatAPIClient() {
}

void ChatAPIClient::setAPIKey(const char* key) {
  apiKey = String(key);
  Serial.println("[CHAT] API key configured");
}

void ChatAPIClient::setSystemPrompt(const char* prompt) {
  systemPrompt = String(prompt);
  Serial.printf("[CHAT] System prompt updated: %s\n", prompt);
}

void ChatAPIClient::clearHistory() {
  conversationHistory.clear();
  Serial.println("[CHAT] Conversation history cleared");
}

void ChatAPIClient::addToHistory(const String& role, const String& content) {
  // FIFO management: remove oldest pair (2 messages) if at max capacity
  if (conversationHistory.size() >= MAX_HISTORY_SIZE) {
    Serial.println("[CHAT] History at max capacity, removing oldest 2 messages");
    conversationHistory.erase(conversationHistory.begin(), conversationHistory.begin() + 2);
  }

  // Add new message to history
  conversationHistory.push_back({role, content});

  Serial.printf("[CHAT] History updated: %d messages, SRAM: %d bytes, PSRAM: %d bytes\n",
                conversationHistory.size(), ESP.getFreeHeap(), ESP.getFreePsram());
}

String ChatAPIClient::createRequestBody(const String& userMessage, bool streaming) {
  // Create JSON request body (increased size for conversation history)
  DynamicJsonDocument doc(4096);

  doc["model"] = "gpt-4o-mini";
  doc["temperature"] = 0.7;
  doc["max_tokens"] = 150;  // Keep responses short

  // Enable streaming if requested
  if (streaming) {
    doc["stream"] = true;
  }

  JsonArray messages = doc.createNestedArray("messages");

  // 1. System prompt (always first)
  JsonObject systemMsg = messages.createNestedObject();
  systemMsg["role"] = "system";
  systemMsg["content"] = systemPrompt;

  // 2. Conversation history (in chronological order)
  for (const auto& msg : conversationHistory) {
    JsonObject historyMsg = messages.createNestedObject();
    historyMsg["role"] = msg.role;
    historyMsg["content"] = msg.content;
  }

  // 3. Current user message
  JsonObject userMsg = messages.createNestedObject();
  userMsg["role"] = "user";
  userMsg["content"] = userMessage;

  String requestBody;
  serializeJson(doc, requestBody);

  return requestBody;
}

ChatResponse ChatAPIClient::chat(const String& userMessage) {
  ChatResponse response;
  response.success = false;
  response.httpCode = 0;

  // Check API key
  if (apiKey.length() == 0) {
    Serial.println("[CHAT] ERROR: API key not set");
    lastError = "API key not set";
    response.error = lastError;
    return response;
  }

  Serial.println("[CHAT] Generating response...");
  Serial.printf("[CHAT] User message: %s\n", userMessage.c_str());
  Serial.printf("[CHAT] Free heap: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Create request body
  String requestBody = createRequestBody(userMessage);
  Serial.printf("[CHAT] Request body size: %d bytes\n", requestBody.length());

  // Initialize HTTPClient with secure connection
  HTTPClient http;
  http.begin(secureClient, CHAT_API_URL);

  // Set headers
  http.addHeader("Authorization", "Bearer " + apiKey);
  http.addHeader("Content-Type", "application/json");

  // Set timeout
  http.setTimeout(30000);  // 30 seconds

  Serial.println("[CHAT] Sending POST request...");
  unsigned long startTime = millis();

  int httpCode = http.POST(requestBody);

  unsigned long duration = millis() - startTime;
  Serial.printf("[CHAT] Request completed in %lu ms\n", duration);
  Serial.printf("[CHAT] HTTP status code: %d\n", httpCode);

  response.httpCode = httpCode;

  // Handle response
  if (httpCode == HTTP_CODE_OK) {
    String responseBody = http.getString();
    Serial.printf("[CHAT] Response size: %d bytes\n", responseBody.length());

    // Parse JSON response
    DynamicJsonDocument doc(4096);
    DeserializationError error = deserializeJson(doc, responseBody);

    if (error) {
      Serial.printf("[CHAT] ✗ JSON parse error: %s\n", error.c_str());
      lastError = "JSON parse error";
      response.error = lastError;
    } else {
      // Extract AI response message
      const char* content = doc["choices"][0]["message"]["content"];

      if (content != nullptr) {
        response.message = String(content);
        response.success = true;

        Serial.println("[CHAT] ✓ Response received");
        Serial.printf("[CHAT] AI: %s\n", response.message.c_str());

        // Add to conversation history
        addToHistory("user", userMessage);
        addToHistory("assistant", response.message);
      } else {
        Serial.println("[CHAT] ✗ Empty response");
        lastError = "Empty response";
        response.error = lastError;
      }
    }
  } else if (httpCode > 0) {
    // HTTP error
    String errorMsg = http.getString();
    Serial.printf("[CHAT] ✗ HTTP error: %d\n", httpCode);
    Serial.printf("[CHAT] Error message: %s\n", errorMsg.c_str());

    lastError = "HTTP error: " + String(httpCode);
    response.error = lastError;
  } else {
    // Connection error
    Serial.printf("[CHAT] ✗ Connection error: %s\n", http.errorToString(httpCode).c_str());

    lastError = "Connection error: " + http.errorToString(httpCode);
    response.error = lastError;
  }

  http.end();
  return response;
}

String ChatAPIClient::processSSELine(const String& line, bool& isComplete, bool& hasError) {
  // Initialize flags
  isComplete = false;
  hasError = false;

  // Skip empty lines
  if (line.length() == 0) {
    return "";
  }

  // Check for "data: " prefix (SSE format)
  if (!line.startsWith("data: ")) {
    return "";
  }

  // Remove "data: " prefix (6 characters)
  String jsonStr = line.substring(6);
  jsonStr.trim();

  // Check for [DONE] marker
  if (jsonStr == "[DONE]") {
    isComplete = true;
    return "";
  }

  // Parse JSON chunk
  StaticJsonDocument<1024> doc;
  DeserializationError error = deserializeJson(doc, jsonStr);

  if (error) {
    Serial.printf("[CHAT] SSE parse error: %s\n", error.c_str());
    hasError = true;
    return "";
  }

  // Extract delta content
  const char* content = doc["choices"][0]["delta"]["content"];
  if (content != nullptr) {
    return String(content);
  }

  // Check for finish_reason (indicates completion)
  const char* finishReason = doc["choices"][0]["finish_reason"];
  if (finishReason != nullptr && String(finishReason) == "stop") {
    isComplete = true;
  }

  return "";
}

ChatResponse ChatAPIClient::chatStreaming(const String& userMessage, StreamChunkCallback onChunk) {
  ChatResponse response;
  response.success = false;
  response.httpCode = 0;

  // Check API key
  if (apiKey.length() == 0) {
    Serial.println("[CHAT] ERROR: API key not set");
    lastError = "API key not set";
    response.error = lastError;
    return response;
  }

  Serial.println("[CHAT] Generating streaming response...");
  Serial.printf("[CHAT] User message: %s\n", userMessage.c_str());
  Serial.printf("[CHAT] Free heap: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Create streaming request body
  String requestBody = createRequestBody(userMessage, true);
  Serial.printf("[CHAT] Request body size: %d bytes\n", requestBody.length());

  // Initialize HTTPClient with secure connection
  HTTPClient http;
  http.begin(secureClient, CHAT_API_URL);

  // Set headers
  http.addHeader("Authorization", "Bearer " + apiKey);
  http.addHeader("Content-Type", "application/json");

  // Set timeout
  http.setTimeout(30000);  // 30 seconds

  Serial.println("[CHAT] Sending streaming POST request...");
  unsigned long startTime = millis();
  unsigned long firstTokenTime = 0;

  int httpCode = http.POST(requestBody);

  response.httpCode = httpCode;

  // Handle streaming response
  if (httpCode == HTTP_CODE_OK) {
    Serial.println("[CHAT] ✓ Streaming started");

    // Get stream pointer
    WiFiClient* stream = http.getStreamPtr();

    String fullMessage = "";
    bool streamComplete = false;
    bool streamError = false;
    int chunkCount = 0;

    // Read stream line by line
    while (http.connected() && !streamComplete && !streamError) {
      if (stream->available()) {
        String line = stream->readStringUntil('\n');

        // Process SSE line
        bool isComplete = false;
        bool hasError = false;
        String content = processSSELine(line, isComplete, hasError);

        if (hasError) {
          streamError = true;
          break;
        }

        if (isComplete) {
          streamComplete = true;
          break;
        }

        // If we got content, accumulate and call callback
        if (content.length() > 0) {
          // Record first token time
          if (firstTokenTime == 0) {
            firstTokenTime = millis();
            Serial.printf("[CHAT] ✓ First token received in %lu ms\n",
                         firstTokenTime - startTime);
          }

          fullMessage += content;
          chunkCount++;

          // Call user callback
          if (onChunk) {
            bool continueStreaming = onChunk(content);
            if (!continueStreaming) {
              Serial.println("[CHAT] Streaming aborted by callback");
              streamComplete = true;
              break;
            }
          }
        }
      }

      // Small delay to prevent tight loop
      delay(1);
    }

    unsigned long duration = millis() - startTime;
    Serial.printf("[CHAT] Streaming completed in %lu ms\n", duration);
    Serial.printf("[CHAT] Received %d chunks, %d total characters\n",
                  chunkCount, fullMessage.length());

    if (streamError) {
      Serial.println("[CHAT] ✗ Streaming error occurred");
      lastError = "Streaming error";
      response.error = lastError;
    } else if (fullMessage.length() > 0) {
      response.success = true;
      response.message = fullMessage;

      Serial.println("[CHAT] ✓ Streaming response received");
      Serial.printf("[CHAT] AI: %s\n", response.message.c_str());

      // Add to conversation history
      addToHistory("user", userMessage);
      addToHistory("assistant", fullMessage);
    } else {
      Serial.println("[CHAT] ✗ Empty streaming response");
      lastError = "Empty response";
      response.error = lastError;
    }

  } else if (httpCode > 0) {
    // HTTP error
    String errorMsg = http.getString();
    Serial.printf("[CHAT] ✗ HTTP error: %d\n", httpCode);
    Serial.printf("[CHAT] Error message: %s\n", errorMsg.c_str());

    lastError = "HTTP error: " + String(httpCode);
    response.error = lastError;
  } else {
    // Connection error
    Serial.printf("[CHAT] ✗ Connection error: %s\n", http.errorToString(httpCode).c_str());

    lastError = "Connection error: " + http.errorToString(httpCode);
    response.error = lastError;
  }

  http.end();
  return response;
}
