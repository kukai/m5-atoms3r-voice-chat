/*
 * M5 Atom Echo S3R - AI Voice Chat Assistant
 *
 * Hardware: M5Stack Atom Echo S3R (all-in-one device with integrated speaker/mic)
 * Phase 1B+: Deepgram WebSocket STT + OpenAI Streaming Chat
 * Real-time speech-to-text with incremental TTS playback
 *
 * Note: This code also works on AtomS3R + Atomic Echo Base configuration
 */

#include <M5Unified.h>
#include "WhisperAPIClient.h"
#include "DeepgramAPIClient.h"
#include "ChatAPIClient.h"
#include "AquesTalkTTS.h"
#include "AudioRecorder.h"

// Note: Atom Echo S3R uses M5Unified's built-in Speaker/Mic support
// No need for M5EchoBase library

// Configuration - try to include config.h, otherwise use defaults
#if __has_include("config.h")
  #include "config.h"
#endif

// Define defaults if not already defined in config.h
#ifndef WIFI_SSID
  #warning "config.h not found, using defaults. Copy config.h.example to config.h"
  #define WIFI_SSID "your_wifi_ssid"
  #define WIFI_PASSWORD "your_wifi_password"
  #define OPENAI_API_KEY "your_openai_api_key_here"
  #define DEEPGRAM_API_KEY "your_deepgram_api_key_here"
  #define RECORDING_SAMPLE_RATE 16000
  #define MAX_RECORDING_DURATION 10  // Maximum recording duration in seconds (with VAD, may stop earlier)
  #define TTS_SPEED 100
  #define SPEAKER_VOLUME 50
  #define PLAYBACK_RECORDING 0
#endif

// Test mode: allows testing without Whisper API
// - WiFi connection is attempted but failure doesn't stop initialization
// - Whisper API calls return dummy responses
// - All hardware features (LED, button, mic, speaker) work normally
#ifndef TEST_MODE
  #define TEST_MODE 0  // Set to 0 for real Whisper API calls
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

// Replay feature - store last AI response
String lastAIResponse = "";

// Button state management
unsigned long buttonPressStartTime = 0;
unsigned long lastClickTime = 0;
const unsigned long LONG_PRESS_DURATION = 500;  // 500ms to distinguish long press from click
const unsigned long MULTI_CLICK_INTERVAL = 500;  // 500ms for multi-click detection
bool isButtonPressed = false;
int clickCount = 0;  // Track number of clicks

// Volume control
enum VolumeLevel {
  VOLUME_LOW = 0,
  VOLUME_MEDIUM = 1,
  VOLUME_HIGH = 2
};
const int VOLUME_VALUES[] = {30, 50, 80};  // Low, Medium, High
const char* VOLUME_NAMES[] = {"小", "中", "大"};
VolumeLevel currentVolumeLevel = VOLUME_MEDIUM;  // Start with medium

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
void playProcessingBeep();
void changeVolume();

