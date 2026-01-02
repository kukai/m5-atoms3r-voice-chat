/*
 * AudioRecorder.h
 *
 * Audio recording wrapper for M5Stack ATOMIC Echo Base
 * Handles microphone input, buffering, and PCM data management
 *
 * Required: M5EchoBase library
 */

#ifndef AUDIO_RECORDER_H
#define AUDIO_RECORDER_H

#include <Arduino.h>
#include <vector>

// Forward declaration
class M5EchoBase;

class AudioRecorder {
public:
  AudioRecorder();
  ~AudioRecorder();

  // Initialize audio recorder with M5EchoBase instance
  // echobase: Pointer to M5EchoBase instance
  // sampleRate: Recording sample rate in Hz (default: 16000 for Whisper API)
  // maxDurationSec: Maximum recording duration in seconds (default: 5)
  // Returns: true on success, false otherwise
  bool begin(M5EchoBase* echobase, uint32_t sampleRate = 16000, uint8_t maxDurationSec = 5);

  // Start recording (non-blocking, call record() in loop to capture audio)
  // Returns: true on success, false otherwise
  bool startRecording();

  // Record audio chunk (call in loop while recording)
  // Returns: true if recording continues, false if stopped (by max duration or VAD)
  bool record();

  // Stop recording
  // Returns: true on success, false otherwise
  bool stopRecording();

  // Check if currently recording
  bool isRecording() const { return recording; }

  // Get recorded sample count
  size_t getSampleCount() const { return audioBuffer.size(); }

  // Get recording duration in milliseconds
  uint32_t getDurationMs() const;

  // Get recorded PCM data
  // Returns: pointer to int16_t sample buffer
  const int16_t* getPCMData() const { return audioBuffer.data(); }

  // Get PCM data size in bytes
  size_t getPCMDataSize() const { return audioBuffer.size() * sizeof(int16_t); }

  // Clear recorded data
  void clear();

  // Get sample rate
  uint32_t getSampleRate() const { return sampleRate; }

  // Get max samples (based on max duration)
  size_t getMaxSamples() const { return maxSamples; }

  // Check if buffer is full
  bool isFull() const { return audioBuffer.size() >= maxSamples; }

  // Generate WAV file data (with WAV header)
  // Returns: vector containing complete WAV file (header + PCM data)
  std::vector<uint8_t> getWAVData() const;

  // Get WAV file size in bytes (header + PCM data)
  size_t getWAVDataSize() const { return 44 + getPCMDataSize(); }

  // Playback recorded audio
  // Returns: true on success, false otherwise
  bool playback();

  // Voice Activity Detection (VAD)
  // Returns: true if silence detected for sufficient duration, false otherwise
  bool shouldStopByVAD();

  // Set VAD parameters
  // rmsThreshold: RMS threshold for voice detection (default: 300)
  // silenceDurationMs: Duration of silence before stopping (default: 1500ms)
  void setVADParams(float rmsThreshold = 300.0f, uint32_t silenceDurationMs = 1500);

  // Enable/disable VAD
  void enableVAD(bool enabled) { vadEnabled = enabled; }

  // Check if VAD is enabled
  bool isVADEnabled() const { return vadEnabled; }

private:
  M5EchoBase* echoBase;
  bool initialized;
  bool recording;
  uint32_t sampleRate;
  uint32_t maxDurationMs;
  size_t maxSamples;
  unsigned long recordingStartTime;

  std::vector<int16_t> audioBuffer;
  std::vector<uint8_t> rawBuffer;  // Temporary buffer for M5EchoBase.record()

  // VAD parameters
  bool vadEnabled;
  float vadRMSThreshold;
  uint32_t vadSilenceDurationMs;
  unsigned long lastVoiceActivityTime;

  // Calculate max samples from duration and sample rate
  size_t calculateMaxSamples(uint32_t sampleRate, uint8_t durationSec);

  // Calculate RMS (Root Mean Square) of recent samples for VAD
  float calculateRMS(size_t sampleCount);
};

// Global AudioRecorder instance
extern AudioRecorder Recorder;

#endif // AUDIO_RECORDER_H
