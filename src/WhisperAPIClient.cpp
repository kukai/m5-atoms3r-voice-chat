/*
 * WhisperAPIClient.cpp
 *
 * Implementation of OpenAI Whisper API client for speech-to-text
 */

#include "WhisperAPIClient.h"
#include <ArduinoJson.h>

// Global WhisperAPIClient instance
WhisperAPIClient WhisperClient;

// Whisper API endpoint
const char* WhisperAPIClient::WHISPER_API_URL = "https://api.openai.com/v1/audio/transcriptions";

WhisperAPIClient::WhisperAPIClient()
  : apiKey("")
  , lastError("") {
  // Configure secure client to skip certificate verification
  // Note: For production, consider using proper certificate verification
  secureClient.setInsecure();
}

WhisperAPIClient::~WhisperAPIClient() {
  disconnectWiFi();
}

bool WhisperAPIClient::connectWiFi(const char* ssid, const char* password, uint32_t timeoutMs) {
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

bool WhisperAPIClient::isWiFiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

void WhisperAPIClient::disconnectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WIFI] Disconnecting...");
    WiFi.disconnect();
  }
}

String WhisperAPIClient::getLocalIP() const {
  return WiFi.localIP().toString();
}

void WhisperAPIClient::setAPIKey(const char* key) {
  apiKey = String(key);
  Serial.println("[WHISPER] API key configured");
}

String WhisperAPIClient::generateBoundary() {
  // Generate a simple boundary string
  return "----WebKitFormBoundary" + String(random(100000000, 999999999));
}

std::vector<uint8_t> WhisperAPIClient::createMultipartBody(
    const std::vector<uint8_t>& audioData,
    const String& boundary) {

  std::vector<uint8_t> body;

  // Part 1: model field
  String part1 = "--" + boundary + "\r\n";
  part1 += "Content-Disposition: form-data; name=\"model\"\r\n\r\n";
  part1 += "whisper-1\r\n";

  // Part 2: file field (audio data)
  String part2 = "--" + boundary + "\r\n";
  part2 += "Content-Disposition: form-data; name=\"file\"; filename=\"audio.wav\"\r\n";
  part2 += "Content-Type: audio/wav\r\n\r\n";

  // Closing boundary
  String part3 = "\r\n--" + boundary + "--\r\n";

  // Calculate total size
  size_t totalSize = part1.length() + part2.length() + audioData.size() + part3.length();
  body.reserve(totalSize);

  // Append part 1
  for (size_t i = 0; i < part1.length(); i++) {
    body.push_back(part1[i]);
  }

  // Append part 2
  for (size_t i = 0; i < part2.length(); i++) {
    body.push_back(part2[i]);
  }

  // Append audio data
  body.insert(body.end(), audioData.begin(), audioData.end());

  // Append part 3
  for (size_t i = 0; i < part3.length(); i++) {
    body.push_back(part3[i]);
  }

  return body;
}

WhisperResponse WhisperAPIClient::transcribe(const std::vector<uint8_t>& audioData) {
  WhisperResponse response;
  response.success = false;
  response.httpCode = 0;

  // Check WiFi connection
  if (!isWiFiConnected()) {
    Serial.println("[WHISPER] ERROR: Not connected to WiFi");
    lastError = "Not connected to WiFi";
    response.error = lastError;
    return response;
  }

  // Check API key
  if (apiKey.length() == 0) {
    Serial.println("[WHISPER] ERROR: API key not set");
    lastError = "API key not set";
    response.error = lastError;
    return response;
  }

  Serial.println("[WHISPER] Transcribing audio...");
  Serial.printf("[WHISPER] Audio data size: %d bytes\n", audioData.size());
  Serial.printf("[WHISPER] Free heap: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Generate boundary for multipart/form-data
  String boundary = generateBoundary();

  // Create multipart body
  Serial.println("[WHISPER] Creating multipart body...");
  std::vector<uint8_t> requestBody = createMultipartBody(audioData, boundary);
  Serial.printf("[WHISPER] Request body size: %d bytes\n", requestBody.size());
  Serial.printf("[WHISPER] Free heap after body creation: %d bytes, Free PSRAM: %d bytes\n",
                ESP.getFreeHeap(), ESP.getFreePsram());

  // Initialize HTTPClient with secure connection
  HTTPClient http;
  http.begin(secureClient, WHISPER_API_URL);

  // Set headers
  http.addHeader("Authorization", "Bearer " + apiKey);
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);

  // Set timeout (Whisper API can take a while)
  http.setTimeout(30000);  // 30 seconds

  Serial.println("[WHISPER] Sending POST request...");
  unsigned long startTime = millis();

  int httpCode = http.POST(requestBody.data(), requestBody.size());

  unsigned long duration = millis() - startTime;
  Serial.printf("[WHISPER] Request completed in %lu ms\n", duration);
  Serial.printf("[WHISPER] HTTP status code: %d\n", httpCode);

  response.httpCode = httpCode;

  // Handle response
  if (httpCode == HTTP_CODE_OK) {
    String responseBody = http.getString();
    Serial.printf("[WHISPER] Response size: %d bytes\n", responseBody.length());
    Serial.println("[WHISPER] Response body:");
    Serial.println(responseBody);

    // Parse JSON response
    StaticJsonDocument<1024> doc;
    DeserializationError error = deserializeJson(doc, responseBody);

    if (error) {
      Serial.printf("[WHISPER] ✗ JSON parse error: %s\n", error.c_str());
      lastError = "JSON parse error";
      response.error = lastError;
    } else {
      // Extract transcribed text
      response.text = doc["text"] | "";

      if (response.text.length() > 0) {
        response.success = true;
        Serial.println("[WHISPER] ✓ Transcription successful");
        Serial.printf("[WHISPER] Text: %s\n", response.text.c_str());
      } else {
        Serial.println("[WHISPER] ✗ Empty transcription");
        lastError = "Empty transcription";
        response.error = lastError;
      }
    }
  } else if (httpCode > 0) {
    // HTTP error
    String errorMsg = http.getString();
    Serial.printf("[WHISPER] ✗ HTTP error: %d\n", httpCode);
    Serial.printf("[WHISPER] Error message: %s\n", errorMsg.c_str());

    lastError = "HTTP error: " + String(httpCode);
    response.error = lastError;
  } else {
    // Connection error
    Serial.printf("[WHISPER] ✗ Connection error: %s\n", http.errorToString(httpCode).c_str());

    lastError = "Connection error: " + http.errorToString(httpCode);
    response.error = lastError;
  }

  http.end();
  return response;
}
