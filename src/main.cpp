/*
 * M5 AtomS3R Shopping List Voice Agent - Day 1 TTS Test
 *
 * Purpose: Verify AquesTalk-ESP32 TTS functionality before full implementation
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
  TEST_COMPLETE,
  TEST_ERROR
};

TestState currentState = TEST_INIT;
int testCount = 0;
const int MAX_TEST_RUNS = 3;

// Forward declarations
void handleButtonPress();
void runBeepTest();
void runTTSInitTest();
void runTTSSynthesisTest();

void setup() {
  // M5Stack起動前に設定
  auto cfg = M5.config();

  // IMPORTANT: Enable ATOMIC Echo Base
  cfg.external_speaker.atomic_echo = true;

  // M5オブジェクトの初期化
  M5.begin(cfg);

  // シリアル通信を初期化
  Serial.begin(115200);
  delay(100);

  Serial.println("=== M5 AtomS3R Shopping List - TTS Test ===");
  Serial.println("Day 1: AquesTalk-ESP32 Verification");
  Serial.println();

  Serial.println("[INIT] M5Unified initialized");

  // Speaker is initialized by M5.begin(), just set volume
  M5.Speaker.setVolume(30);
  Serial.println("[INIT] M5.Speaker initialized (volume: 30)");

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
  delay(1100);  // Wait for tone to finish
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

  // Initialize AquesTalk
  int iret = TTS.createK();

  if (iret != 0) {
    Serial.printf("[ERROR] TTS.createK() failed with code: %d\n", iret);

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

  // Test with Kanji/Hiragana text
  const char* testTexts[] = {
    "こんにちは",
    "買い物リスト",
    "牛乳を追加しました"
  };
  int currentTestIdx = testCount % 3;
  const char* testText = testTexts[currentTestIdx];

  Serial.printf("[TEXT] %s\n", testText);

  if (M5.Display.width() > 0) {
    M5.Display.clear();
    M5.Display.println("Playing...");
  }

  unsigned long start = micros();

  // Synthesize and play (automatic Kanji conversion if available)
  // Speed: 100 (normal speed)
  int result = TTS.playK(testText, 100);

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
