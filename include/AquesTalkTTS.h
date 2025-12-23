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

// Forward declaration
class M5EchoBase;

// AquesTalk-ESP32 C API declarations
extern "C" {
  // Speech synthesis engine (AquesTalk pico)
  uint8_t CAqTkPicoF_Init(uint32_t *buf, uint16_t lenFrame, const char *key);
  uint8_t CAqTkPicoF_SetKoe(const uint8_t *koe, uint16_t speed, uint16_t lenPause);
  uint8_t CAqTkPicoF_SyntheFrame(short *wav, uint16_t *pLen);

  // Language processing (AqKanji2Roman-M)
  int CAqK2R_Create(uint8_t *workbuf, int sizeWorkBuf);
  void CAqK2R_Release();
  int CAqK2R_Convert(const char *kanji_utf8, char *roman, int nBufRoman);
}

class AquesTalkTTS {
public:
  AquesTalkTTS();
  ~AquesTalkTTS();

  // Initialize TTS engine with Kanji support and M5EchoBase instance
  // echobase: Pointer to M5EchoBase instance for audio output
  // Returns: 0 on success, error code otherwise
  int createK(M5EchoBase* echobase);

  // Synthesize and play text (supports Kanji, Hiragana, Katakana, and Roman phonetic)
  // text: UTF-8 text (e.g., "こんにちは" or "ko'nnichiwa")
  // speed: Speaking speed (50-300, default: 100)
  // Returns: 0 on success, error code otherwise
  int playK(const char* text, int speed = 100);

  // Synthesize and play text with sentence splitting for long responses
  // Splits text by 。！？ and plays each sentence separately
  // text: UTF-8 text with multiple sentences
  // speed: Speaking speed (50-300, default: 100)
  // Returns: 0 on success, error code otherwise
  int playKWithSplit(const char* text, int speed = 100);

  // Release TTS engine
  void releaseK();

  // Check if initialized
  bool isInitialized() const { return initialized; }

private:
  M5EchoBase* echoBase;
  bool initialized;
  bool kanjiInitialized;

  static const int TTS_WORK_BUFFER_SIZE = 100;    // TTS work buffer size (in 4-byte units)
  static const int FRAME_LENGTH = 160;            // Samples per frame (160 = 20ms at 8kHz)
  static const int K2R_WORK_BUFFER_SIZE = 20 * 1024;  // Kanji2Roman work buffer (20KB)

  uint32_t* ttsWorkBuffer;  // Work buffer for TTS engine
  uint8_t* k2rWorkBuffer;   // Work buffer for Kanji2Roman engine
};

// Global TTS instance
extern AquesTalkTTS TTS;

#endif // AQUESTALK_TTS_H
