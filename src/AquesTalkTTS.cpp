/*
 * AquesTalkTTS.cpp
 *
 * Implementation of AquesTalk-ESP32 wrapper class
 */

#include "AquesTalkTTS.h"

// Global TTS instance
AquesTalkTTS TTS;

AquesTalkTTS::AquesTalkTTS() : initialized(false), workBuffer(nullptr) {
}

AquesTalkTTS::~AquesTalkTTS() {
  if (initialized) {
    CAqTkPicoF_End();
  }
  if (workBuffer) {
    free(workBuffer);
  }
}

int AquesTalkTTS::createK() {
  if (initialized) {
    Serial.println("[TTS] Already initialized");
    return 0;
  }

  // Allocate work buffer
  workBuffer = (uint8_t*)malloc(WORK_BUFFER_SIZE);
  if (!workBuffer) {
    Serial.println("[TTS ERROR] Failed to allocate work buffer");
    return -1;
  }

  // Initialize AquesTalk with embedded Kanji dictionary
  // Pass nullptr for license key (evaluation mode)
  int iret = CAqTkPicoF_Init(workBuffer, WORK_BUFFER_SIZE, nullptr);

  if (iret != 0) {
    Serial.printf("[TTS ERROR] CAqTkPicoF_Init() failed: %d\n", iret);
    free(workBuffer);
    workBuffer = nullptr;
    return iret;
  }

  initialized = true;
  Serial.println("[TTS] Initialized successfully");
  return 0;
}

uint8_t* AquesTalkTTS::synthesize(const char* text, int speed, int* size) {
  if (!initialized) {
    Serial.println("[TTS ERROR] Not initialized");
    return nullptr;
  }

  if (!text || !size) {
    Serial.println("[TTS ERROR] Invalid parameters");
    return nullptr;
  }

  // Synthesize text to WAV data
  uint8_t* wav = CAqTkPicoF_SyntheDa(text, speed, size);

  if (!wav || *size <= 0) {
    Serial.println("[TTS ERROR] Synthesis failed");
    return nullptr;
  }

  Serial.printf("[TTS] Synthesized %d bytes\n", *size);
  return wav;
}

void AquesTalkTTS::freeWave(uint8_t* wav) {
  if (wav) {
    CAqTkPicoF_FreeWave(wav);
  }
}

int AquesTalkTTS::playWav(uint8_t* wav, int size) {
  if (!wav || size <= 44) {
    Serial.println("[TTS ERROR] Invalid WAV data");
    return -1;
  }

  // Skip WAV header (44 bytes)
  uint8_t* pcm = wav + 44;
  int pcm_size = size - 44;

  // Play PCM data
  // Format: 16-bit mono, 8000Hz (AquesTalk default)
  M5.Speaker.playRaw(
    (const int16_t*)pcm,  // PCM data
    pcm_size / 2,         // Sample count (bytes to samples)
    8000,                 // Sample rate
    false,                // Stereo (false = mono)
    1,                    // Repeat count
    0                     // Channel
  );

  // Wait for playback to complete
  while (M5.Speaker.isPlaying()) {
    delay(1);
  }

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

  // Synthesize
  int size = 0;
  uint8_t* wav = synthesize(text, speed, &size);

  if (!wav) {
    return -1;
  }

  // Play
  int result = playWav(wav, size);

  // Free WAV data
  freeWave(wav);

  return result;
}
