/*
 * AudioRecorder.cpp
 *
 * Implementation of audio recording wrapper for M5Stack ATOMIC Echo Base
 */

#include "AudioRecorder.h"

// Global AudioRecorder instance
AudioRecorder Recorder;

AudioRecorder::AudioRecorder()
  : initialized(false)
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

bool AudioRecorder::begin(uint32_t sampleRate, uint8_t maxDurationSec) {
  if (initialized) {
    Serial.println("[RECORDER] Already initialized");
    return true;
  }

  this->sampleRate = sampleRate;
  this->maxDurationMs = maxDurationSec * 1000;
  this->maxSamples = calculateMaxSamples(sampleRate, maxDurationSec);

  Serial.println("[RECORDER] Initializing audio recorder...");
  Serial.printf("[RECORDER] Sample rate: %d Hz\n", sampleRate);
  Serial.printf("[RECORDER] Max duration: %d seconds\n", maxDurationSec);
  Serial.printf("[RECORDER] Max samples: %d\n", maxSamples);
  Serial.printf("[RECORDER] Buffer size: %d bytes\n", maxSamples * sizeof(int16_t));

  // Reserve buffer space to avoid reallocation during recording
  audioBuffer.reserve(maxSamples);

  // Note: Speaker/Mic switching is done in startRecording()/stopRecording()
  // to allow speaker use (beeps, TTS) before recording

  initialized = true;
  Serial.println("[RECORDER] ✓ Initialization complete");
  Serial.println("[RECORDER] Note: Speaker will be disabled when recording starts");

  return true;
}

bool AudioRecorder::startRecording() {
  if (!initialized) {
    Serial.println("[RECORDER] ERROR: Not initialized");
    return false;
  }

  if (recording) {
    Serial.println("[RECORDER] WARNING: Already recording");
    return false;
  }

  // IMPORTANT: Switch from speaker to microphone
  Serial.println("[RECORDER] Switching from speaker to microphone...");
  M5.Speaker.end();

  if (!M5.Mic.isEnabled()) {
    if (!M5.Mic.begin()) {
      Serial.println("[RECORDER] ERROR: M5.Mic.begin() failed");
      return false;
    }
  }

  M5.Mic.setSampleRate(sampleRate);

  // Clear previous recording
  audioBuffer.clear();
  recordingStartTime = millis();
  recording = true;

  Serial.println("[RECORDER] ▶ Recording started");
  return true;
}

bool AudioRecorder::stopRecording() {
  if (!recording) {
    Serial.println("[RECORDER] WARNING: Not currently recording");
    return false;
  }

  recording = false;
  uint32_t duration = millis() - recordingStartTime;

  Serial.println("[RECORDER] ■ Recording stopped");
  Serial.printf("[RECORDER] Duration: %d ms\n", duration);
  Serial.printf("[RECORDER] Samples: %d\n", audioBuffer.size());
  Serial.printf("[RECORDER] Data size: %d bytes\n", getPCMDataSize());

  // IMPORTANT: Re-enable speaker after microphone use
  Serial.println("[RECORDER] Re-enabling speaker...");
  M5.Mic.end();
  M5.Speaker.begin();

  return true;
}

bool AudioRecorder::record() {
  if (!recording) {
    return false;
  }

  // Check if max duration reached
  if (millis() - recordingStartTime >= maxDurationMs) {
    Serial.println("[RECORDER] Max duration reached, stopping...");
    stopRecording();
    return false;
  }

  // Check if buffer full
  if (isFull()) {
    Serial.println("[RECORDER] Buffer full, stopping...");
    stopRecording();
    return false;
  }

  // Record samples from microphone
  // IMPORTANT: CHUNK_SIZE should be 256 for optimal performance
  static const size_t CHUNK_SIZE = 256;
  int16_t samples[CHUNK_SIZE];

  if (M5.Mic.isEnabled()) {
    // IMPORTANT: Third argument must be sample rate, not 0!
    if (M5.Mic.record(samples, CHUNK_SIZE, sampleRate)) {
      // Add samples to buffer (make sure not to exceed max)
      size_t samplesToAdd = min(CHUNK_SIZE, maxSamples - audioBuffer.size());

      for (size_t i = 0; i < samplesToAdd; i++) {
        audioBuffer.push_back(samples[i]);
      }
    }
  }

  return true;  // Still recording
}

uint32_t AudioRecorder::getDurationMs() const {
  if (audioBuffer.empty()) {
    return 0;
  }
  return (audioBuffer.size() * 1000) / sampleRate;
}

void AudioRecorder::clear() {
  audioBuffer.clear();
  recording = false;
  Serial.println("[RECORDER] Buffer cleared");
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

