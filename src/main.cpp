/*
 * M5 AtomS3R Shopping List Voice Agent - Day 1 TTS Test
 *
 * Purpose: Verify AquesTalk-ESP32 TTS functionality before full implementation
 *
 * Test Steps:
 * 1. M5Speaker basic test (440Hz beep)
 * 2. AquesTalk-ESP32 initialization
 * 3. Text-to-speech synthesis
 * 4. Audio playback
 *
 * Hardware: M5Stack AtomS3R + ATOMIC Echo Base
 *
 * Success Criteria:
 * - Beep sound clear and audible
 * - "こんにちは" synthesized and played successfully
 * - Stable operation (3 consecutive successful runs)
 */

#include <M5Unified.h>
#include "AquesTalkTTS.h"

// Test configuration
#define TEST_MODE 1  // 0: Beep only, 1: Full TTS test

// Test state
enum TestState {
  TEST_INIT,
  TEST_BEEP,
  TEST_TTS_INIT,
  TEST_TTS_SYNTHESIS,
  TEST_TTS_PLAYBACK,
  TEST_COMPLETE,
  TEST_ERROR
};

TestState currentState = TEST_INIT;
int testCount = 0;
const int MAX_TEST_RUNS = 3;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=== M5 AtomS3R Shopping List - TTS Test ===");
  Serial.println("Day 1: AquesTalk-ESP32 Verification");
  Serial.println();

  // Initialize M5Unified
  auto cfg = M5.config();
  M5.begin(cfg);

  Serial.println("[INIT] M5Unified initialized");

  // Initialize Speaker
  M5.Speaker.begin();
  M5.Speaker.setVolume(128);
  Serial.println("[INIT] M5.Speaker initialized (volume: 128)");

  // Display initialization
  if (M5.Display.width() > 0) {
    M5.Display.setTextSize(1);
    M5.Display.println("TTS Test");
    M5.Display.println("Press Btn");
  }

  Serial.println();
  Serial.println("=== Test 1: M5.Speaker Beep Test ===");
  currentState = TEST_BEEP;
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    handleButtonPress();
  }

  delay(100);
}

void handleButtonPress() {
  switch (currentState) {
    case TEST_BEEP:
      runBeepTest();
      break;

    case TEST_TTS_INIT:
      runTTSInitTest();
      break;

    case TEST_TTS_SYNTHESIS:
      runTTSSynthesisTest();
      break;

    case TEST_COMPLETE:
      Serial.println("\n[TEST] All tests completed!");
      Serial.printf("[RESULT] %d/%d successful runs\n", testCount, MAX_TEST_RUNS);
      if (testCount >= MAX_TEST_RUNS) {
        Serial.println("[SUCCESS] TTS verification PASSED ✓");
      } else {
        Serial.println("[WARNING] Some tests failed");
      }
      // Reset for next test cycle
      testCount = 0;
      currentState = TEST_BEEP;
      break;

    case TEST_ERROR:
      Serial.println("[ERROR] Test failed. Reset to try again.");
      currentState = TEST_BEEP;
      testCount = 0;
      break;
  }
}

void runBeepTest() {
  Serial.println("[TEST] Running beep test...");
  Serial.println("[ACTION] Playing 440Hz tone for 1 second");

  unsigned long start = millis();
  M5.Speaker.tone(440, 1000);
  while (M5.Speaker.isPlaying()) {
    delay(10);
  }
  unsigned long duration = millis() - start;

  Serial.printf("[RESULT] Beep completed in %lums\n", duration);
  Serial.println("[✓] Beep test PASSED");
  Serial.println();

  if (M5.Display.width() > 0) {
    M5.Display.clear();
    M5.Display.println("Beep OK");
  }

  if (TEST_MODE == 1) {
    Serial.println("=== Test 2: AquesTalk TTS Initialization ===");
    Serial.println("[INFO] Press button to initialize AquesTalk");
    currentState = TEST_TTS_INIT;
  } else {
    Serial.println("[INFO] Beep-only mode. Test complete.");
    currentState = TEST_COMPLETE;
  }
}

void runTTSInitTest() {
  Serial.println("[TEST] Initializing AquesTalk-ESP32...");

  // Initialize AquesTalk with Kanji support
  int iret = TTS.createK();

  if (iret != 0) {
    Serial.printf("[ERROR] TTS.createK() failed with code: %d\n", iret);
    if (iret == 501) {
      Serial.println("[ERROR] Reason: SD card not found");
      Serial.println("[INFO] Note: This version expects embedded dictionary");
    }

    if (M5.Display.width() > 0) {
      M5.Display.clear();
      M5.Display.println("TTS ERR");
      M5.Display.printf("Code:%d", iret);
    }

    currentState = TEST_ERROR;
    return;
  }

  Serial.println("[✓] TTS initialized successfully");
  Serial.println();

  if (M5.Display.width() > 0) {
    M5.Display.clear();
    M5.Display.println("TTS Init OK");
  }

  Serial.println("=== Test 3: TTS Synthesis & Playback ===");
  Serial.println("[INFO] Press button to synthesize and play speech");
  currentState = TEST_TTS_SYNTHESIS;
}

void runTTSSynthesisTest() {
  Serial.println("[TEST] Synthesizing speech...");
  Serial.println("[TEXT] こんにちは");

  if (M5.Display.width() > 0) {
    M5.Display.clear();
    M5.Display.println("Playing...");
  }

  unsigned long start = micros();

  // Synthesize and play Japanese text
  // Speed: 100 (normal speed)
  int result = TTS.playK("こんにちは", 100);

  unsigned long duration = micros() - start;

  if (result == 0) {
    Serial.printf("[✓] Synthesis and playback completed in %.2fms\n", duration / 1000.0);
    testCount++;

    if (M5.Display.width() > 0) {
      M5.Display.clear();
      M5.Display.printf("OK %d/%d", testCount, MAX_TEST_RUNS);
    }

    if (testCount < MAX_TEST_RUNS) {
      Serial.printf("\n[INFO] Test %d/%d completed. Press button for next test.\n",
                    testCount, MAX_TEST_RUNS);
      Serial.println();
    } else {
      Serial.println();
      Serial.println("=== All Tests Completed ===");
      currentState = TEST_COMPLETE;
      handleButtonPress(); // Auto-print results
    }
  } else {
    Serial.printf("[ERROR] TTS.playK() failed with code: %d\n", result);

    if (M5.Display.width() > 0) {
      M5.Display.clear();
      M5.Display.println("Play ERR");
    }

    currentState = TEST_ERROR;
  }
}
