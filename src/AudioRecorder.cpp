/*
 * AudioRecorder.cpp
 *
 * Implementation of audio recording wrapper using M5Unified for M5Stack devices
 */

#include "AudioRecorder.h"
#include <M5Unified.h>

// Global AudioRecorder instance
AudioRecorder Recorder;

AudioRecorder::AudioRecorder()
  : initialized(false)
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

  // Note: Don't reserve PSRAM vector - it can cause issues
  // audioBuffer will grow dynamically as needed during recording

  // Initialize M5Unified Mic
  auto mic_cfg = M5.Mic.config();
  mic_cfg.sample_rate = sampleRate;
  mic_cfg.stereo = false;  // Mono recording
  mic_cfg.over_sampling = 2;
  M5.Mic.config(mic_cfg);

  initialized = true;
  Serial.println("[RECORDER] ✓ Initialization complete");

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

  // Clear previous recording
  audioBuffer.clear();
  // Note: Don't reserve - vector will grow dynamically during record()

  // Stop speaker to free I2S for microphone
  Serial.println("[RECORDER] Stopping speaker...");
  M5.Speaker.end();
  delay(100);

  Serial.println("[RECORDER] Starting microphone...");
  M5.Mic.begin();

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

  // Record samples chunk by chunk
  if (M5.Mic.isEnabled()) {
    // Record a chunk (160 samples = 10ms at 16kHz)
    const size_t CHUNK_SAMPLES = 160;

    // Calculate remaining space in buffer
    size_t samplesToRead = min(CHUNK_SAMPLES, maxSamples - audioBuffer.size());

    if (samplesToRead > 0) {
      // Pre-allocate space
      size_t currentSize = audioBuffer.size();
      audioBuffer.resize(currentSize + samplesToRead);

      // Record directly into vector (sample_rate and stereo match begin() config)
      M5.Mic.record(&audioBuffer[currentSize], samplesToRead, sampleRate, false);

      // Check buffer overflow
      if (audioBuffer.size() >= maxSamples) {
        Serial.println("[RECORDER] Buffer full, stopping recording");
        stopRecording();
        return false;
      }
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

  // Stop microphone
  M5.Mic.end();
  delay(100);

  // Restart speaker
  Serial.println("[RECORDER] Restarting speaker...");
  M5.Speaker.begin();
  // Volume will be set by main.cpp after initialization

  uint32_t duration = millis() - recordingStartTime;
  Serial.println("[RECORDER] ■ Recording complete");
  Serial.printf("[RECORDER] Duration: %d ms\n", duration);
  Serial.printf("[RECORDER] Samples: %d\n", audioBuffer.size());
  Serial.printf("[RECORDER] Data size: %d bytes\n", getPCMDataSize());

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
  recording = false;
  Serial.println("[RECORDER] Buffer cleared");
}

bool AudioRecorder::playback() {
  if (audioBuffer.empty()) {
    Serial.println("[RECORDER] ERROR: No audio data to playback");
    return false;
  }

  Serial.println("[RECORDER] ♪ Playing back recorded audio...");
  Serial.printf("[RECORDER] Samples: %d, Duration: %d ms\n", audioBuffer.size(), getDurationMs());

  // Play audio using M5.Speaker
  M5.Speaker.playRaw(audioBuffer.data(),
                     audioBuffer.size(),
                     sampleRate,
                     false,  // mono
                     1,      // repeat once
                     0);     // channel 0

  // Wait for playback to complete
  int durationMs = getDurationMs();
  delay(durationMs + 100);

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
