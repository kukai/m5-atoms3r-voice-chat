/*
 * M5 AtomS3R Shopping List Voice Agent - Main Application
 *
 * Complete implementation with recording, API communication, and TTS
 */

#include <M5Unified.h>
#include "AudioRecorder.h"
#include "VoiceAPIClient.h"
#include "AquesTalkTTS.h"

// Configuration - try to include config.h, otherwise use defaults
#if __has_include("config.h")
  #include "config.h"
#endif

// Define defaults if not already defined in config.h
#ifndef WIFI_SSID
  #warning "config.h not found, using defaults. Copy config.h.example to config.h"
  #define WIFI_SSID "your_wifi_ssid"
  #define WIFI_PASSWORD "your_wifi_password"
  #define API_ENDPOINT "http://192.168.1.100:8000/api/voice"
  #define USER_ID "test_user"
  #define RECORDING_SAMPLE_RATE 16000
  #define MAX_RECORDING_DURATION 5
  #define TTS_SPEED 100
  #define SPEAKER_VOLUME 30
#endif

// Test mode: allows testing without API server
// - WiFi connection is attempted but failure doesn't stop initialization
// - API calls return dummy responses
// - All hardware features (LED, button, mic, speaker) work normally
#ifndef TEST_MODE
  #define TEST_MODE 1  // Set to 0 when API server is ready
#endif

// Application state
enum AppState {
  STATE_INIT,
  STATE_IDLE,
  STATE_RECORDING,
  STATE_PROCESSING,
  STATE_SPEAKING,
  STATE_ERROR
};

AppState currentState = STATE_INIT;
String errorMessage = "";

// LED colors for different states
const uint32_t COLOR_IDLE = 0x001000;      // Green
const uint32_t COLOR_RECORDING = 0x100000; // Red
const uint32_t COLOR_PROCESSING = 0x101000; // Yellow
const uint32_t COLOR_SPEAKING = 0x000010;  // Blue
const uint32_t COLOR_ERROR = 0x100010;     // Purple

// Function declarations
void setLED(uint32_t color);
void displayMessage(const char* line1, const char* line2 = nullptr);
void handleStateInit();
void handleStateIdle();
void handleStateRecording();
void handleStateProcessing();
void handleStateSpeaking();
void handleStateError();
void playBeep(uint16_t freq, uint16_t duration);

void setup() {
  // M5Stack configuration
  auto cfg = M5.config();
  cfg.external_speaker.atomic_echo = true;
  M5.begin(cfg);

  // Serial initialization
  Serial.begin(115200);
  delay(100);

  Serial.println("========================================");
  Serial.println("  M5 AtomS3R Shopping List Voice Agent");
  Serial.println("========================================");
  Serial.println();

  // Speaker initialization
  M5.Speaker.setVolume(SPEAKER_VOLUME);
  Serial.printf("[INIT] Speaker volume: %d\n", SPEAKER_VOLUME);

  // Display initialization
  displayMessage("Starting...");

  currentState = STATE_INIT;
}

void loop() {
  M5.update();

  switch (currentState) {
    case STATE_INIT:
      handleStateInit();
      break;

    case STATE_IDLE:
      handleStateIdle();
      break;

    case STATE_RECORDING:
      handleStateRecording();
      break;

    case STATE_PROCESSING:
      handleStateProcessing();
      break;

    case STATE_SPEAKING:
      handleStateSpeaking();
      break;

    case STATE_ERROR:
      handleStateError();
      break;
  }

  delay(10);
}

