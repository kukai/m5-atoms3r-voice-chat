# CLAUDE.md

This file provides guidance to Claude Code when working with this M5Stack AtomS3R shopping list voice agent project.

## Project Overview

**M5Stack AtomS3R AI Talk Device** - A standalone voice interaction device using on-device TTS and cloud STT.

**Current Status: Phase 1B+ - Optimized Streaming Conversation Device**
- Complete conversation loop: Recording (VAD) → Deepgram STT → GPT-4o-mini Streaming → AquesTalk TTS
- On-device implementation (no backend server required)
- Production-ready AI talk device with streaming optimization
- Base platform for future AI agent extensions

## Current Development Phase

**Phase 1B+: Deepgram WebSocket STT + VAD - ✅ COMPLETED (2026-01-02)**
- ✅ VAD (Voice Activity Detection) implementation
- ✅ Non-blocking recording (10ms chunks)
- ✅ Recording duration extended (5s → 10s max, auto-stop with VAD)
- ✅ DeepgramAPIClient implementation (WebSocket STT)
- ✅ ArduinoWebsockets library patch applied
- ✅ Build successful (Flash: 80.1%, RAM: 15.2%)
- ✅ Device testing successful
- **Test Results**:
  - Recording: ~10 seconds (VAD auto-stop after 2s silence)
  - STT: 12.8 seconds (28% faster than Whisper)
  - Recognition accuracy: 98-100% confidence (Deepgram Nova-2)
  - Chat first token: 2.0 seconds
  - **Time to first speech: 15.7 seconds** (37% faster than Phase 1A+)
  - Streaming completion: 19.1 seconds
  - Cost: ~$0.0007/interaction (~0.1円)
- Architecture: ATOM S3R → Deepgram WebSocket → GPT-4o-mini Streaming → Local TTS playback

**Phase 1B: Chat Streaming Optimization - ✅ COMPLETED (2026-01-01)**
- ✅ OpenAI Streaming API integration (SSE)
- ✅ Incremental TTS playback (sentence-by-sentence)
- ✅ Response speed improvement (25s → ~13s)
- Architecture: ATOM S3R → Whisper API → GPT-4o-mini Streaming → Local TTS playback

**Phase 1A+: Complete AI Conversation Device - ✅ COMPLETED (2024-12-22)**
- ✅ WiFi connectivity
- ✅ Audio recording (M5EchoBase, 16kHz mono)
- ✅ AquesTalk TTS (Japanese text support)
- ✅ WhisperAPIClient implementation (STT)
- ✅ ChatAPIClient implementation (GPT-4o-mini)
- ✅ Build successful (Flash: 79.3%, RAM: 15.1%)
- ✅ Device testing successful
- **Test Results**:
  - Audio recognition: ✅ "こんにちは。元気ですか？" correctly recognized
  - AI response: ✅ "こんにちは！私は元気です。あなたはいかがですか？" natural conversation
  - Latency: ~25 seconds (Whisper 17.9s + GPT-4o-mini 2.7s + TTS)
  - Cost: ~$0.0007/interaction (~0.1円)
- Architecture: ATOM S3R → Whisper API → GPT-4o-mini → Local TTS playback

**Completed: Phase 1A - Direct Whisper API Integration**
- Echo mode implementation (STT → TTS playback)
- Verified Whisper API integration

**Completed: Day 1 - AquesTalk-ESP32 TTS Verification**
- Successfully verified AquesTalk-ESP32 on AtomS3R with full Japanese text support
- Test results: 3/3 successful runs (100% success rate)
- Features: Roman phonetic mode + Kanji/Hiragana direct input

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

### Current Implementation (Phase 1B+)

**Purpose**: Standalone AI conversation device with streaming optimization and VAD

**Application Flow** (`src/main.cpp`):
1. M5Unified + M5EchoBase initialization
2. WiFi connection
3. DeepgramAPIClient configuration (Deepgram API key)
4. ChatAPIClient configuration (OpenAI API key, system prompt, streaming enabled)
5. AquesTalk TTS initialization
6. VAD initialization (RMS threshold: 150, silence: 2000ms)
7. Main loop:
   - IDLE: Wait for button press
   - RECORDING: Capture audio (max 10 seconds, auto-stop with VAD)
     - Non-blocking 10ms chunk processing
     - VAD monitors RMS and silence duration
   - PROCESSING:
     - Send PCM to Deepgram WebSocket, get streaming transcription
     - Concatenate multiple final results
     - Send transcription to GPT-4o-mini Streaming API
   - SPEAKING: Use AquesTalk to speak back AI response (sentence-by-sentence)
     - Incremental TTS playback as tokens arrive
   - ERROR: Handle failures with retry logic

