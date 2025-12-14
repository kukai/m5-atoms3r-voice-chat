# CLAUDE.md

This file provides guidance to Claude Code when working with this M5Stack AtomS3R shopping list voice agent project.

## Project Overview

Shopping list voice agent for M5Stack AtomS3R with ATOMIC Echo Base. Currently in Day 1 phase: testing AquesTalk-ESP32 TTS functionality.

## Current Development Phase

**Day 1: AquesTalk-ESP32 TTS Verification - ✅ COMPLETED (with Kanji Support)**
- Status: Successfully verified AquesTalk-ESP32 on AtomS3R with full Japanese text support
- Test results: 3/3 successful runs (100% success rate)
- Audio quality: Practical level, clearly audible
- Features implemented:
  - ✅ Roman phonetic mode (initial goal)
  - ✅ **Kanji/Hiragana direct input** (bonus achievement)
- Next phase: Week 1 device-side implementation (WiFi, recording, HTTP communication)

## Development Commands

### Build and Upload
```bash
# Build the project
pio build

# Upload to device
pio run --target upload

# Monitor serial output (115200 baud)
pio device monitor

# Upload and monitor
pio run --target upload --target monitor

# Clean build
pio clean
```

## Project Architecture

### Hardware
- **Device**: M5Stack AtomS3R (ESP32-S3, 512KB SRAM + PSRAM)
- **Audio**: ATOMIC Echo Base (speaker + microphone)
- **Platform**: PlatformIO + Arduino framework
- **Partition**: Custom 4MB app partition (`max_app_4MB.csv`)

### Current Implementation (Day 1)

**Purpose**: Verify AquesTalk-ESP32 TTS works before full implementation

**Test Code Structure** (`src/main.cpp`):
1. M5Unified initialization
2. M5.Speaker basic test (440Hz beep)
3. AquesTalk-ESP32 initialization
4. Text-to-speech synthesis test
5. Audio playback via M5.Speaker

### Key Components

**AquesTalk-ESP32**:
- Location: `lib/aquestalk-esp32_s/` (not in repo, user must download)
- Static library: `libaquestalk_s.a` for ESP32-S3
- **API Type**: Frame-based synthesis (not all-at-once)
- Key functions:
  - `CAqTkPicoF_Init(buf, lenFrame, key)`: Initialize TTS engine with work buffer and frame length
  - `CAqTkPicoF_SetKoe(koe, speed, lenPause)`: Set phonetic text and synthesis parameters
  - `CAqTkPicoF_SyntheFrame(wav, pLen)`: Synthesize one frame (returns 0=continue, 1=end)
  - `CAqTkPicoF_End()`: Clean up TTS engine
- **Important**: Uses Roman phonetic symbols (e.g., "ko'nnichiwa" for こんにちは)
- **Kanji Conversion**: Requires dictionary file (aqdic_m.bin) and access functions (not included in basic library)

**M5Unified Integration**:
- **CRITICAL**: Must configure BEFORE M5.begin():
  ```cpp
  auto cfg = M5.config();
  cfg.external_speaker.atomic_echo = true;  // REQUIRED for ATOMIC Echo Base
  M5.begin(cfg);
  ```
- `M5.Speaker.setVolume(vol)`: Set volume (0-255)
- `M5.Speaker.tone(freq, duration)`: Test beep
- `M5.Speaker.playRaw(pcm, samples, rate, stereo, repeat, channel)`: Play PCM audio (8kHz for AquesTalk)

### File Structure

```
m5-atoms3r-shopping-list/
├── src/
│   ├── main.cpp              # Day 1 TTS test code (✅ working)
│   └── AquesTalkTTS.cpp      # TTS wrapper implementation
├── include/
│   └── AquesTalkTTS.h        # TTS wrapper header
├── lib/
│   └── aquestalk-esp32_s/    # AquesTalk library (not in repo)
├── test/                      # Test files
├── platformio.ini            # PlatformIO config
├── max_app_4MB.csv           # Custom partition table
├── .gitignore
├── README.md                 # User documentation
├── CLAUDE.md                 # This file (dev guidance)
├── PROJECT_SPEC.md           # Full project specification
├── DECISIONS.md              # Technical decisions log
└── TODO.md                   # Development task list
```