void setup() {
  // M5Stack configuration
  auto cfg = M5.config();

  #ifdef HARDWARE_ATOM_S3R_ECHOBASE
    cfg.external_speaker.atomic_echo = true;  // Echo Baseサポート
  #endif

  M5.begin(cfg);

  // Serial initialization
  Serial.begin(115200);
  delay(100);

  Serial.println("========================================");
  #ifdef HARDWARE_ATOM_S3R_ECHOBASE
    Serial.println("  M5 Atom S3R + Atomic Echo Base");
    Serial.println("  Voice Chat with Conversation History");
  #else
    Serial.println("  M5 Atom Echo S3R Voice Chat");
    Serial.println("  Voice Chat with Conversation History");
  #endif
  Serial.println("  Phase 1B+: Deepgram + GPT-4o-mini");
  Serial.println("========================================");
  Serial.println();

  // Initialize Speaker (M5Unified auto-configures for Atom Echo S3R)
  M5.Speaker.begin();
  M5.Speaker.setVolume(SPEAKER_VOLUME);  // 0-255 (config.h: 0-100 is mapped to 0-255)
  Serial.printf("[INIT] Speaker initialized, volume: %d\n", SPEAKER_VOLUME);

  // Note: Atom Echo S3R has no display, but code is compatible with AtomS3R if display exists
  // Display functions will safely no-op if display is not present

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

  bool wifiConnected = WhisperClient.connectWiFi(WIFI_SSID, WIFI_PASSWORD, 15000);

  if (wifiConnected) {
    Serial.println("[INIT] ✓ WiFi connected");

    // Configure Whisper API client
    WhisperClient.setAPIKey(OPENAI_API_KEY);
    Serial.println("[INIT] ✓ Whisper API client configured");

    // Configure Deepgram API client
    DeepgramClient.setAPIKey(DEEPGRAM_API_KEY);
    Serial.println("[INIT] ✓ Deepgram API client configured");

    // Configure Chat API client
    ChatClient.setAPIKey(OPENAI_API_KEY);
    Serial.println("[INIT] ✓ Chat API client configured");
  } else {
    Serial.println("[INIT] ERROR: WiFi connection failed");

    #if TEST_MODE
      Serial.println("[TEST_MODE] Continuing without WiFi...");
      Serial.println("[TEST_MODE] Hardware features will work, Whisper API calls will use dummy responses");
    #else
      errorMessage = "WiFi接続失敗";
      currentState = STATE_ERROR;
      return;
    #endif
  }

  // Play startup sound and greeting BEFORE initializing recorder
  // (because recorder will disable speaker and enable mic)
  playBeep(880, 250);
  delay(100);
  playBeep(1320, 250);

  // Speak greeting with usage instructions
  TTS.playK("準備完了。ボタンを押したまま話しかけてください", TTS_SPEED);

  // Initialize Audio Recorder with M5Unified
  Serial.println("[INIT] Initializing audio recorder...");
  if (!Recorder.begin(RECORDING_SAMPLE_RATE, MAX_RECORDING_DURATION)) {
    Serial.println("[INIT] ERROR: Audio recorder initialization failed");
    errorMessage = "録音機能初期化失敗";
    currentState = STATE_ERROR;
    return;
  }
  Serial.println("[INIT] ✓ Audio recorder initialized");

  // Enable VAD (Voice Activity Detection)
  Recorder.enableVAD(true);

  // Set VAD parameters based on hardware
  #ifdef HARDWARE_ATOM_S3R_ECHOBASE
    // Atomic Echo Base has different microphone characteristics
    // Lower threshold needed due to different sensitivity
    Recorder.setVADParams(60.0f, 2000);  // RMS threshold: 60, silence duration: 2000ms
    Serial.println("[INIT] ✓ VAD enabled (RMS threshold: 60 for Echo Base, silence: 2000ms)");
  #else
    // Atom Echo S3R (integrated MEMs microphone)
    Recorder.setVADParams(150.0f, 2000);  // RMS threshold: 150, silence duration: 2000ms
    Serial.println("[INIT] ✓ VAD enabled (RMS threshold: 150 for Echo S3R, silence: 2000ms)");
  #endif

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
  // Check for click timeout - execute action when interval expires
  if (clickCount > 0 && millis() - lastClickTime > MULTI_CLICK_INTERVAL) {
    // Timeout reached - execute action based on click count
    Serial.printf("[BUTTON] %d click(s) detected (timeout)\n", clickCount);

    if (clickCount == 1) {
      // Single click - Replay
      Serial.println("[IDLE] Single click - replaying last response");

      // Stop any current playback (allows interrupting speech)
      M5.Speaker.stop();

      if (lastAIResponse.length() > 0) {
        displayMessage("Replaying...");
        setLED(COLOR_SPEAKING);
        playBeep(1320, 150);  // Higher pitch beep for replay

        Serial.printf("[REPLAY] Speaking: %s\n", lastAIResponse.c_str());
        TTS.playK(lastAIResponse.c_str(), TTS_SPEED);

        displayMessage("Ready", "Press Btn");
        setLED(COLOR_IDLE);
      } else {
        Serial.println("[REPLAY] No previous response to replay");
        playBeep(220, 150);  // Error beep
        delay(50);
        playBeep(220, 150);
      }
    } else if (clickCount == 2) {
      // Double-click - Volume change
      Serial.println("[IDLE] Double-click - changing volume");

      displayMessage("Volume");
      setLED(COLOR_SPEAKING);

      changeVolume();

      displayMessage("Ready", "Press Btn");
      setLED(COLOR_IDLE);
    } else if (clickCount >= 3) {
      // Triple-click - Clear conversation history
      Serial.println("[IDLE] Triple-click - clearing conversation history");

      displayMessage("Clearing...");
      setLED(COLOR_PROCESSING);

      // Play confirmation beep pattern
      playBeep(1760, 100);
      delay(50);
      playBeep(1320, 100);
      delay(50);
      playBeep(880, 100);

      ChatClient.clearHistory();
      TTS.playK("会話履歴をクリアしました", TTS_SPEED);

      displayMessage("Ready", "Press Btn");
      setLED(COLOR_IDLE);
    }

    // Reset click counter
    clickCount = 0;
  }

  // Button press detection - start timing
  if (M5.BtnA.wasPressed() && !isButtonPressed) {
    isButtonPressed = true;
    buttonPressStartTime = millis();
    Serial.println("[BUTTON] Button pressed, waiting to detect click/long-press");
  }

  // Button release detection - determine click or long-press
  if (M5.BtnA.wasReleased() && isButtonPressed) {
    unsigned long currentTime = millis();
    unsigned long pressDuration = currentTime - buttonPressStartTime;
    isButtonPressed = false;

    Serial.printf("[BUTTON] Button released after %lu ms\n", pressDuration);

    if (pressDuration < LONG_PRESS_DURATION) {
      // Short press - increment click counter
      unsigned long timeSinceLastClick = currentTime - lastClickTime;

      if (lastClickTime == 0 || timeSinceLastClick < MULTI_CLICK_INTERVAL) {
        // Within multi-click window
        clickCount++;
        lastClickTime = currentTime;
        Serial.printf("[BUTTON] Click registered, count: %d\n", clickCount);
      } else {
        // Timeout expired, start new click sequence
        clickCount = 1;
        lastClickTime = currentTime;
        Serial.println("[BUTTON] New click sequence started");
      }
    }
    // Long press handled below in real-time
  }

  // Long press detection - start recording immediately when threshold reached
  if (isButtonPressed && M5.BtnA.isPressed()) {
    unsigned long pressDuration = millis() - buttonPressStartTime;

    if (pressDuration >= LONG_PRESS_DURATION) {
      // Long press detected - start recording
      Serial.println("[IDLE] Long press detected - starting recording");

      isButtonPressed = false;  // Reset flag
      clickCount = 0;  // Reset click counter

      displayMessage("Recording...");
      setLED(COLOR_RECORDING);
      playBeep(880, 250);

      // Start non-blocking recording with VAD
      if (Recorder.startRecording()) {
        currentState = STATE_RECORDING;
      } else {
        Serial.println("[IDLE] ERROR: Failed to start recording");
        errorMessage = "録音開始失敗";
        currentState = STATE_ERROR;
      }
    }
  }
}