### Key Components

**WhisperAPIClient** (Phase 1A):
- Location: `src/WhisperAPIClient.cpp`, `include/WhisperAPIClient.h`
- **Purpose**: Direct OpenAI Whisper API integration for speech-to-text
- **API**: https://api.openai.com/v1/audio/transcriptions
- **Authentication**: Bearer token (OpenAI API key)
- **Request format**: multipart/form-data
  - `model`: "whisper-1"
  - `file`: WAV audio data (16kHz, mono)
- **Response format**: JSON with `text` field
- **Key methods**:
  - `transcribe(audioData)`: Send WAV data, returns WhisperResponse
  - `connectWiFi()`: WiFi connection management
  - `setAPIKey()`: Configure OpenAI API key
- **Security**: Uses WiFiClientSecure with `setInsecure()` (for development)
- **Timeout**: 30 seconds (Whisper API can be slow)
- **Memory**: Multipart body created in PSRAM, cleared after request

**ChatAPIClient** (Phase 1A+):
- Location: `src/ChatAPIClient.cpp`, `include/ChatAPIClient.h`
- **Purpose**: Direct OpenAI GPT-4o-mini API integration for conversation
- **API**: https://api.openai.com/v1/chat/completions
- **Authentication**: Bearer token (OpenAI API key)
- **Model**: gpt-4o-mini (cost-effective, high quality)
- **Request format**: JSON
  - `messages`: Array with system prompt + user message
  - `temperature`: 0.7 (balanced creativity)
  - `max_tokens`: 150 (concise responses)
- **Response format**: JSON with `choices[0].message.content`
- **System Prompt**: "あなたは親しみやすいAIアシスタントです。簡潔で自然な日本語で答えてください。回答は2-3文程度に抑えてください。"
- **Key methods**:
  - `chat(userMessage)`: Send message, returns ChatResponse
  - `setAPIKey()`: Configure OpenAI API key
  - `setSystemPrompt()`: Customize AI behavior