## Dependencies

### PlatformIO Libraries
- `m5stack/M5Unified`: Hardware abstraction (**MUST use latest version**)
- `m5stack/M5Atomic-EchoBase`: ATOMIC Echo Base support (**REQUIRED**)

### External Libraries
- AquesTalk ESP32-S3: Commercial TTS library (evaluation version available)
  - Download: https://www.a-quest.com/products/aquestalk_esp32.html
  - Place in: `lib/aquestalk-esp32_s/`
  - Use ESP32-S3 variant: `lib/aquestalk-esp32_s/src/esp32s3/libaquestalk_s.a`

## Important Notes

### AquesTalk-ESP32 Setup
- **Not included in repository** (commercial library)
- User must download from AQUEST website
- Evaluation version has "ナ行、マ行" → "ヌ" limitation
- Place library files in `lib/aquestalk-esp32_s/` before building

### Build Flags
```ini
-DBOARD_HAS_PSRAM              # Enable PSRAM support
-mfix-esp32-psram-cache-issue  # ESP32-S3 PSRAM fix
-DARDUINO_USB_MODE=1           # Enable USB CDC
-DARDUINO_USB_CDC_ON_BOOT=1    # Enable serial on boot
-L$PROJECT_DIR/lib/aquestalk-esp32_s/src/esp32s3/  # Library path (ESP32-S3, not esp32!)
-laquestalk_s                  # Link static library
```

### Serial Monitor
- Baud rate: 115200
- Encoding: UTF-8 (for Japanese text)

## Development Workflow (Day 1) - ✅ COMPLETED

### Critical Configuration Requirements

**MUST enable ATOMIC Echo Base BEFORE M5.begin():**
```cpp
auto cfg = M5.config();
cfg.external_speaker.atomic_echo = true;  // CRITICAL - without this, no sound!
M5.begin(cfg);
```

**MUST use latest M5Unified:**
- Older versions (e.g., 0.1.17) don't have `atomic_echo` field
- Remove version pinning in platformio.ini: `m5stack/M5Unified` (not `@ 0.1.17`)

**MUST add M5Atomic-EchoBase library:**
```ini
lib_deps =
    m5stack/M5Unified
    m5stack/M5Atomic-EchoBase  # Required for ATOMIC Echo Base support
```

### Verified Implementation Steps

### Step 1: M5Speaker Basic Test ✅
```cpp
M5.Speaker.setVolume(128);
M5.Speaker.tone(440, 1000);  // 440Hz beep for 1 second
delay(1100);
```
**Result**: Clear beep sound confirmed

### Step 2: AquesTalk Initialization ✅
```cpp
int iret = TTS.createK();  // Uses AquesTalkTTS wrapper
```
**Result**: Returns 0 (success)

### Step 3: Speech Synthesis & Playback ✅
```cpp
int result = TTS.playK("ko'nnichiwa", 100);  // Roman phonetic symbols
```
**Result**: Speech clearly audible, 3/3 success rate

### Success Criteria
- ✅ Minimum: "こんにちは" heard once - **ACHIEVED**
- ✅ Ideal: 3 consecutive successful playbacks, good quality - **ACHIEVED**

### Key Findings
1. **Frame-based API**: AquesTalk uses `CAqTkPicoF_SyntheFrame()`, not all-at-once synthesis
2. **Work buffer**: Requires 100 uint32_t units for TTS, 20KB for Kanji2Roman
3. **Kanji support**: ✅ Successfully implemented with embedded dictionary (1.97MB)
4. **Dictionary access**: Memory-mapped approach (not file I/O)
   - `aqdic_open()` returns dictionary base address (size_t)
   - `aqdic_read(pos, size, buf)` where pos = actual memory address
5. **Sample rate**: 8kHz for AquesTalk output

## AquesTalk Wrapper Implementation

### AquesTalkTTS Class (include/AquesTalkTTS.h, src/AquesTalkTTS.cpp)

A wrapper class to simplify AquesTalk-ESP32 frame-based API usage:

