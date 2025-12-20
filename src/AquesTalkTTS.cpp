/*
 * AquesTalkTTS.cpp
 *
 * Implementation of AquesTalk-ESP32 wrapper class with Kanji support
 */

#include "AquesTalkTTS.h"
#include <M5EchoBase.h>
#include <string.h>  // for memcpy

// Include dictionary data
#include "../lib/aquestalk-esp32_s/src/aqdic_m_l.h"

// Dictionary access functions for AqKanji2Roman
// These must be C linkage for the AquesTalk library to find them
// Note: Memory-mapped access to embedded dictionary data
extern "C" size_t aqdic_open() {
  Serial.println("[DICT] aqdic_open() called");
  Serial.printf("[DICT] Dictionary address: 0x%08x, size: %d bytes\n",
                (size_t)aqdic_m_bin, sizeof(aqdic_m_bin));
  // Return the dictionary base address (4-byte aligned)
  return (size_t)aqdic_m_bin;
}

extern "C" void aqdic_close() {
  Serial.println("[DICT] aqdic_close() called");
  // Nothing to do (dictionary is in ROM)
}

extern "C" size_t aqdic_read(size_t pos, size_t size, void *buf) {
  // pos: memory address (not offset!)
  // size: bytes to read
  // buf: destination buffer
  memcpy(buf, (const void *)pos, size);
  return size;
}

// Global TTS instance
AquesTalkTTS TTS;

AquesTalkTTS::AquesTalkTTS()
  : echoBase(nullptr)
  , initialized(false)
  , kanjiInitialized(false)
  , ttsWorkBuffer(nullptr)
  , k2rWorkBuffer(nullptr) {
}

AquesTalkTTS::~AquesTalkTTS() {
  releaseK();
}

int AquesTalkTTS::createK(M5EchoBase* echobase) {
  if (initialized) {
    Serial.println("[TTS] Already initialized");
    return 0;
  }

  if (echobase == nullptr) {
    Serial.println("[TTS ERROR] M5EchoBase instance is null");
    return -1;
  }

  this->echoBase = echobase;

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
  Serial.println("[TTS] TTS engine initialized");

  // Allocate work buffer for Kanji2Roman engine
  k2rWorkBuffer = (uint8_t*)malloc(K2R_WORK_BUFFER_SIZE);
  if (!k2rWorkBuffer) {
    Serial.println("[TTS WARNING] Failed to allocate K2R work buffer - Kanji support disabled");
    Serial.println("[TTS] Initialized in Roman-only mode");
    return 0;  // Continue without Kanji support
  }

  // Initialize Kanji2Roman engine
  int k2rRet = CAqK2R_Create(k2rWorkBuffer, K2R_WORK_BUFFER_SIZE);
  if (k2rRet != 0) {
    Serial.printf("[TTS WARNING] CAqK2R_Create() failed: %d - Kanji support disabled\n", k2rRet);
    free(k2rWorkBuffer);
    k2rWorkBuffer = nullptr;
    Serial.println("[TTS] Initialized in Roman-only mode");
    return 0;  // Continue without Kanji support
  }

  kanjiInitialized = true;
  Serial.println("[TTS] Kanji2Roman engine initialized");
  Serial.println("[TTS] Initialized with full Kanji support");

  return 0;
}

void AquesTalkTTS::releaseK() {
  if (kanjiInitialized) {
    CAqK2R_Release();
    kanjiInitialized = false;
  }

  if (k2rWorkBuffer) {
    free(k2rWorkBuffer);
    k2rWorkBuffer = nullptr;
  }

  if (ttsWorkBuffer) {
    free(ttsWorkBuffer);
    ttsWorkBuffer = nullptr;
  }

  initialized = false;
  Serial.println("[TTS] Released");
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

  Serial.printf("[TTS] Input text: %s\n", text);

  char romanBuffer[512];
  const char* koeText = text;

  // Try Kanji conversion if available
  if (kanjiInitialized) {
    int convRet = CAqK2R_Convert(text, romanBuffer, sizeof(romanBuffer));
    if (convRet == 0) {
      koeText = romanBuffer;
      Serial.printf("[TTS] Converted to roman: %s\n", romanBuffer);
    } else {
      Serial.printf("[TTS WARNING] Kanji conversion failed: %d - using input as-is\n", convRet);
      // Fall back to using input text directly (might be roman phonetic already)
    }
  } else {
    Serial.println("[TTS] Using input as roman phonetic (Kanji support not available)");
  }

  // Set text to TTS engine
  uint8_t setResult = CAqTkPicoF_SetKoe((const uint8_t*)koeText, speed, 0xffff);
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

  // Play audio using M5EchoBase
  Serial.println("[TTS] Playing audio...");

  if (echoBase == nullptr) {
    Serial.println("[TTS ERROR] M5EchoBase instance is null");
    free(audioBuffer);
    return -1;
  }

  // Upsample 8kHz mono to 16kHz stereo
  // AquesTalk outputs 8kHz, M5EchoBase configured for 16kHz stereo
  size_t upsampledSamples = totalSamples * 2;  // 2x upsampling
  size_t audioSize = upsampledSamples * 4;  // 2 bytes per sample * 2 channels (stereo)
  uint8_t* audioData = (uint8_t*)malloc(audioSize);
  if (audioData == nullptr) {
    Serial.println("[TTS ERROR] Failed to allocate audio data buffer");
    free(audioBuffer);
    return -1;
  }

  Serial.printf("[TTS] Upsampling 8kHz->16kHz and converting to stereo: %d -> %d samples, %d bytes\n",
                totalSamples, upsampledSamples, audioSize);

  // Upsample and convert to stereo
  // Each input sample is written twice (upsampling) with L/R duplication (stereo)
  size_t outIdx = 0;
  for (size_t i = 0; i < totalSamples; i++) {
    int16_t sample = audioBuffer[i];
    uint8_t low = sample & 0xFF;
    uint8_t high = (sample >> 8) & 0xFF;

    // First stereo frame (L, R)
    audioData[outIdx++] = low;   // L low
    audioData[outIdx++] = high;  // L high
    audioData[outIdx++] = low;   // R low
    audioData[outIdx++] = high;  // R high

    // Second stereo frame (same sample, for upsampling)
    audioData[outIdx++] = low;   // L low
    audioData[outIdx++] = high;  // L high
    audioData[outIdx++] = low;   // R low
    audioData[outIdx++] = high;  // R high
  }

  // Switch to speaker mode and play audio
  echoBase->setMute(false);
  delay(10);  // Wait for mode switch
  echoBase->play(audioData, audioSize);
  delay(100);  // Wait for playback to stabilize

  free(audioData);
  free(audioBuffer);
  Serial.println("[TTS] Playback complete");
  return 0;
}
