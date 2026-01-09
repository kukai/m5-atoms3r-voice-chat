/*
 * DeepgramAPIClient.cpp
 *
 * Implementation of Deepgram WebSocket STT client
 */

#include "DeepgramAPIClient.h"
#include <ArduinoJson.h>

// Global DeepgramAPIClient instance
DeepgramAPIClient DeepgramClient;

// Deepgram WebSocket endpoint
const char* DEEPGRAM_WS_HOST = "api.deepgram.com";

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
  // Build WebSocket URL with query parameters
  String url = "wss://";
  url += DEEPGRAM_WS_HOST;
  url += "/v1/listen";
  url += "?language=ja";
  url += "&encoding=linear16";
  url += "&sample_rate=16000";
  url += "&model=nova-2";
  url += "&interim_results=false";  // Only final results for now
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

  // Skip SSL certificate verification (for development)
  // Note: Requires patched ArduinoWebsockets library (see README.md)
  wsClient.setInsecure();

  // Set authentication using Sec-WebSocket-Protocol header
  // Format: "token, YOUR_API_KEY"
  wsClient.addHeader("Sec-WebSocket-Protocol", "token, " + apiKey);

  // Set event handlers
  wsClient.onMessage([this](WebsocketsMessage msg) {
    this->onMessage(msg);
  });

  wsClient.onEvent([this](WebsocketsEvent event, String data) {
    this->onEvent(event, data);
  });

  // Connect to WebSocket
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
    lastError = "WebSocket not connected";
    return false;
  }

  // Send binary data (PCM 16-bit little-endian)
  size_t byteCount = sampleCount * sizeof(int16_t);
  wsClient.sendBinary((const char*)audioData, byteCount);

  Serial.printf("[DEEPGRAM] Sent %d samples (%d bytes)\n", sampleCount, byteCount);
  return true;
}

bool DeepgramAPIClient::sendClose() {
  if (!wsClient.available()) {
    Serial.println("[DEEPGRAM] ERROR: WebSocket not connected");
    return false;
  }

  // Send empty binary frame to signal end of audio
  wsClient.sendBinary("", 0);
  Serial.println("[DEEPGRAM] Sent close frame");

  return true;
}

void DeepgramAPIClient::loop() {
  if (wsClient.available()) {
    wsClient.poll();
  }
}

bool DeepgramAPIClient::isConnected() {
  return wsClient.available();
}

void DeepgramAPIClient::onMessage(WebsocketsMessage message) {
  if (message.isText()) {
    Serial.printf("[DEEPGRAM] Received message: %s\n", message.data().c_str());

    // Parse JSON response
    // Note: Increased buffer size to handle Deepgram responses with word timings
    StaticJsonDocument<4096> doc;
    DeserializationError error = deserializeJson(doc, message.data());

    if (error) {
      Serial.printf("[DEEPGRAM] ✗ JSON parse error: %s\n", error.c_str());
      lastError = "JSON parse error";
      return;
    }

    // Extract transcript from response
    // Structure: {"channel":{"alternatives":[{"transcript":"...","confidence":0.99}]}, "is_final":true}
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
        Serial.printf("[DEEPGRAM] ✓ Final: \"%s\" (conf: %.2f)\n",
                     transcript, confidence);
      } else {
        Serial.printf("[DEEPGRAM] Interim: \"%s\"\n", transcript);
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
      Serial.println("[DEEPGRAM] ✓ WebSocket connection opened");
      break;

    case WebsocketsEvent::ConnectionClosed:
      Serial.println("[DEEPGRAM] WebSocket connection closed");
      break;

    case WebsocketsEvent::GotPing:
      Serial.println("[DEEPGRAM] Got ping");
      break;

    case WebsocketsEvent::GotPong:
      Serial.println("[DEEPGRAM] Got pong");
      break;
  }
}
