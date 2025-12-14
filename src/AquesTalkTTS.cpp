/*
 * AquesTalkTTS.cpp
 *
 * Implementation of AquesTalk-ESP32 wrapper class
 */

#include "AquesTalkTTS.h"

// Global TTS instance
AquesTalkTTS TTS;

AquesTalkTTS::AquesTalkTTS() : initialized(false), ttsWorkBuffer(nullptr) {
}

AquesTalkTTS::~AquesTalkTTS() {
  if (ttsWorkBuffer) {
    free(ttsWorkBuffer);
  }
}

int AquesTalkTTS::createK() {
  if (initialized) {
    Serial.println("[TTS] Already initialized");
    return 0;
  }

  // Allocate work buffer for TTS engine
  ttsWorkBuffer = (uint32_t*)malloc(TTS_WORK_BUFFER_SIZE * sizeof(uint32_t));
  if (!ttsWorkBuffer) {
    Serial.println("[TTS ERROR] Failed to allocate TTS work buffer");
    return -1;
  }

  // Initialize TTS engine
  // Pass nullptr for license key (evaluation mode)
  uint8_t ret = CAqTkPicoF_Init(ttsWorkBuffer, FRAME_LENGTH, nullptr);
  if (ret != 0) {
    Serial.printf("[TTS ERROR] CAqTkPicoF_Init() failed: %d\n", ret);
    free(ttsWorkBuffer);
    ttsWorkBuffer = nullptr;
    return ret;
  }

  initialized = true;
  Serial.println("[TTS] Initialized successfully (Roman-only mode)");
  return 0;
}

int AquesTalkTTS::playK(const char* text, int speed) {
  if (!initialized) {
    Serial.println("[TTS ERROR] Not initialized");
    return -1;
  }

  if (!text) {
    Serial.println("[TTS ERROR] Text is null");
    return -1;
  }

  // For Day 1 test: Use roman phonetic symbols directly
  // Example: "konnichiwa" or "ko'nnichiwa"
  Serial.printf("[TTS] Input text (roman phonetic): %s\n", text);

  // Set roman text to TTS engine
  uint8_t setResult = CAqTkPicoF_SetKoe((const uint8_t*)text, speed, 0xffff);
  if (setResult != 0) {
    Serial.printf("[TTS ERROR] CAqTkPicoF_SetKoe() failed: %d\n", setResult);
    return setResult;
  }

  // Allocate buffer for all audio data (max 5 seconds at 8kHz)
  const int maxSamples = 8000 * 5;
  int16_t* audioBuffer = (int16_t*)malloc(maxSamples * sizeof(int16_t));
  if (!audioBuffer) {
    Serial.println("[TTS ERROR] Failed to allocate audio buffer");
    return -1;
  }

  int totalSamples = 0;
  short frameBuffer[FRAME_LENGTH];

  // Synthesize all frames
  Serial.println("[TTS] Synthesizing frames...");
  while (true) {
    uint16_t frameLen = 0;
    uint8_t synthResult = CAqTkPicoF_SyntheFrame(frameBuffer, &frameLen);

    if (synthResult == 1) {
      // EOD (End of Data)
      Serial.printf("[TTS] Synthesis complete: %d samples (%d ms)\n",
                    totalSamples, totalSamples * 1000 / 8000);
      break;
    } else if (synthResult != 0) {
      Serial.printf("[TTS ERROR] CAqTkPicoF_SyntheFrame() failed: %d\n", synthResult);
      free(audioBuffer);
      return synthResult;
    }

    // Copy frame to audio buffer
    if (frameLen > 0 && totalSamples + frameLen <= maxSamples) {
      memcpy(&audioBuffer[totalSamples], frameBuffer, frameLen * sizeof(int16_t));
      totalSamples += frameLen;
    }
  }

  if (totalSamples == 0) {
    Serial.println("[TTS ERROR] No audio data synthesized");
    free(audioBuffer);
    return -1;
  }

  // Play all audio at once
  Serial.println("[TTS] Playing audio...");
  M5.Speaker.playRaw(
    audioBuffer,
    totalSamples,
    8000,   // 8kHz sample rate
    false,  // Mono
    1,      // No repeat
    0       // Channel 0
  );

  // Wait for playback to complete
  while (M5.Speaker.isPlaying()) {
    delay(10);
  }

  free(audioBuffer);
  Serial.println("[TTS] Playback complete");
  return 0;
}
