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

// Chat API response structure
struct ChatResponse {
  bool success;
  String message;       // AI response message
  String error;         // Error message (if success=false)
  int httpCode;         // HTTP status code
};

class ChatAPIClient {
public:
  ChatAPIClient();
  ~ChatAPIClient();

  // API configuration
  void setAPIKey(const char* apiKey);
  void setSystemPrompt(const char* prompt);

  // Chat completion
  // userMessage: User's input text
  // Returns: AI response
  ChatResponse chat(const String& userMessage);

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
  String createRequestBody(const String& userMessage);
};

// Global ChatAPIClient instance
extern ChatAPIClient ChatClient;

#endif // CHAT_API_CLIENT_H
