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
  , recordingStartTime(0)
  , vadEnabled(false)
  , vadRMSThreshold(300.0f)
  , vadSilenceDurationMs(1500)
  , lastVoiceActivityTime(0) {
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
  audioBuffer.reserve(maxSamples);

  Serial.println("[RECORDER] Switching to microphone mode...");
  echoBase->setMute(true);  // Mute speaker, enable microphone
  delay(50);  // Wait for mode switch

  recordingStartTime = millis();
  lastVoiceActivityTime = millis();  // Initialize VAD timer
  recording = true;

  Serial.println("[RECORDER] ▶ Recording started");

  return true;
}

bool AudioRecorder::record() {
  if (!recording) {
    return false;
  }

  // Check max duration
  if (millis() - recordingStartTime >= maxDurationMs) {
    Serial.printf("[RECORDER] Max duration (%dms) reached\n", maxDurationMs);
    stopRecording();
    return false;
  }

  // Check VAD if enabled
  if (vadEnabled && shouldStopByVAD()) {
    Serial.println("[RECORDER] VAD triggered, stopping recording");
    stopRecording();
    return false;
  }

  // Record a chunk (160 samples = 10ms at 16kHz)
  const size_t CHUNK_SAMPLES = 160;
  const size_t CHUNK_BYTES = CHUNK_SAMPLES * 4;  // Stereo, 2 bytes per sample * 2 channels

  uint8_t chunk[CHUNK_BYTES];
  echoBase->record(chunk, CHUNK_BYTES);

  // Convert stereo to mono and append to buffer
  for (size_t i = 0; i < CHUNK_BYTES; i += 4) {
    // Left channel
    int16_t sampleL = (int16_t)((chunk[i + 1] << 8) | chunk[i]);
    // Right channel
    int16_t sampleR = (int16_t)((chunk[i + 3] << 8) | chunk[i + 2]);
    // Average L and R for mono
    int16_t mono = (int32_t)(sampleL + sampleR) / 2;
    audioBuffer.push_back(mono);

    // Check buffer overflow
    if (audioBuffer.size() >= maxSamples) {
      Serial.println("[RECORDER] Buffer full, stopping recording");
      stopRecording();
      return false;
    }
  }

  return true;  // Continue recording
}

bool AudioRecorder::stopRecording() {
  if (!recording) {
    Serial.println("[RECORDER] WARNING: Not currently recording");
    return false;
  }

  recording = false;

  uint32_t duration = millis() - recordingStartTime;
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

// VAD parameter configuration
void AudioRecorder::setVADParams(float rmsThreshold, uint32_t silenceDurationMs) {
  vadRMSThreshold = rmsThreshold;
  vadSilenceDurationMs = silenceDurationMs;
  Serial.printf("[RECORDER] VAD params: RMS threshold=%.1f, silence duration=%dms\n",
                vadRMSThreshold, vadSilenceDurationMs);
}

// Calculate RMS of recent samples
float AudioRecorder::calculateRMS(size_t sampleCount) {
  if (audioBuffer.size() == 0 || sampleCount == 0) {
    return 0.0f;
  }

  // Calculate RMS of last N samples
  size_t startIdx = audioBuffer.size() > sampleCount ? audioBuffer.size() - sampleCount : 0;
  float sum = 0.0f;

  for (size_t i = startIdx; i < audioBuffer.size(); i++) {
    float sample = (float)audioBuffer[i];
    sum += sample * sample;
  }

  size_t count = audioBuffer.size() - startIdx;
  return sqrt(sum / count);
}

// Voice Activity Detection
bool AudioRecorder::shouldStopByVAD() {
  if (!vadEnabled || !recording) {
    return false;
  }

  // Need at least 100ms of audio to analyze (1600 samples at 16kHz)
  if (audioBuffer.size() < 1600) {
    lastVoiceActivityTime = millis();  // Reset timer for initial period
    return false;
  }

  // Calculate RMS of recent 100ms (1600 samples at 16kHz)
  float rms = calculateRMS(1600);

  // Check if voice is active
  if (rms > vadRMSThreshold) {
    lastVoiceActivityTime = millis();
    // Serial.printf("[RECORDER] VAD: Voice active (RMS=%.1f > %.1f)\n", rms, vadRMSThreshold);
    return false;  // Voice detected, continue recording
  }

  // Check if silence duration exceeds threshold
  unsigned long silenceDuration = millis() - lastVoiceActivityTime;

  // Log every 500ms when in silence
  static unsigned long lastLogTime = 0;
  if (millis() - lastLogTime > 500) {
    Serial.printf("[RECORDER] VAD: Silence %lums, RMS=%.1f (threshold: %.1f)\n",
                  silenceDuration, rms, vadRMSThreshold);
    lastLogTime = millis();
  }

  if (silenceDuration >= vadSilenceDurationMs) {
    Serial.printf("[RECORDER] VAD: Stopping! Silence %lums (RMS=%.1f < %.1f)\n",
                  silenceDuration, rms, vadRMSThreshold);
    return true;  // Stop recording due to silence
  }

  return false;  // Continue recording
}
