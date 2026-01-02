/*
 * DeepgramAPIClient.h
 *
 * Deepgram WebSocket STT client
 * Real-time speech-to-text using WebSocket streaming
 */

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
  float confidence;       // Confidence score (0.0-1.0)
  String error;           // Error message (if success=false)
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

  // Send close frame to get final results
  bool sendClose();

  // Process incoming messages (call in loop)
  void loop();

  // Set callback for streaming results
  void setCallback(DeepgramCallback callback);

  // Get last error
  String getLastError() const { return lastError; }

  // Check connection status
  bool isConnected();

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

// Global DeepgramAPIClient instance
extern DeepgramAPIClient DeepgramClient;

#endif // DEEPGRAM_API_CLIENT_H
