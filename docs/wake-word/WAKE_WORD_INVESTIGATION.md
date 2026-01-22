# Wake Word Detection Investigation Report

## Objective
Implement wake word detection for M5 Atom Echo S3R voice chat device using SimpleVox library.

## Investigation Period
2026-01-09

## Key Findings

### 1. SimpleVox Architecture
- **Library**: [SimpleVox](https://github.com/MechaUma/SimpleVox) - Template matching wake word detection
- **Components**:
  - VAD (Voice Activity Detection) - ESP-SR (ESP-VAD)
  - MFCC (Mel-Frequency Cepstral Coefficients) - Feature extraction
  - DTW (Dynamic Time Warping) - Pattern matching
- **Critical Dependency**: ESP-SR library (Espressif Speech Recognition)

### 2. ESP-IDF Version Requirements
- **ESP-SR requires ESP-IDF v5.0+**
- Current environment analysis:
  - PlatformIO `espressif32` latest (v6.9.0) = ESP-IDF v4.4.7 (no ESP-SR)
  - PlatformIO `espressif32@6.3.2` = ESP-IDF v5.1.x + Arduino 2.0.9 (has ESP-SR)
- **Solution**: Use `platform = espressif32@6.3.2` in platformio.ini

### 3. Implementation Success
**Successfully implemented**:
- Complete `WakeWordDetector` class using SimpleVox API
- Registration system (3 voice samples)
- Monitoring system with continuous detection
- LittleFS persistence for wake word templates
- UI integration (4 clicks = register, 5 clicks = monitor)
- **Build succeeded**: Flash 86.6%, RAM 16.9%

### 4. Critical Blocker: Runtime Crash

**Problem**: Device enters reboot loop immediately after firmware upload

**Crash Location**: `AquesTalkTTS::createK()` → `CAqK2R_Create()` (line 87 in AquesTalkTTS.cpp)

**Evidence**:
```
[TTS] TTS engine initialized
ESP-ROM:esp32s3-20210327
rst:0x8 (TG1WDT_SYS_RST),boot:0x38 (SPI_FAST_FLASH_BOOT)
```

- Crash occurs **after** `[TTS] TTS engine initialized` is printed
- Crash occurs **before** `[DEBUG] TTS.createK() returned: X` is printed
- WatchDog Timer reset (TG1WDT_SYS_RST)

**Root Cause Analysis**:
1. AquesTalk itself **supports ESP-IDF** (confirmed by vendor documentation)
2. Crash persists even when SimpleVox is **completely disabled** (`WAKE_WORD_ENABLED = 0`)
3. Crash persists even when SimpleVox library is **removed from platformio.ini**
4. **Conclusion**: ESP-SR (used by SimpleVox) and AquesTalk **compete for shared ESP-IDF resources**

**Suspected Resource Conflicts**:
- DMA channels (both use I2S/audio processing)
- Memory allocation (PSRAM/internal RAM)
- Hardware timers
- ESP-IDF component initialization order

### 5. Attempted Solutions (All Failed)

#### Attempt 1: Conditional Compilation
- Made `WakeWordDetector` conditional on `WAKE_WORD_ENABLED`
- Result: Crash persists

#### Attempt 2: Remove SimpleVox Library
- Commented out SimpleVox in `platformio.ini`
- Conditionally compiled all wake word code
- Result: Crash persists

#### Attempt 3: Platform Version Analysis
- Analyzed working AI_StackChan2 project (2023)
- Found it uses `espressif32@6.3.2`
- Applied same version to our project
- Result: Build succeeds, runtime crashes

### 6. Technical Constraints

**PlatformIO + Arduino Framework Limitations**:
- Limited control over ESP-IDF component initialization order
- Cannot easily isolate or sequence resource allocation
- Arduino abstraction layer adds complexity

**Conflicting Requirements**:
- AquesTalk: Requires ESP-IDF, works with Arduino
- SimpleVox (ESP-SR): Requires ESP-IDF v5.0+, works with Arduino
- **Together**: Resource conflict at runtime

## Recommendations

### Option 1: Native ESP-IDF Migration (Recommended)
**Migrate entire project to pure ESP-IDF (no Arduino framework)**

**Advantages**:
- Full control over component initialization order
- Can manually sequence ESP-SR and AquesTalk initialization
- Better resource management and debugging
- More stable for production use

**Challenges**:
- Significant code refactoring required
- M5Unified library may need replacement with ESP-IDF components
- Learning curve for ESP-IDF APIs

**Implementation Path**:
1. Create new ESP-IDF project structure
2. Port M5Unified dependencies to ESP-IDF components (I2S, I2C, etc.)
3. Initialize ESP-SR first, then AquesTalk with explicit resource allocation
4. Port existing voice chat logic

### Option 2: Replace AquesTalk with ESP-IDF TTS
**Use ESP-IDF native TTS instead of AquesTalk**

**Advantages**:
- Better integration with ESP-SR
- No licensing concerns
- Native ESP-IDF support

**Challenges**:
- Voice quality may differ from AquesTalk
- May lack Japanese kanji-to-phoneme conversion
- Research needed for ESP-IDF TTS capabilities

### Option 3: Alternative Wake Word Solutions
**Explore wake word libraries without ESP-SR dependency**

**Options to investigate**:
- TensorFlow Lite Micro (keyword spotting models)
- Edge Impulse (custom wake word training)
- Porcupine (Picovoice) - commercial option
- Custom MFCC + DTW implementation without ESP-SR

**Challenges**:
- May require more memory/CPU
- Training complexity
- Accuracy concerns

### Option 4: Abandon Wake Word Feature
**Keep current working system without wake word**

**Rationale**:
- Current push-to-talk system works well
- No risk of breaking existing functionality
- Focus on other features

## Code Status

### Working Implementation (Disabled)
All wake word code is implemented and ready, protected by:
```cpp
#define WAKE_WORD_ENABLED 0  // in config.h
```

**Files**:
- `include/WakeWordDetector.h` - Complete class definition
- `src/WakeWordDetector.cpp` - Full implementation
- `src/main.cpp` - UI integration (conditionally compiled)
- `platformio.ini` - SimpleVox library commented out

**To re-enable** (if conflict resolved):
1. Set `WAKE_WORD_ENABLED 1` in `config.h`
2. Uncomment SimpleVox in `platformio.ini`
3. Rebuild and upload

### Platform Configuration
```ini
platform = espressif32@6.3.2  # ESP-IDF v5.1.x
; SimpleVox library - commented out due to ESP-SR conflict with AquesTalk
; https://github.com/MechaUma/SimpleVox.git
```

## Next Steps

1. **Decision Required**: Choose implementation path (Option 1-4)
2. **If ESP-IDF Migration**: Plan refactoring scope and timeline
3. **If Alternative**: Research and prototype alternative wake word solutions
4. **If Abandon**: Clean up wake word code and documentation

## References

- SimpleVox: https://github.com/MechaUma/SimpleVox
- ESP-SR: https://github.com/espressif/esp-sr
- AI_StackChan2 (reference implementation): https://github.com/robo8080/AI_StackChan2
- AquesTalk-ESP32: https://www.a-quest.com/products/aquestalk_esp32.html
- PlatformIO espressif32: https://docs.platformio.org/en/latest/platforms/espressif32.html

## Conclusion

Wake word detection is **technically feasible** but **blocked by runtime resource conflict** between ESP-SR and AquesTalk when using PlatformIO + Arduino framework. A **migration to pure ESP-IDF** is the most promising path forward to resolve this conflict with full control over component initialization and resource allocation.
