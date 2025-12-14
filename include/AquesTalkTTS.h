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
  int CAqTkPicoF_Init(void* workbuf, int len_workbuf, const char* licencekey);
  void CAqTkPicoF_End(void);
  uint8_t* CAqTkPicoF_SyntheDa(const char* text, int speed, int* size);
  void CAqTkPicoF_FreeWave(uint8_t* wav);
}

class AquesTalkTTS {
public:
  AquesTalkTTS();
  ~AquesTalkTTS();

  // Initialize with Kanji support (embedded dictionary)
  // Returns: 0 on success, error code otherwise
  int createK();

  // Synthesize and play Japanese text with Kanji support
  // text: Japanese text (UTF-8)
  // speed: Speaking speed (50-300, default: 100)
  // Returns: 0 on success, error code otherwise
  int playK(const char* text, int speed = 100);

  // Synthesize text to WAV data (without playing)
  // text: Japanese text (UTF-8)
  // speed: Speaking speed (50-300, default: 100)
  // size: Output parameter for WAV data size
  // Returns: Pointer to WAV data (must be freed with freeWave)
  uint8_t* synthesize(const char* text, int speed, int* size);

  // Free WAV data allocated by synthesize()
  void freeWave(uint8_t* wav);

  // Play pre-synthesized WAV data
  // wav: WAV data pointer
  // size: WAV data size
  // Returns: 0 on success, -1 on error
  int playWav(uint8_t* wav, int size);

  // Check if initialized
  bool isInitialized() const { return initialized; }

private:
  bool initialized;
  static const int WORK_BUFFER_SIZE = 20000;  // AquesTalk work buffer size
  uint8_t* workBuffer;
};

// Global TTS instance
extern AquesTalkTTS TTS;

#endif // AQUESTALK_TTS_H
