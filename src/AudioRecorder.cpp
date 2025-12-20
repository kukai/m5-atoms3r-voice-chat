/*
 * AudioRecorder.cpp
 *
 * Implementation of audio recording wrapper using M5EchoBase for M5Stack ATOMIC Echo Base
 */

#include "AudioRecorder.h"
#include <M5EchoBase.h>

// Global AudioRecorder instance
AudioRecorder Recorder;

AudioRecorder::AudioRecorder()
  : echoBase(nullptr)
  , initialized(false)
  , recording(false)
  , sampleRate(16000)
  , maxDurationMs(5000)
  , maxSamples(0)
  , recordingStartTime(0) {
}

AudioRecorder::~AudioRecorder() {
  if (recording) {
    stopRecording();
  }
}

size_t AudioRecorder::calculateMaxSamples(uint32_t sampleRate, uint8_t durationSec) {
  return (size_t)sampleRate * durationSec;
}

bool AudioRecorder::begin(M5EchoBase* echobase, uint32_t sampleRate, uint8_t maxDurationSec) {
  if (initialized) {
    Serial.println("[RECORDER] Already initialized");
    return true;
  }

  if (echobase == nullptr) {
    Serial.println("[RECORDER] ERROR: M5EchoBase instance is null");
    return false;
  }

  this->echoBase = echobase;
  this->sampleRate = sampleRate;
  this->maxDurationMs = maxDurationSec * 1000;
  this->maxSamples = calculateMaxSamples(sampleRate, maxDurationSec);

  Serial.println("[RECORDER] Initializing audio recorder...");
  Serial.printf("[RECORDER] Sample rate: %d Hz\n", sampleRate);
  Serial.printf("[RECORDER] Max duration: %d seconds\n", maxDurationSec);
  Serial.printf("[RECORDER] Max samples: %d\n", maxSamples);
  Serial.printf("[RECORDER] Buffer size: %d bytes\n", maxSamples * sizeof(int16_t));

  // Reserve buffer space
  audioBuffer.reserve(maxSamples);
  rawBuffer.reserve(maxSamples * 4);  // uint8_t buffer for stereo (2 bytes * 2 channels)

  initialized = true;
  Serial.println("[RECORDER] ✓ Initialization complete");

  return true;
}

bool AudioRecorder::startRecording() {
  if (!initialized) {
    Serial.println("[RECORDER] ERROR: Not initialized");
    return false;
  }

  if (echoBase == nullptr) {
    Serial.println("[RECORDER] ERROR: M5EchoBase instance is null");
    return false;
  }

  if (recording) {
    Serial.println("[RECORDER] WARNING: Already recording");
    return false;
  }

  // Clear previous recording
  audioBuffer.clear();
  rawBuffer.clear();
  rawBuffer.resize(maxSamples * 4);  // Allocate buffer for stereo recording (2 bytes * 2 channels)

  Serial.println("[RECORDER] Switching to microphone mode...");
  echoBase->setMute(true);  // Mute speaker, enable microphone
  delay(50);  // Wait for mode switch

  recordingStartTime = millis();
  recording = true;

  Serial.println("[RECORDER] ▶ Recording started");

  // Blocking record call (records entire duration)
  // M5EchoBase records stereo data (L/R interleaved)
  size_t recordSize = maxSamples * 4;  // bytes (2 bytes per sample * 2 channels)
  echoBase->record(rawBuffer.data(), recordSize);

  // Record complete, convert stereo uint8_t buffer to mono int16_t samples
  // Take only left channel (or average L/R for better quality)
  audioBuffer.clear();
  for (size_t i = 0; i < recordSize; i += 4) {
    // Left channel
    int16_t sampleL = (int16_t)((rawBuffer[i + 1] << 8) | rawBuffer[i]);
    // Right channel
    int16_t sampleR = (int16_t)((rawBuffer[i + 3] << 8) | rawBuffer[i + 2]);
    // Average L and R for mono
    int16_t mono = (int32_t)(sampleL + sampleR) / 2;
    audioBuffer.push_back(mono);
  }

  uint32_t duration = millis() - recordingStartTime;
  recording = false;

  Serial.println("[RECORDER] ■ Recording complete");
  Serial.printf("[RECORDER] Duration: %d ms\n", duration);
  Serial.printf("[RECORDER] Samples: %d\n", audioBuffer.size());
  Serial.printf("[RECORDER] Data size: %d bytes\n", getPCMDataSize());

  // Switch back to speaker mode
  Serial.println("[RECORDER] Switching back to speaker mode...");
  echoBase->setMute(false);
  delay(50);

  return true;
}

