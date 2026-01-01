/*
 * ChatAPIClient.h
 *
 * OpenAI Chat Completion API client (GPT-4o-mini)
 * For natural conversation responses
 */

#ifndef CHAT_API_CLIENT_H
#define CHAT_API_CLIENT_H

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <vector>
#include <functional>

// Chat API response structure
struct ChatResponse {
  bool success;
  String message;       // AI response message
  String error;         // Error message (if success=false)
  int httpCode;         // HTTP status code
};

// Streaming chunk callback
// Called for each text chunk received from streaming API
// Return true to continue, false to abort streaming
typedef std::function<bool(const String& chunk)> StreamChunkCallback;

class ChatAPIClient {
public:
  ChatAPIClient();
  ~ChatAPIClient();

  // API configuration
  void setAPIKey(const char* apiKey);
  void setSystemPrompt(const char* prompt);

  // Chat completion (blocking)
  // userMessage: User's input text
  // Returns: AI response
  ChatResponse chat(const String& userMessage);

  // Chat completion (streaming)
  // userMessage: User's input text
  // onChunk: Callback function called for each chunk
  // Returns: Complete response with all chunks combined
  ChatResponse chatStreaming(const String& userMessage, StreamChunkCallback onChunk);

  // Clear conversation history
  void clearHistory();

  // Get last error message
  String getLastError() const { return lastError; }

private:
  String apiKey;
  String systemPrompt;
  String lastError;
  WiFiClientSecure secureClient;

  // Conversation history (simple: last user message only for now)
  String lastUserMessage;

  // Chat API endpoint
  static const char* CHAT_API_URL;

  // Default system prompt
  static const char* DEFAULT_SYSTEM_PROMPT;

  // Helper: Create JSON request body
  String createRequestBody(const String& userMessage, bool streaming = false);

  // Helper: Process SSE line from streaming response
  // Returns: content from delta, or empty string if none
  String processSSELine(const String& line, bool& isComplete, bool& hasError);
};

// Global ChatAPIClient instance
extern ChatAPIClient ChatClient;

#endif // CHAT_API_CLIENT_H
