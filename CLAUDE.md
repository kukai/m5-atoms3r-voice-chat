# CLAUDE.md

This file provides guidance to Claude Code when working with this M5Stack AtomS3R shopping list voice agent project.

## Project Overview

Shopping list voice agent for M5Stack AtomS3R with ATOMIC Echo Base. Currently in Day 1 phase: testing AquesTalk-ESP32 TTS functionality.

## Current Development Phase

**Day 1: AquesTalk-ESP32 TTS Verification**
- Priority: Confirm AquesTalk-ESP32 works on AtomS3R
- Test steps: M5Speaker → AquesTalk init → synthesis → playback
- Success criteria: "こんにちは" audible 3 times consecutively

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
- Key functions:
  - `CAqTkPicoF_Init()`: Initialize TTS engine
  - `CAqTkPicoF_SyntheDa(text, speed, &size)`: Synthesize speech
  - `CAqTkPicoF_FreeWave(wav)`: Free allocated memory

**M5Unified Integration**:
- `M5.begin()`: Hardware initialization
- `M5.Speaker.begin()`: Speaker setup
- `M5.Speaker.tone(freq, duration)`: Test beep
- `M5.Speaker.playRaw(pcm, samples, rate, stereo, repeat, channel)`: Play PCM audio

### File Structure

```
m5-atoms3r-shopping-list/
├── src/
│   └── main.cpp              # Day 1 TTS test code
├── lib/
│   └── aquestalk-esp32_s/    # AquesTalk library (not in repo)
├── include/                   # Header files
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
- `m5stack/M5Unified @ 0.1.17`: Hardware abstraction

### External Libraries
- AquesTalk ESP32-S3: Commercial TTS library (evaluation version available)
  - Download: https://www.a-quest.com/products/aquestalk_esp32.html
  - Place in: `lib/aquestalk-esp32_s/`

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
-Llib/aquestalk-esp32_s/src/esp32/  # Library path
-laquestalk_s                  # Link static library
```

### Serial Monitor
- Baud rate: 115200
- Encoding: UTF-8 (for Japanese text)

## Development Workflow (Day 1)

### Step 1: M5Speaker Basic Test
```cpp
M5.Speaker.begin();
M5.Speaker.tone(440, 1000);  // 440Hz beep for 1 second
```
**Expected**: Clear beep sound, no noise

### Step 2: AquesTalk Initialization
```cpp
int iret = CAqTkPicoF_Init();
```
**Expected**: `iret == 0` (success)

### Step 3: Speech Synthesis
```cpp
int size;
uint8_t *wav = CAqTkPicoF_SyntheDa("こんにちは", 100, &size);
```
**Expected**: `wav != NULL`, `size > 0` (few KB)

### Step 4: Playback
```cpp
uint8_t *pcm = wav + 44;  // Skip WAV header
int pcm_size = size - 44;
M5.Speaker.playRaw((int16_t*)pcm, pcm_size/2, 8000, false, 1, 0);
```
**Expected**: "こんにちは" audible clearly

### Success Criteria
- ✅ Minimum: "こんにちは" heard once
- ✅ Ideal: 3 consecutive successful playbacks, good quality, <500ms latency

### Failure Scenarios
If AquesTalk-ESP32 doesn't work:
1. Check library installation path
2. Verify ESP32-S3 static library used (not ESP32 original)
3. Check memory allocation (PSRAM enabled)
4. If persistent failure → switch to backend TTS (Google/OpenAI)

## Future Implementation (After Day 1)

Once TTS verified, next phases:
- WiFi connectivity
- Audio recording (M5.Mic)
- Backend API integration (STT/LLM)
- Full shopping list features

See `PROJECT_SPEC.md` and `TODO.md` for complete roadmap.

## Debugging Tips

### Common Issues
1. **No sound**: Check ATOMIC Echo Base connection, verify M5.Speaker.begin()
2. **Garbled audio**: Verify sample rate (8000Hz for AquesTalk), check PCM format
3. **Build errors**: Ensure AquesTalk library in correct path, check build flags
4. **Memory errors**: Enable PSRAM, increase buffer sizes

### Serial Output
Monitor serial for debug messages:
```bash
pio device monitor --baud 115200
```

## References

- [AquesTalk ESP32 Implementation Guide](https://zenn.dev/aoya_uta/articles/44faca65380004)
- [M5Unified Documentation](https://github.com/m5stack/M5Unified)
- [PlatformIO Docs](https://docs.platformio.org/)
