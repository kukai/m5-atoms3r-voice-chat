/*
 * AquesTalkTTS.h
 *
 * Wrapper class for AquesTalk-ESP32 TTS library
 * Simplifies text-to-speech functionality for M5Stack devices
 *
 * Required: AquesTalk-ESP32 library (commercial, evaluation version available)
 * Download from: https://www.a-quest.com/products/aquestalk_esp32.html
 */

#ifndef AQUESTALK_TTS_H
#define AQUESTALK_TTS_H

#include <Arduino.h>
#include <M5Unified.h>

// AquesTalk-ESP32 C API declarations
extern "C" {
  uint8_t CAqTkPicoF_Init(uint32_t *buf, uint16_t lenFrame, const char *key);
  uint8_t CAqTkPicoF_SetKoe(const uint8_t *koe, uint16_t speed, uint16_t lenPause);
  uint8_t CAqTkPicoF_SyntheFrame(short *wav, uint16_t *pLen);
}

class AquesTalkTTS {
public:
  AquesTalkTTS();
  ~AquesTalkTTS();

  // Initialize TTS engine (Roman phonetic mode only for Day 1 test)
  // Returns: 0 on success, error code otherwise
  int createK();

  // Synthesize and play roman phonetic text
  // text: Roman phonetic symbols (e.g., "ko'nnichiwa")
  // speed: Speaking speed (50-300, default: 100)
  // Returns: 0 on success, error code otherwise
  int playK(const char* text, int speed = 100);


  // Check if initialized
  bool isInitialized() const { return initialized; }

private:
  bool initialized;
  static const int TTS_WORK_BUFFER_SIZE = 100;    // TTS work buffer size (in 4-byte units)
  static const int FRAME_LENGTH = 160;            // Samples per frame (160 = 20ms at 8kHz)

  uint32_t* ttsWorkBuffer;  // Work buffer for TTS engine
};

// Global TTS instance
extern AquesTalkTTS TTS;

#endif // AQUESTALK_TTS_H
