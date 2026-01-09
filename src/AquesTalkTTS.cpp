/*
 * AquesTalkTTS.cpp
 *
 * Implementation of AquesTalk-ESP32 wrapper class with Kanji support
 */

#include "AquesTalkTTS.h"
#include <M5Unified.h>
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
  : initialized(false)
  , kanjiInitialized(false)
  , ttsWorkBuffer(nullptr)
  , k2rWorkBuffer(nullptr) {
}

AquesTalkTTS::~AquesTalkTTS() {
  releaseK();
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
  Serial.printf("[TTS] Text length: %d characters\n", strlen(text));

  // Allocate larger buffer for roman conversion (Japanese text expands significantly)
  char romanBuffer[2048];
  const char* koeText = text;

  // Try Kanji conversion if available
  if (kanjiInitialized) {
    int convRet = CAqK2R_Convert(text, romanBuffer, sizeof(romanBuffer));
    if (convRet == 0) {
      koeText = romanBuffer;
      Serial.printf("[TTS] Converted to roman: %s\n", romanBuffer);
      Serial.printf("[TTS] Roman length: %d characters\n", strlen(romanBuffer));
    } else {
      Serial.printf("[TTS ERROR] Kanji conversion failed: %d\n", convRet);

      // Speak error message instead of trying to process unconverted text
      const char* errorMsg = "te'kisuto/no henka'n/ni shippa'i/shimasHita";
      Serial.println("[TTS] Speaking error message: テキストの変換に失敗しました");

      uint8_t setResult = CAqTkPicoF_SetKoe((const uint8_t*)errorMsg, speed, 0xffff);
      if (setResult == 0) {
        // Generate and play error message
        int16_t* errorAudioBuffer = (int16_t*)ps_malloc(8000 * 5 * sizeof(int16_t));
        if (errorAudioBuffer) {
          int totalSamples = 0;
          short frameBuffer[FRAME_LENGTH];

          while (true) {
            uint16_t frameLen = 0;
            uint8_t synthResult = CAqTkPicoF_SyntheFrame(frameBuffer, &frameLen);
            if (synthResult == 1) break;
            if (synthResult != 0) {
              free(errorAudioBuffer);
              return synthResult;
            }
            if (frameLen > 0 && totalSamples + frameLen <= 8000 * 5) {
              memcpy(&errorAudioBuffer[totalSamples], frameBuffer, frameLen * sizeof(int16_t));
              totalSamples += frameLen;
            }
          }

          // Play error message
          if (totalSamples > 0) {
            size_t audioSize = totalSamples * 2 * 4;
            uint8_t* audioData = (uint8_t*)ps_malloc(audioSize);
            if (audioData) {
              size_t outIdx = 0;
              for (int i = 0; i < totalSamples; i++) {
                int16_t sample = errorAudioBuffer[i];
                uint8_t low = sample & 0xFF;
                uint8_t high = (sample >> 8) & 0xFF;
                audioData[outIdx++] = low;
                audioData[outIdx++] = high;
                audioData[outIdx++] = low;
                audioData[outIdx++] = high;
                audioData[outIdx++] = low;
                audioData[outIdx++] = high;
                audioData[outIdx++] = low;
                audioData[outIdx++] = high;
              }
              // Play error beep with M5Unified API
              M5.Speaker.playRaw((const int16_t*)audioData,
                                 audioSize / sizeof(int16_t),
                                 16000,  // 16kHz
                                 true,   // stereo
                                 1,      // repeat once
                                 0);     // channel 0
              delay(100);
              free(audioData);
            }
          }
          free(errorAudioBuffer);
        }
      }

      return convRet;  // Return error code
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

  // Allocate buffer for all audio data (max 25 seconds at 8kHz)
  // Use PSRAM for large buffers to avoid SRAM exhaustion
  // 25 seconds should cover most GPT-4o-mini responses
  const int maxSamples = 8000 * 25;
  int16_t* audioBuffer = (int16_t*)ps_malloc(maxSamples * sizeof(int16_t));
  if (!audioBuffer) {
    Serial.println("[TTS ERROR] Failed to allocate audio buffer in PSRAM");
    return -1;
  }

  int totalSamples = 0;
  short frameBuffer[FRAME_LENGTH];

  // Synthesize all frames
  Serial.println("[TTS] Synthesizing frames...");
  bool bufferFull = false;
  while (true) {
    uint16_t frameLen = 0;
    uint8_t synthResult = CAqTkPicoF_SyntheFrame(frameBuffer, &frameLen);

    if (synthResult == 1) {
      // EOD (End of Data)
      Serial.printf("[TTS] Synthesis complete: %d samples (%.1f sec)\n",
                    totalSamples, (float)totalSamples / 8000);
      if (bufferFull) {
        Serial.println("[TTS WARNING] Response truncated - exceeded buffer capacity");
        Serial.println("[TTS WARNING] Consider using shorter system prompt or sentence splitting");
      }
      break;
    } else if (synthResult != 0) {
      Serial.printf("[TTS ERROR] CAqTkPicoF_SyntheFrame() failed: %d\n", synthResult);
      free(audioBuffer);
      return synthResult;
    }

    // Copy frame to audio buffer
    if (frameLen > 0) {
      if (totalSamples + frameLen <= maxSamples) {
        memcpy(&audioBuffer[totalSamples], frameBuffer, frameLen * sizeof(int16_t));
        totalSamples += frameLen;
      } else {
        // Buffer full - mark for warning but continue processing to reach EOD
        if (!bufferFull) {
          Serial.printf("[TTS WARNING] Buffer capacity reached at %d samples (%.1f sec)\n",
                        totalSamples, (float)totalSamples / 8000);
          bufferFull = true;
        }
      }
    }
  }

  if (totalSamples == 0) {
    Serial.println("[TTS ERROR] No audio data synthesized");
    free(audioBuffer);
    return -1;
  }

  // Play audio using M5EchoBase
  Serial.println("[TTS] Playing audio...");

  // Audio will be played using M5Unified Speaker API

  // Upsample 8kHz mono to 16kHz stereo
  // AquesTalk outputs 8kHz, M5EchoBase configured for 16kHz stereo
  size_t upsampledSamples = totalSamples * 2;  // 2x upsampling
  size_t audioSize = upsampledSamples * 4;  // 2 bytes per sample * 2 channels (stereo)
  uint8_t* audioData = (uint8_t*)ps_malloc(audioSize);
  if (audioData == nullptr) {
    Serial.println("[TTS ERROR] Failed to allocate audio data buffer in PSRAM");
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

  // Play audio with M5Unified API
  Serial.println("[TTS] Playing audio with M5.Speaker.playRaw()...");
  M5.Speaker.playRaw((const int16_t*)audioData,
                     audioSize / sizeof(int16_t),  // Convert bytes to sample count
                     16000,  // 16kHz sample rate
                     true,   // stereo
                     1,      // repeat once
                     0);     // channel 0

  // Wait for playback to complete (estimate: samples / sample_rate)
  int durationMs = (upsampledSamples * 1000) / 16000;
  delay(durationMs + 100);

  free(audioData);
  free(audioBuffer);
  Serial.println("[TTS] Playback complete");
  return 0;
}

int AquesTalkTTS::playKWithSplit(const char* text, int speed) {
  if (!initialized) {
    Serial.println("[TTS ERROR] Not initialized");
    return -1;
  }

  if (!text) {
    Serial.println("[TTS ERROR] Text is null");
    return -1;
  }

  Serial.printf("[TTS] playKWithSplit: %s\n", text);
  Serial.println("[TTS] Splitting text by sentences...");

  // Split text by Japanese sentence delimiters: 。！？
  String fullText = String(text);
  int lastResult = 0;
  int sentenceCount = 0;
  size_t pos = 0;

  while (pos < fullText.length()) {
    // Find next sentence delimiter
    size_t nextDelim = fullText.length();
    for (size_t i = pos; i < fullText.length(); ) {
      // Check for UTF-8 multi-byte characters (Japanese delimiters)
      uint8_t c = fullText[i];
      if ((c & 0x80) == 0) {
        // ASCII character
        i++;
      } else if ((c & 0xE0) == 0xC0) {
        // 2-byte character
        i += 2;
      } else if ((c & 0xF0) == 0xE0) {
        // 3-byte character (most Japanese characters)
        // Check if this is a delimiter: 。(E38082), ！(EFBC81), ？(EFBC9F)
        if (i + 2 < fullText.length()) {
          if ((fullText[i] == 0xE3 && fullText[i+1] == 0x80 && fullText[i+2] == 0x82) ||  // 。
              (fullText[i] == 0xEF && fullText[i+1] == 0xBC && fullText[i+2] == 0x81) ||  // ！
              (fullText[i] == 0xEF && fullText[i+1] == 0xBC && fullText[i+2] == 0x9F)) {  // ？
            nextDelim = i + 3;  // Include the delimiter
            break;
          }
        }
        i += 3;
      } else if ((c & 0xF8) == 0xF0) {
        // 4-byte character
        i += 4;
      } else {
        i++;
      }
    }

    // Extract sentence
    String sentence = fullText.substring(pos, nextDelim);
    sentence.trim();

    if (sentence.length() > 0) {
      sentenceCount++;
      Serial.printf("[TTS] Sentence %d: %s\n", sentenceCount, sentence.c_str());

      // Play this sentence
      int result = playK(sentence.c_str(), speed);
      if (result != 0) {
        Serial.printf("[TTS ERROR] Failed to play sentence %d: %d\n", sentenceCount, result);
        lastResult = result;
        // Continue to next sentence even if one fails
      }

      // Small pause between sentences
      if (nextDelim < fullText.length()) {
        delay(300);  // 300ms pause between sentences
      }
    }

    pos = nextDelim;
  }

  Serial.printf("[TTS] playKWithSplit complete: %d sentences played\n", sentenceCount);
  return lastResult;
}