bool AudioRecorder::stopRecording() {
  if (!recording) {
    Serial.println("[RECORDER] WARNING: Not currently recording");
    return false;
  }

  recording = false;
  Serial.println("[RECORDER] ■ Recording stopped manually");

  return true;
}

uint32_t AudioRecorder::getDurationMs() const {
  if (audioBuffer.empty()) {
    return 0;
  }
  return (audioBuffer.size() * 1000) / sampleRate;
}

void AudioRecorder::clear() {
  audioBuffer.clear();
  rawBuffer.clear();
  recording = false;
  Serial.println("[RECORDER] Buffer cleared");
}

bool AudioRecorder::playback() {
  if (audioBuffer.empty()) {
    Serial.println("[RECORDER] ERROR: No audio data to playback");
    return false;
  }

  if (echoBase == nullptr) {
    Serial.println("[RECORDER] ERROR: M5EchoBase instance is null");
    return false;
  }

  Serial.println("[RECORDER] ♪ Playing back recorded audio...");
  Serial.printf("[RECORDER] Samples: %d, Duration: %d ms\n", audioBuffer.size(), getDurationMs());

  // Convert mono int16_t to stereo uint8_t
  size_t stereoSize = audioBuffer.size() * 4;  // 2 bytes per sample * 2 channels
  uint8_t* stereoData = (uint8_t*)malloc(stereoSize);
  if (!stereoData) {
    Serial.println("[RECORDER] ERROR: Failed to allocate playback buffer");
    return false;
  }

  // Convert to stereo
  for (size_t i = 0; i < audioBuffer.size(); i++) {
    int16_t sample = audioBuffer[i];
    // Left channel
    stereoData[i * 4] = sample & 0xFF;
    stereoData[i * 4 + 1] = (sample >> 8) & 0xFF;
    // Right channel (duplicate)
    stereoData[i * 4 + 2] = sample & 0xFF;
    stereoData[i * 4 + 3] = (sample >> 8) & 0xFF;
  }

  // Play audio
  echoBase->setMute(false);
  delay(10);
  echoBase->play(stereoData, stereoSize);
  delay(100);

  free(stereoData);
  Serial.println("[RECORDER] ♪ Playback complete");
  return true;
}

std::vector<uint8_t> AudioRecorder::getWAVData() const {
  // Calculate sizes
  uint32_t pcmDataSize = getPCMDataSize();
  uint32_t fileSize = 44 + pcmDataSize;

  // Create output buffer
  std::vector<uint8_t> wavData;
  wavData.reserve(fileSize);

  // Helper lambda to write little-endian values
  auto writeLittleEndian = [&wavData](uint32_t value, size_t bytes) {
    for (size_t i = 0; i < bytes; i++) {
      wavData.push_back((value >> (i * 8)) & 0xFF);
    }
  };

  auto writeString = [&wavData](const char* str) {
    for (size_t i = 0; i < 4; i++) {
      wavData.push_back(str[i]);
    }
  };

  // RIFF header
  writeString("RIFF");                          // ChunkID
  writeLittleEndian(fileSize - 8, 4);           // ChunkSize
  writeString("WAVE");                          // Format

  // fmt sub-chunk
  writeString("fmt ");                          // Subchunk1ID
  writeLittleEndian(16, 4);                     // Subchunk1Size (16 for PCM)
  writeLittleEndian(1, 2);                      // AudioFormat (1 = PCM)
  writeLittleEndian(1, 2);                      // NumChannels (1 = mono)
  writeLittleEndian(sampleRate, 4);             // SampleRate
  writeLittleEndian(sampleRate * 2, 4);         // ByteRate (SampleRate * NumChannels * BitsPerSample/8)
  writeLittleEndian(2, 2);                      // BlockAlign (NumChannels * BitsPerSample/8)
  writeLittleEndian(16, 2);                     // BitsPerSample

  // data sub-chunk
  writeString("data");                          // Subchunk2ID
  writeLittleEndian(pcmDataSize, 4);            // Subchunk2Size

  // PCM data
  const uint8_t* pcmBytes = reinterpret_cast<const uint8_t*>(audioBuffer.data());
  for (size_t i = 0; i < pcmDataSize; i++) {
    wavData.push_back(pcmBytes[i]);
  }

  return wavData;
}
