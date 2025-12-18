/*
 * VoiceAPIClient.cpp
 *
 * Implementation of voice API client for shopping list backend
 */

#include "VoiceAPIClient.h"
#include <base64.h>  // ESP32 base64 library

// Global VoiceAPIClient instance
VoiceAPIClient APIClient;

VoiceAPIClient::VoiceAPIClient()
  : apiEndpoint("")
  , userID("default_user")
  , lastError("") {
}

VoiceAPIClient::~VoiceAPIClient() {
  disconnectWiFi();
}

bool VoiceAPIClient::connectWiFi(const char* ssid, const char* password, uint32_t timeoutMs) {
  Serial.println("[WIFI] Connecting to WiFi...");
  Serial.printf("[WIFI] SSID: %s\n", ssid);

  // Disconnect if already connected
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WIFI] Already connected, disconnecting first...");
    WiFi.disconnect();
    delay(100);
  }

  // Start connection
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  // Wait for connection
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - startTime > timeoutMs) {
      Serial.println("[WIFI] ✗ Connection timeout");
      lastError = "WiFi connection timeout";
      return false;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("[WIFI] ✓ Connected successfully");
  Serial.printf("[WIFI] IP Address: %s\n", WiFi.localIP().toString().c_str());
  Serial.printf("[WIFI] Signal strength: %d dBm\n", WiFi.RSSI());

  return true;
}

bool VoiceAPIClient::isWiFiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

void VoiceAPIClient::disconnectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WIFI] Disconnecting...");
    WiFi.disconnect();
  }
}

String VoiceAPIClient::getLocalIP() const {
  return WiFi.localIP().toString();
}

void VoiceAPIClient::setAPIEndpoint(const char* url) {
  apiEndpoint = String(url);
  Serial.printf("[API] Endpoint set to: %s\n", url);
}

void VoiceAPIClient::setUserID(const char* userId) {
  userID = String(userId);
  Serial.printf("[API] User ID set to: %s\n", userId);
}

String VoiceAPIClient::base64Encode(const std::vector<uint8_t>& data) {
  // Use ESP32's built-in base64 encoding
  return base64::encode(data.data(), data.size());
}

APIResponse VoiceAPIClient::sendAudio(const std::vector<uint8_t>& audioData) {
  APIResponse response;
  response.success = false;
  response.httpCode = 0;

  // Check WiFi connection
  if (!isWiFiConnected()) {
    Serial.println("[API] ERROR: Not connected to WiFi");
    lastError = "Not connected to WiFi";
    response.error = lastError;
    return response;
  }

  // Check endpoint
  if (apiEndpoint.length() == 0) {
    Serial.println("[API] ERROR: API endpoint not set");
    lastError = "API endpoint not set";
    response.error = lastError;
    return response;
  }

  Serial.println("[API] Sending audio to backend...");
  Serial.printf("[API] Audio data size: %d bytes\n", audioData.size());
  Serial.printf("[API] Free heap before encoding: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Encode audio to base64
  Serial.println("[API] Encoding to base64...");
  String audioBase64 = base64Encode(audioData);
  Serial.printf("[API] Base64 size: %d bytes\n", audioBase64.length());
  Serial.printf("[API] Free heap after encoding: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Create JSON payload
  StaticJsonDocument<1024> jsonDoc;
  jsonDoc["audio"] = audioBase64;
  jsonDoc["user_id"] = userID;
  jsonDoc["sample_rate"] = 16000;
  jsonDoc["channels"] = 1;

  String jsonPayload;
  serializeJson(jsonDoc, jsonPayload);

  Serial.printf("[API] Payload size: %d bytes\n", jsonPayload.length());

  // Send HTTP POST request
  http.begin(apiEndpoint);
  http.addHeader("Content-Type", "application/json");

  Serial.println("[API] Sending POST request...");
  unsigned long startTime = millis();

  int httpCode = http.POST(jsonPayload);

  unsigned long duration = millis() - startTime;
  Serial.printf("[API] Request completed in %lu ms\n", duration);
  Serial.printf("[API] HTTP status code: %d\n", httpCode);

  response.httpCode = httpCode;

  // Handle response
  if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
    String responseBody = http.getString();
    Serial.printf("[API] Response size: %d bytes\n", responseBody.length());
    Serial.println("[API] Response body:");
    Serial.println(responseBody);

    response = parseResponse(responseBody, httpCode);
  } else if (httpCode > 0) {
    // HTTP error
    String errorMsg = http.getString();
    Serial.printf("[API] ✗ HTTP error: %d\n", httpCode);
    Serial.printf("[API] Error message: %s\n", errorMsg.c_str());

    lastError = "HTTP error: " + String(httpCode);
    response.error = lastError;
  } else {
    // Connection error
    Serial.printf("[API] ✗ Connection error: %s\n", http.errorToString(httpCode).c_str());

    lastError = "Connection error: " + http.errorToString(httpCode);
    response.error = lastError;
  }

  http.end();
  return response;
}

APIResponse VoiceAPIClient::parseResponse(const String& jsonString, int httpCode) {
  APIResponse response;
  response.httpCode = httpCode;

  // Parse JSON
  StaticJsonDocument<1024> doc;
  DeserializationError error = deserializeJson(doc, jsonString);

  if (error) {
    Serial.printf("[API] ✗ JSON parse error: %s\n", error.c_str());
    lastError = "JSON parse error";
    response.success = false;
    response.error = lastError;
    return response;
  }

  // Extract fields
  response.success = doc["success"] | false;
  response.text = doc["text"] | "";
  response.action = doc["action"] | "";
  response.error = doc["error"] | "";

  if (response.success) {
    Serial.println("[API] ✓ Request successful");
    Serial.printf("[API] Action: %s\n", response.action.c_str());
    Serial.printf("[API] Response text: %s\n", response.text.c_str());
  } else {
    Serial.println("[API] ✗ Request failed");
    Serial.printf("[API] Error: %s\n", response.error.c_str());
    lastError = response.error;
  }

  return response;
}
