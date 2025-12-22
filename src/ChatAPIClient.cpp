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
  , lastError("")
  , lastUserMessage("") {
  // Configure secure client to skip certificate verification
  secureClient.setInsecure();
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
  lastUserMessage = "";
  Serial.println("[CHAT] Conversation history cleared");
}

String ChatAPIClient::createRequestBody(const String& userMessage) {
  // Create JSON request body
  DynamicJsonDocument doc(2048);

  doc["model"] = "gpt-4o-mini";
  doc["temperature"] = 0.7;
  doc["max_tokens"] = 150;  // Keep responses short

  JsonArray messages = doc.createNestedArray("messages");

  // System prompt
  JsonObject systemMsg = messages.createNestedObject();
  systemMsg["role"] = "system";
  systemMsg["content"] = systemPrompt;

  // User message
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

        // Update history
        lastUserMessage = userMessage;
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