- **Security**: Uses WiFiClientSecure with `setInsecure()` (for development)
- **Timeout**: 30 seconds
- **Cost**: ~$0.0002/interaction (input + output combined)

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
│   ├── main.cpp                # Main application (Phase 1A+)
│   ├── WhisperAPIClient.cpp    # Whisper API client (STT)
│   ├── ChatAPIClient.cpp       # Chat API client (GPT-4o-mini)
│   ├── AquesTalkTTS.cpp        # TTS wrapper implementation
│   ├── AudioRecorder.cpp       # Recording wrapper
│   └── VoiceAPIClient.cpp      # (Legacy, for Phase 1B migration)
├── include/
│   ├── WhisperAPIClient.h      # Whisper API header
│   ├── ChatAPIClient.h         # Chat API header
│   ├── AquesTalkTTS.h          # TTS wrapper header
│   ├── AudioRecorder.h         # Recording wrapper header
│   ├── VoiceAPIClient.h        # (Legacy)
│   ├── config.h                # WiFi/API credentials (NOT in repo)
│   └── config.h.example        # Configuration template
├── lib/
│   └── aquestalk-esp32_s/      # AquesTalk library (not in repo)
├── test/                        # Test files
├── platformio.ini              # PlatformIO config
├── max_app_4MB.csv             # Custom partition table
├── .gitignore
├── README.md                   # User documentation
├── CLAUDE.md                   # This file (dev guidance)
├── PROJECT_SPEC.md             # Full project specification
├── DECISIONS.md                # Technical decisions log
└── TODO.md                     # Development task list
```

## Configuration (Phase 1A+)

### config.h Setup

**CRITICAL**: You must create `include/config.h` before building. This file contains your WiFi credentials and OpenAI API key.

1. Copy the template:
   ```bash
   cp include/config.h.example include/config.h
   ```

2. Edit `include/config.h` and fill in:
   ```cpp
   #define WIFI_SSID "your_wifi_network"
   #define WIFI_PASSWORD "your_wifi_password"
   #define OPENAI_API_KEY "sk-proj-..."  // Get from https://platform.openai.com/api-keys
   ```

3. **IMPORTANT**: `config.h` is in `.gitignore` and will NOT be committed to git

### OpenAI API Key

- Get your API key: https://platform.openai.com/api-keys
- **Whisper API Cost**: $0.006 per minute of audio (~$0.0005 per 5-second recording)
- **GPT-4o-mini Cost**: $0.15/MTok input, $0.60/MTok output (~$0.0002 per interaction)
- **Total Cost**: ~$0.0007 per interaction (~0.1円)
- Models: whisper-1, gpt-4o-mini

## Dependencies

### PlatformIO Libraries
- `m5stack/M5Unified`: Hardware abstraction (**MUST use latest version**)
- `m5stack/M5Atomic-EchoBase`: ATOMIC Echo Base support (**REQUIRED**)
- `bblanchon/ArduinoJson`: JSON parsing (**REQUIRED for Whisper API**)
- Built-in: `WiFi`, `HTTPClient`, `WiFiClientSecure`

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

## Future Implementation (Phase 1B and Beyond)

**Phase 1B: Backend Migration** (Optional)
- Migrate Whisper + Chat API calls to centralized backend
- Add conversation history management
- Multi-user support with DynamoDB

**Phase 2: Agent Features**
- Shopping list management
- Item addition/removal via voice
- Shopping list query and retrieval
- Integration with shopping services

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

---

## Documentation Maintenance Rules

### File Roles and Update Timing

#### README.md
**Purpose**: User-facing project overview, setup guide, and usage instructions
**Update Timing**:
- [ ] When completing a new Phase (update features, performance metrics)
- [ ] When setup procedures change
- [ ] When API key requirements change
**Checklist**:
- [ ] Add ✅ to completed items
- [ ] Update test results section
- [ ] Update latency metrics
- [ ] Update "Last Updated" date

#### CLAUDE.md (this file)
**Purpose**: Development guide for Claude Code
**Update Timing**:
- [ ] When adding new classes/components
- [ ] When development flow changes
- [ ] When Current Development Phase changes
**Checklist**:
- [ ] Update Phase completion status
- [ ] Add new components to Key Components section
- [ ] Update Test Results

#### TODO.md
**Purpose**: Task management and progress tracking
**Update Timing**:
- [ ] When starting a new Phase (add new section)
- [ ] When completing a Phase (mark complete, record achievements)
- [ ] When implementing optional features
**Checklist**:
- [ ] Add ✅ completion marks
- [ ] Fill in achievements section
- [ ] Append to update history

#### DECISIONS.md
**Purpose**: Record of technical decisions
**Update Timing**:
- [ ] When making important technical selections
- [ ] When deciding on architecture changes
- [ ] When evaluating trade-offs
**Checklist**:
- [ ] Record decision content, reasons, and alternatives
- [ ] Record outcomes and impacts
- [ ] Append to update history

#### ARCHITECTURE.md
**Purpose**: Current system design and implementation details
**Update Timing**:
- [ ] When completing a Phase (update to latest design)
- [ ] When adding new components
- [ ] When changing system architecture
**Checklist**:
- [ ] Update component descriptions
- [ ] Update performance metrics
- [ ] Update architecture diagram if needed
- [ ] Update "Last Updated" date

#### CHANGELOG.md
**Purpose**: Historical record of changes by Phase
**Update Timing**:
- [ ] When completing a Phase (add new entry)
**Checklist**:
- [ ] Add new Phase section at the top
- [ ] List Added/Changed/Removed items
- [ ] Record performance improvements
- [ ] Record technical insights
- [ ] Update "Last Updated" date

---

## PR Creation Checklist

### Documentation Update Verification
- [ ] README.md: Reflect new features and changes
- [ ] CLAUDE.md: Update Current Development Phase
- [ ] TODO.md: Check completed tasks, record achievements
- [ ] DECISIONS.md: Record technical decisions (if applicable)
- [ ] ARCHITECTURE.md: Update to latest design (if Phase completed)
- [ ] CHANGELOG.md: Add Phase entry (if Phase completed)

### Code Changes Verification
- [ ] Build successful
- [ ] Device testing successful
- [ ] Commit message is appropriate

### PR Creation
- [ ] Title: Concise and specific
- [ ] Body: Changes, test results, performance metrics

---

## Project Documentation Structure

After consolidation, the project has **6 core markdown files**:

1. **README.md** - User-facing documentation (setup, usage)
2. **CLAUDE.md** - Development guide (this file)
3. **TODO.md** - Task management (current work, future plans)
4. **DECISIONS.md** - Decision log (why we chose X over Y)
5. **ARCHITECTURE.md** - Current system design (latest implementation)
6. **CHANGELOG.md** - Historical changes (what changed in each Phase)

All files are kept at project root for visibility and ease of access.

### When to update which file?

**Feature development flow**:
1. Planning → Update **TODO.md** (add tasks)
2. Design decision → Update **DECISIONS.md** (record reasoning)
3. Implementation → Update **CLAUDE.md** (new components)
4. Phase completion → Update **ARCHITECTURE.md** (latest design), **CHANGELOG.md** (history), **README.md** (user-facing)
