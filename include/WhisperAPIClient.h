/*
 * WhisperAPIClient.h
 *
 * Direct OpenAI Whisper API client for speech-to-text
 * Phase 1A: On-device STT with direct API calls
 */

#ifndef WHISPER_API_CLIENT_H
#define WHISPER_API_CLIENT_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <vector>

// Whisper API response structure
struct WhisperResponse {
  bool success;
  String text;          // Transcribed text
  String error;         // Error message (if success=false)
  int httpCode;         // HTTP status code
};

class WhisperAPIClient {
public:
  WhisperAPIClient();
  ~WhisperAPIClient();

  // WiFi connection
  bool connectWiFi(const char* ssid, const char* password, uint32_t timeoutMs = 10000);
  bool isWiFiConnected() const;
  void disconnectWiFi();
  String getLocalIP() const;

  // API configuration
  void setAPIKey(const char* apiKey);

  // Send audio to Whisper API for transcription
  // audioData: WAV file data (header + PCM)
  // Returns: Whisper API response with transcribed text
  WhisperResponse transcribe(const std::vector<uint8_t>& audioData);

  // Get last error message
  String getLastError() const { return lastError; }

private:
  String apiKey;
  String lastError;
  WiFiClientSecure secureClient;

  // Whisper API endpoint
  static const char* WHISPER_API_URL;

  // Helper: Generate multipart/form-data boundary
  String generateBoundary();

  // Helper: Create multipart/form-data body
  std::vector<uint8_t> createMultipartBody(const std::vector<uint8_t>& audioData, const String& boundary);
};

// Global instance
extern WhisperAPIClient WhisperClient;

#endif // WHISPER_API_CLIENT_H