void handleStateRecording() {
  // Non-blocking recording - call record() in loop
  if (Recorder.isRecording()) {
    bool continueRecording = Recorder.record();

    if (!continueRecording) {
      // Recording stopped (by max duration or VAD)
      // Recorder.stopRecording() has already restarted the speaker
      // Restore volume setting to current level
      M5.Speaker.setVolume(VOLUME_VALUES[currentVolumeLevel]);

      playBeep(440, 250);
      delay(50);
      playBeep(440, 250);

      if (Recorder.getSampleCount() > 0) {
        #if PLAYBACK_RECORDING
          // Playback recorded audio for verification (debug mode only)
          Serial.println("[RECORDING] Playing back recorded audio...");
          delay(100);  // Short pause before playback

          // Playback start beep (matches recording start pattern)
          playBeep(880, 250);
          delay(100);

          Recorder.playback();
          delay(100);  // Short pause after playback
        #endif

        currentState = STATE_PROCESSING;
      } else {
        Serial.println("[RECORDING] ERROR: No data recorded");
        errorMessage = "音声データなし";
        currentState = STATE_ERROR;
      }
    }
  } else {
    // Recording already stopped (shouldn't happen)
    currentState = STATE_PROCESSING;
  }
}

void handleStateProcessing() {
  static bool processingStarted = false;
  static unsigned long lastBeepTime = 0;
  static unsigned long whisperStartTime = 0;

  if (!processingStarted) {
    Serial.println("[PROCESSING] Processing audio...");
    displayMessage("Processing...");
    setLED(COLOR_PROCESSING);

    processingStarted = true;
    lastBeepTime = millis();
    whisperStartTime = millis();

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

    // Send to Deepgram WebSocket STT
    String transcribedText = "";
    bool sttSuccess = false;

    #if TEST_MODE
      Serial.println("[TEST_MODE] Using dummy response (Deepgram not called)");
      transcribedText = "テストモードで動作中です。録音機能は正常です";
      sttSuccess = true;
      delay(500); // Simulate network delay
    #else
      Serial.println("[PROCESSING] Connecting to Deepgram WebSocket...");
      playProcessingBeep();

      unsigned long sttStartTime = millis();

      // Connect to Deepgram WebSocket
      if (DeepgramClient.connect()) {
        Serial.println("[PROCESSING] ✓ Deepgram connected");

        // Set up callback BEFORE sending audio (results can arrive during transmission)
        // Note: Deepgram may return multiple final results, so we concatenate them
        DeepgramClient.setCallback([&](const DeepgramResponse& resp) {
          if (resp.success && resp.is_final && resp.transcript.length() > 0) {
            // Concatenate multiple final results (Deepgram sometimes splits long utterances)
            if (transcribedText.length() > 0) {
              transcribedText += resp.transcript;  // Append without space (already in transcript)
            } else {
              transcribedText = resp.transcript;
            }
            sttSuccess = true;
            Serial.printf("[DEEPGRAM] Final result received: %s\n", resp.transcript.c_str());
            Serial.printf("[DEEPGRAM] Accumulated text: %s\n", transcribedText.c_str());
          }
        });

        // Extract PCM data from WAV (skip 44-byte header)
        size_t pcmSize = wavData.size() - 44;
        const int16_t* pcmData = (const int16_t*)(wavData.data() + 44);
        size_t sampleCount = pcmSize / sizeof(int16_t);

        Serial.printf("[PROCESSING] Sending %d samples to Deepgram...\n", sampleCount);

        // Send audio in chunks (8KB at a time)
        const size_t CHUNK_SAMPLES = 4096;  // 8KB chunks
        size_t offset = 0;

        while (offset < sampleCount) {
          size_t chunkSize = min(CHUNK_SAMPLES, sampleCount - offset);
          DeepgramClient.sendAudio(&pcmData[offset], chunkSize);
          offset += chunkSize;

          // Process any incoming messages
          DeepgramClient.loop();
          delay(10);
        }

        // Send close frame to signal end of audio
        DeepgramClient.sendClose();
        Serial.println("[PROCESSING] Audio sent, waiting for final result...");

        // Wait for final result (max 5 seconds)
        unsigned long waitStart = millis();
        while (!sttSuccess && millis() - waitStart < 5000) {
          DeepgramClient.loop();
          delay(10);
        }

        DeepgramClient.disconnect();

        unsigned long sttDuration = millis() - sttStartTime;
        Serial.printf("[PROCESSING] Deepgram STT took %lu ms\n", sttDuration);
      } else {
        Serial.println("[PROCESSING] ✗ Failed to connect to Deepgram");
      }
    #endif

    // Handle response
    if (sttSuccess && transcribedText.length() > 0) {
      Serial.println("[PROCESSING] ✓ Transcription successful");
      Serial.printf("[PROCESSING] Transcribed text: %s\n", transcribedText.c_str());

      // Get AI response using GPT-4o-mini STREAMING
      Serial.println("[PROCESSING] Generating AI response (streaming)...");
      displayMessage("Speaking...");
      setLED(COLOR_SPEAKING);

      // Accumulator for sentence detection
      String sentenceBuffer = "";
      bool firstSentence = true;
      unsigned long speakingStartTime = 0;

      // Stream callback: accumulate text and speak complete sentences
      auto onChunk = [&](const String& chunk) -> bool {
        sentenceBuffer += chunk;

        // Check for sentence-ending punctuation
        bool hasSentenceEnd = false;
        if (sentenceBuffer.endsWith("。") ||
            sentenceBuffer.endsWith("！") ||
            sentenceBuffer.endsWith("？") ||
            sentenceBuffer.endsWith(".\n") ||
            sentenceBuffer.endsWith("!\n") ||
            sentenceBuffer.endsWith("?\n")) {
          hasSentenceEnd = true;
        }

        // Speak when we have a complete sentence
        if (hasSentenceEnd && sentenceBuffer.length() > 0) {
          // Record time to first speech
          if (firstSentence) {
            speakingStartTime = millis();
            unsigned long timeToFirstSpeech = speakingStartTime - whisperStartTime;
            Serial.printf("[PROCESSING] ✓ Time to first speech: %lu ms\n", timeToFirstSpeech);
            firstSentence = false;
          }

          Serial.printf("[STREAMING TTS] Speaking: %s\n", sentenceBuffer.c_str());
          TTS.playK(sentenceBuffer.c_str(), TTS_SPEED);
          sentenceBuffer = "";  // Clear buffer after speaking
        }

        return true;  // Continue streaming
      };

      ChatResponse chatResponse = ChatClient.chatStreaming(transcribedText, onChunk);

      // Speak any remaining text
      if (sentenceBuffer.length() > 0) {
        Serial.printf("[STREAMING TTS] Speaking remaining: %s\n", sentenceBuffer.c_str());
        TTS.playK(sentenceBuffer.c_str(), TTS_SPEED);
      }

      if (chatResponse.success && chatResponse.message.length() > 0) {
        Serial.println("[PROCESSING] ✓ AI streaming response completed");
        Serial.printf("[PROCESSING] Full AI response: %s\n", chatResponse.message.c_str());

        // Save response for replay feature
        lastAIResponse = chatResponse.message;
        Serial.println("[REPLAY] Last AI response saved for replay");

        // Return to idle
        displayMessage("Ready", "Press Btn");
        setLED(COLOR_IDLE);
        processingStarted = false;
        currentState = STATE_IDLE;
      } else {
        Serial.println("[PROCESSING] ✗ AI streaming response failed");
        Serial.printf("[PROCESSING] Error: %s\n", chatResponse.error.c_str());

        errorMessage = "AI応答失敗";
        if (chatResponse.error.length() > 0) {
          errorMessage = chatResponse.error;
        }

        processingStarted = false;
        currentState = STATE_ERROR;
      }

    } else {
      Serial.println("[PROCESSING] ✗ Transcription failed");
      String deepgramError = DeepgramClient.getLastError();
      if (deepgramError.length() > 0) {
        Serial.printf("[PROCESSING] Error: %s\n", deepgramError.c_str());
      }

      errorMessage = "音声認識失敗";
      if (deepgramError.length() > 0) {
        errorMessage = deepgramError;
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
    playBeep(220, 250);
    delay(100);
    playBeep(220, 250);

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
    if (!WhisperClient.isWiFiConnected()) {
      Serial.println("[ERROR] WiFi disconnected, reconnecting...");
      displayMessage("WiFi", "Reconnecting...");

      if (!WhisperClient.connectWiFi(WIFI_SSID, WIFI_PASSWORD, 15000)) {
        errorMessage = "WiFi再接続失敗";
        return;
      }

      // Reconfigure API keys after WiFi reconnection
      WhisperClient.setAPIKey(OPENAI_API_KEY);
      ChatClient.setAPIKey(OPENAI_API_KEY);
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
  Serial.printf("[BEEP] Generating %d Hz tone for %d ms\n", freq, duration);

  // Use M5.Speaker.tone() for simple beeps - much simpler than raw audio generation
  M5.Speaker.tone(freq, duration, 0);

  // Wait for playback to complete
  delay(duration + 50);

  Serial.println("[BEEP] Done");
}

void playProcessingBeep() {
  // Distinctive processing beep: rising two-tone pattern
  playBeep(988, 150);   // B5
  delay(50);
  playBeep(1175, 150);  // D6
}

void changeVolume() {
  // Stop any current playback (interrupts previous volume announcement)
  M5.Speaker.stop();

  // Cycle through volume levels: Medium -> High -> Low -> Medium
  currentVolumeLevel = (VolumeLevel)((currentVolumeLevel + 1) % 3);

  int newVolume = VOLUME_VALUES[currentVolumeLevel];
  M5.Speaker.setVolume(newVolume);

  Serial.printf("[VOLUME] Changed to %s (%d)\n", VOLUME_NAMES[currentVolumeLevel], newVolume);

  // Play confirmation beep at new volume
  playBeep(1760, 100);
  delay(50);
  playBeep(1760, 100);
  delay(50);
  playBeep(1760, 100);

  // Speak volume level
  String volumeMessage = String("音量") + VOLUME_NAMES[currentVolumeLevel];
  TTS.playK(volumeMessage.c_str(), TTS_SPEED);
}
