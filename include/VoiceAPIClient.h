/*
 * VoiceAPIClient.h
 *
 * HTTP client for shopping list voice API
 * Handles WiFi connection and API communication
 */

#ifndef VOICE_API_CLIENT_H
#define VOICE_API_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <vector>
#include <ArduinoJson.h>

// API response structure
struct APIResponse {
  bool success;
  String text;          // Response text to speak
  String action;        // Action performed (add_item, list_items, etc.)
  String error;         // Error message (if success=false)
  int httpCode;         // HTTP status code
};

class VoiceAPIClient {
public:
  VoiceAPIClient();
  ~VoiceAPIClient();

  // WiFi connection
  bool connectWiFi(const char* ssid, const char* password, uint32_t timeoutMs = 10000);
  bool isWiFiConnected() const;
  void disconnectWiFi();
  String getLocalIP() const;

  // API endpoint configuration
  void setAPIEndpoint(const char* url);
  void setUserID(const char* userId);

  // Send audio to backend API
  // audioData: WAV file data (header + PCM)
  // Returns: API response structure
  APIResponse sendAudio(const std::vector<uint8_t>& audioData);

  // Get last error message
  String getLastError() const { return lastError; }

private:
  String apiEndpoint;
  String userID;
  String lastError;
  HTTPClient http;

  // Helper: Encode binary data to base64
  String base64Encode(const std::vector<uint8_t>& data);

  // Helper: Parse JSON response
  APIResponse parseResponse(const String& jsonString, int httpCode);
};

// Global VoiceAPIClient instance
extern VoiceAPIClient APIClient;

#endif // VOICE_API_CLIENT_H