**Key Methods:**
- `int createK()`: Initialize TTS engine with Kanji2Roman support
- `int playK(const char* text, int speed)`: Synthesize and play text (auto-converts Kanji/Hiragana to phonetics)
- `void releaseK()`: Clean up TTS engine

**Kanji Dictionary Integration:**
- Dictionary data: `lib/aquestalk-esp32_s/src/aqdic_m_l.h` (1,969,776 bytes)
- Memory-mapped access functions in [AquesTalkTTS.cpp:16-35](src/AquesTalkTTS.cpp#L16-L35)
- Critical implementation detail: `aqdic_read(pos, ...)` where `pos` is a memory address, not an offset

**Implementation Details:**
```cpp
// Frame-based synthesis with accumulation
uint32_t workbuf[LEN_FRAME];  // 100 uint32_t work buffer
int16_t frameBuffer[LEN_FRAME];  // 160 samples per frame
int16_t audioBuffer[16000];  // ~2 seconds max at 8kHz

// Synthesis loop
while (true) {
  uint16_t frameLen = 0;
  uint8_t result = CAqTkPicoF_SyntheFrame(frameBuffer, &frameLen);
  if (result == 1) break;  // End of data
  memcpy(&audioBuffer[totalSamples], frameBuffer, frameLen * sizeof(int16_t));
  totalSamples += frameLen;
}

// Playback at 8kHz mono
M5.Speaker.playRaw(audioBuffer, totalSamples, 8000, false, 1, 0);
```

**Usage Example:**
```cpp
TTS.createK();

// Both Roman phonetics and Japanese text work!
TTS.playK("ko'nnichiwa", 100);        // Roman phonetic symbols
TTS.playK("こんにちは", 100);           // Hiragana (auto-converted)
TTS.playK("買い物リスト", 100);         // Kanji/Hiragana mix (auto-converted)
TTS.playK("牛乳を追加しました", 100);    // Full Japanese sentence

TTS.releaseK();
```

## Future Implementation (After Day 1)

Once TTS verified, next phases:
- WiFi connectivity
- Audio recording (M5.Mic)
- Backend API integration (STT/LLM)
- Full shopping list features

See `PROJECT_SPEC.md` and `TODO.md` for complete roadmap.

## Debugging Tips

### Common Issues
1. **No sound**:
   - ✅ **SOLVED**: Must set `cfg.external_speaker.atomic_echo = true` BEFORE M5.begin()
   - Check ATOMIC Echo Base physical connection
   - Verify latest M5Unified and M5Atomic-EchoBase libraries installed
2. **Garbled audio**: Verify sample rate (8000Hz for AquesTalk), check PCM format
3. **Build errors**:
   - Ensure AquesTalk library in `lib/aquestalk-esp32_s/src/esp32s3/` (not `esp32/`)
   - Use `$PROJECT_DIR` macro in build flags for absolute path
4. **Linker errors** (undefined reference to CAqTkPicoF_*):
   - Verify using ESP32-S3 library variant (`esp32s3/libaquestalk_s.a`)
   - Check build flags include `-L$PROJECT_DIR/lib/aquestalk-esp32_s/src/esp32s3/`
5. **Memory errors**: Enable PSRAM with `-DBOARD_HAS_PSRAM` flag
6. **No serial output**: Add USB CDC flags (`-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`)
7. **Kanji conversion fails** (CAqK2R_Create error 200 or crash):
   - ✅ **SOLVED**: Dictionary access functions must use `size_t` return type
   - `aqdic_open()` must return dictionary base address, not a handle number
   - `aqdic_read(size_t pos, ...)` where `pos` is memory address, not offset
   - Incorrect implementation causes Guru Meditation Error (StoreProhibited)
   - See [AquesTalkTTS.cpp:16-35](src/AquesTalkTTS.cpp#L16-L35) for correct implementation

### Serial Output
Monitor serial for debug messages:
```bash
pio device monitor --baud 115200
```

## References

- [AquesTalk ESP32 Implementation Guide](https://zenn.dev/aoya_uta/articles/44faca65380004)
- [M5Unified Documentation](https://github.com/m5stack/M5Unified)
- [PlatformIO Docs](https://docs.platformio.org/)