void handleStateInit() {
  Serial.println("[INIT] Initializing components...");

  // Initialize TTS
  Serial.println("[INIT] Initializing TTS...");
  int ttsResult = TTS.createK();
  if (ttsResult != 0) {
    Serial.printf("[INIT] ERROR: TTS initialization failed: %d\n", ttsResult);
    errorMessage = "TTS初期化失敗";
    currentState = STATE_ERROR;
    return;
  }
  Serial.println("[INIT] ✓ TTS initialized");

  // Connect to WiFi (do this before audio setup)
  Serial.println("[INIT] Connecting to WiFi...");
  displayMessage("WiFi", "Connecting...");

  bool wifiConnected = APIClient.connectWiFi(WIFI_SSID, WIFI_PASSWORD, 15000);

  if (wifiConnected) {
    Serial.println("[INIT] ✓ WiFi connected");

    // Configure API client
    APIClient.setAPIEndpoint(API_ENDPOINT);
    APIClient.setUserID(USER_ID);
    Serial.println("[INIT] ✓ API client configured");
  } else {
    Serial.println("[INIT] ERROR: WiFi connection failed");

    #if TEST_MODE
      Serial.println("[TEST_MODE] Continuing without WiFi...");
      Serial.println("[TEST_MODE] Hardware features will work, API calls will use dummy responses");
    #else
      errorMessage = "WiFi接続失敗";
      currentState = STATE_ERROR;
      return;
    #endif
  }

  // Play startup sound and greeting BEFORE initializing recorder
  // (because recorder will disable speaker and enable mic)
  playBeep(880, 100);
  delay(100);
  playBeep(1320, 100);

  // Speak greeting
  TTS.playK("準備完了。ボタンを押してください", TTS_SPEED);

  // IMPORTANT: Initialize Audio Recorder LAST
  // This will disable speaker and enable microphone
  Serial.println("[INIT] Initializing audio recorder...");
  Serial.println("[INIT] (This will disable speaker and enable microphone)");
  if (!Recorder.begin(RECORDING_SAMPLE_RATE, MAX_RECORDING_DURATION)) {
    Serial.println("[INIT] ERROR: Audio recorder initialization failed");
    errorMessage = "録音機能初期化失敗";
    currentState = STATE_ERROR;
    return;
  }
  Serial.println("[INIT] ✓ Audio recorder initialized");

  // Initialization complete
  Serial.println();
  Serial.println("[INIT] ✓ All components initialized successfully");
  Serial.println("[READY] Press button to start recording");
  Serial.println();

  displayMessage("Ready", "Press Btn");
  setLED(COLOR_IDLE);
  currentState = STATE_IDLE;
}

void handleStateIdle() {
  // Wait for button press
  if (M5.BtnA.wasPressed()) {
    Serial.println("[IDLE] Button pressed, starting recording");

    displayMessage("Recording...");
    setLED(COLOR_RECORDING);
    playBeep(880, 100);

    if (Recorder.startRecording()) {
      currentState = STATE_RECORDING;
    } else {
      Serial.println("[IDLE] ERROR: Failed to start recording");
      errorMessage = "録音開始失敗";
      currentState = STATE_ERROR;
    }
  }
}

void handleStateRecording() {
  // Check for manual stop
  if (M5.BtnA.wasPressed()) {
    Serial.println("[RECORDING] Manual stop requested");
    Recorder.stopRecording();
    playBeep(440, 100);

    if (Recorder.getSampleCount() > 0) {
      currentState = STATE_PROCESSING;
    } else {
      Serial.println("[RECORDING] No data recorded");
      errorMessage = "音声データなし";
      currentState = STATE_ERROR;
    }
    return;
  }

  // Continue recording
  if (!Recorder.record()) {
    // Recording finished (max duration or buffer full)
    Serial.println("[RECORDING] Recording complete");
    playBeep(440, 100);
    delay(50);
    playBeep(440, 100);

    if (Recorder.getSampleCount() > 0) {
      currentState = STATE_PROCESSING;
    } else {
      Serial.println("[RECORDING] No data recorded");
      errorMessage = "音声データなし";
      currentState = STATE_ERROR;
    }
  }
}

void handleStateProcessing() {
  static bool processingStarted = false;

  if (!processingStarted) {
    Serial.println("[PROCESSING] Processing audio...");
    displayMessage("Processing...");
    setLED(COLOR_PROCESSING);
    processingStarted = true;

    // Log memory before processing
    Serial.printf("[PROCESSING] Free heap: %d bytes, Free PSRAM: %d bytes\n",
                  ESP.getFreeHeap(), ESP.getFreePsram());

    // Get WAV data
    Serial.println("[PROCESSING] Generating WAV data...");
    std::vector<uint8_t> wavData = Recorder.getWAVData();
    Serial.printf("[PROCESSING] WAV size: %d bytes\n", wavData.size());

    // IMPORTANT: Clear recording buffer immediately to free ~160KB
    Serial.println("[PROCESSING] Clearing recording buffer to free memory...");
    Recorder.clear();
    Serial.printf("[PROCESSING] Free heap: %d bytes, Free PSRAM: %d bytes\n",
                  ESP.getFreeHeap(), ESP.getFreePsram());

    // Send to API or use dummy response in TEST_MODE
    APIResponse response;

    #if TEST_MODE
      Serial.println("[TEST_MODE] Using dummy response (API server not available)");
      response.success = true;
      response.text = "テストモードで動作中です。録音機能は正常です";
      response.httpCode = 200;
      delay(500); // Simulate network delay
    #else
      Serial.println("[PROCESSING] Sending to backend API...");
      response = APIClient.sendAudio(wavData);
    #endif

    // Handle response
    if (response.success && response.text.length() > 0) {
      Serial.println("[PROCESSING] ✓ Request successful");
      Serial.printf("[PROCESSING] Response: %s\n", response.text.c_str());

      // Speak response
      displayMessage("Speaking...");
      setLED(COLOR_SPEAKING);
      TTS.playK(response.text.c_str(), TTS_SPEED);

      // Return to idle
      displayMessage("Ready", "Press Btn");
      setLED(COLOR_IDLE);
      processingStarted = false;
      currentState = STATE_IDLE;

    } else {
      Serial.println("[PROCESSING] ✗ Request failed");
      Serial.printf("[PROCESSING] Error: %s\n", response.error.c_str());

      errorMessage = "API通信失敗";
      if (response.error.length() > 0) {
        errorMessage = response.error;
      }

      processingStarted = false;
      currentState = STATE_ERROR;
    }
  }
}

void handleStateSpeaking() {
  // This state is handled synchronously in handleStateProcessing
  // Just wait for TTS to complete
  if (!M5.Speaker.isPlaying()) {
    currentState = STATE_IDLE;
    setLED(COLOR_IDLE);
    displayMessage("Ready", "Press Btn");
  }
}

void handleStateError() {
  static bool errorDisplayed = false;

  if (!errorDisplayed) {
    Serial.printf("[ERROR] %s\n", errorMessage.c_str());

    displayMessage("Error", errorMessage.c_str());
    setLED(COLOR_ERROR);

    // Play error sound
    playBeep(220, 200);
    delay(100);
    playBeep(220, 200);

    // Speak error message
    if (TTS.isInitialized()) {
      TTS.playK("エラーが発生しました", TTS_SPEED);
    }

    errorDisplayed = true;

    Serial.println("[ERROR] Press button to retry");
  }

  // Wait for button press to retry
  if (M5.BtnA.wasPressed()) {
    Serial.println("[ERROR] Retrying...");
    errorDisplayed = false;
    errorMessage = "";

    // Check WiFi connection
    if (!APIClient.isWiFiConnected()) {
      Serial.println("[ERROR] WiFi disconnected, reconnecting...");
      displayMessage("WiFi", "Reconnecting...");

      if (!APIClient.connectWiFi(WIFI_SSID, WIFI_PASSWORD, 15000)) {
        errorMessage = "WiFi再接続失敗";
        return;
      }
    }

    // Return to idle
    displayMessage("Ready", "Press Btn");
    setLED(COLOR_IDLE);
    currentState = STATE_IDLE;
  }
}

// Helper functions

void setLED(uint32_t color) {
  // AtomS3R has RGB LED on GPIO21 (WS2812)
  // Extract RGB components from 0xRRGGBB format
  uint8_t r = (color >> 16) & 0xFF;
  uint8_t g = (color >> 8) & 0xFF;
  uint8_t b = color & 0xFF;

  M5.Led.setAllColor(r, g, b);
}

void displayMessage(const char* line1, const char* line2) {
  if (M5.Display.width() > 0) {
    M5.Display.clear();
    M5.Display.setCursor(0, 0);
    M5.Display.setTextSize(1);
    M5.Display.println(line1);
    if (line2 != nullptr) {
      M5.Display.println(line2);
    }
  }
}

void playBeep(uint16_t freq, uint16_t duration) {
  M5.Speaker.tone(freq, duration);
  delay(duration + 20);
}
