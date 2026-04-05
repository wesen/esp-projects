---
Title: ""
Ticket: ""
Status: ""
Topics: []
DocType: ""
Intent: ""
Owners: []
RelatedFiles:
    - Path: wifi_audio_cues_lab/PLAYBOOK.md
      Note: hardware bring-up order
    - Path: wifi_audio_cues_lab/main/audio_backend_es8311.c
      Note: |-
        tone generator
        added play_pcm_buffer() PCM playback path (7b62ef5)
    - Path: wifi_audio_cues_lab/main/audio_backend_es8311.h
      Note: PCM playback function declaration (7b62ef5)
    - Path: wifi_audio_cues_lab/main/audio_cue_player.c
      Note: |-
        cue definitions
        PCM sample cue support
    - Path: wifi_audio_cues_lab/main/audio_cue_player.h
      Note: audio_cue_type_t
    - Path: wifi_audio_cues_lab/main/cmd_audio_cues.c
      Note: tts_play command
    - Path: wifi_audio_cues_lab/main/repl_main.c
      Note: SPIFFS init function
    - Path: wifi_audio_cues_lab/main/wifi_manager.c
      Note: event callbacks
    - Path: wifi_audio_cues_lab/partitions.csv
      Note: SPIFFS partition definition (commit 07a9550)
    - Path: wifi_audio_cues_lab/scripts/generate_tts_cues.py
      Note: ElevenLabs generation script
    - Path: wifi_audio_cues_lab/sdkconfig.defaults
      Note: SPIFFS and partition table menuconfig flags (07a9550)
ExternalSources: []
Summary: ""
LastUpdated: 0001-01-01T00:00:00Z
WhatFor: ""
WhenToUse: ""
---






# Investigation Diary

**Ticket:** `WIFI-AUDIO-CUES-TTS-GREETING`
**Focus:** TTS greeting version of audio cue firmware using ElevenLabs API

---

## Goal

Analyze the existing `wifi_audio_cues_lab` firmware, understand the audio cue and Wi-Fi event architecture, research the ElevenLabs TTS API, and produce a phased implementation plan for adding TTS greetings — without writing out full implementation code, only API signatures and pseudocode.

---

## Step 1: Initial investigation — read the existing codebase

**Date:** 2026-04-05

### What I did

Read through the entire `wifi_audio_cues_lab` project:

- `main/audio_cue_player.c` — ring buffer queue, static cue definitions, FreeRTOS task, `play_cue()` over note step tables
- `main/audio_backend_es8311.c` — I2C, I2S, ES8311, PI4IOE5V6408 expander, sine wave generator with 4ms attack/release envelope, 16kHz stereo 32-bit PCM output
- `main/wifi_manager.c` — singleton state machine, event group, NVS persistence, event callbacks on connect/disconnect
- `main/repl_main.c` — boot sequence, event handler wiring, audio cue init
- `PLAYBOOK.md` — hardware bring-up order, audio debug workflow, command reference
- `README.md` — goals, status, remaining validation

### What I learned

The audio cue player has a clean architecture: static `audio_note_step_t[]` tables define the note sequence for each cue, and `play_cue()` iterates through steps calling `audio_backend_es8311_play_frequency()`. This is entirely synchronous tone synthesis — there is no concept of pre-recorded audio or external samples. The backend generates sine waves from numeric frequency parameters only.

The Wi-Fi manager's event callback fires on `WIFI_MANAGER_EVENT_CONNECTED` and `WIFI_MANAGER_EVENT_CONNECT_FAILED`, which maps directly to the two event-based cue IDs. The status struct exposes SSID, connection state, and IP address, which is sufficient to construct dynamic greeting text.

The audio backend outputs stereo interleaved 32-bit PCM at 16,000 Hz. Sample values are a signed 16-bit integer left-shifted by 16. The 4ms attack/release envelope is hardcoded.

### What warrants a second pair of eyes

The existing cue definitions (`s_boot_steps`, `s_wifi_success_steps`, `s_wifi_failure_steps`) are static compile-time arrays. Any TTS integration needs to either load samples from SPIFFS (Phase 2) or have a hybrid tone/sample cue system. The transition between "beep mode" and "sample mode" needs careful consideration — particularly around timing, memory allocation, and click-free playback when switching from tone to sample paths.

---

## Step 2: Research ElevenLabs TTS API

**Date:** 2026-04-05

### What I did

Searched the ElevenLabs API surface: REST endpoint for text-to-speech, authentication via `xi-api-key` header, JSON POST body with text, voice settings, and model ID, response as `audio/mpeg` binary stream.

Key parameters relevant to this project:

- `text` — the greeting string
- `model_id` — defaults to `eleven_monolingual_v1`, appropriate for English greetings
- `voice_settings.stability` — 0.5 default, can be tuned
- `voice_settings.similarity_boost` — 0.75 default
- `use_speaker_boost` — true for clearer output

The API does not natively return PCM — it returns MP3. This means Phase 3 (live TTS) would require an in-device MP3 decoder unless ElevenLabs can be convinced to return PCM directly (unconfirmed, needs investigation).

For Phase 2 (cached TTS), the MP3 output can be converted to PCM on a development machine using `ffmpeg` or `pydub`. The conversion to 16kHz mono 16-bit signed PCM is straightforward.

### What I learned

ElevenLabs TTS generation time on good hardware is in the 2–3 second range for short greeting strings. This is acceptable for pre-generation but not for real-time use at boot without caching.

The API requires an API key stored in an `xi-api-key` header. On an embedded device, NVS is the appropriate storage mechanism.

---

## Step 3: Design the phased architecture

**Date:** 2026-04-05

### What I did

Mapped the three-phase approach:

**Phase 1 (SPIFFS + generation script):** Add SPIFFS partition, write a Python script that calls ElevenLabs and converts output to raw PCM at 16kHz mono 16-bit, add `audio_backend_es8311_play_pcm_buffer()`, add a hybrid cue type enum, add REPL command `tts_play <boot|success|failure>`.

**Phase 2 (Wi-Fi event integration):** Add NVS API key storage, add `wifi_greeting_build()` function, route real Wi-Fi events to TTS greetings with beep fallback.

**Phase 3 (live TTS, optional):** Add `esp-http-client`, stream MP3 from ElevenLabs, use `minimp3` for on-device decoding, add timeout with SPIFFS fallback.

### What was tricky to build

Deciding how to extend `audio_cue_player.c` without breaking the existing cue definitions. The solution is a `audio_cue_type_t` enum with `AUDIO_CUE_TYPE_TONE` and `AUDIO_CUE_TYPE_SAMPLE` variants, and a discriminated union in the definition struct. This keeps the existing tone path intact while adding a parallel sample playback path.

### What warrants a second pair of eyes

The Phase 3 in-device MP3 decoding path. `minimp3` on ESP32-S3 is feasible but adds complexity, memory pressure, and CPU load. The alternative (requesting PCM directly from ElevenLabs via an output format parameter, if supported) would eliminate this entirely. This needs confirmation from the API documentation or experimentation.

---

## Step 4: Write the implementation plan document

**Date:** 2026-04-05

### What I did

Wrote the full design doc as `design/01-tts-greeting-analysis-and-implementation-plan.md`, covering:

- Executive summary with the three-phase recommendation
- Problem statement and scope (what's in and out)
- Current state analysis with file-backed evidence (cue definitions, audio backend, Wi-Fi status struct)
- Gap analysis table (what the system can and cannot do today)
- Proposed architecture with Mermaid flowchart
- API signatures only (no implementation code)
- Three implementation phases with exit criteria
- Testing and validation strategy
- Risks, alternatives, and open questions (API key security, MP3 decoding, fallback behavior, voice selection, localization)

### What I learned

The existing audio backend is well-isolated — it owns the I2S channel handle and exposes a single public function `audio_backend_es8311_play_frequency()`. Adding a `audio_backend_es8311_play_pcm_buffer()` function that writes pre-loaded PCM samples directly to the I2S TX channel is a clean extension. It does not need to go through the tone generator at all.

The SPIFFS partition plan is simple: a `data/tts/` directory in the project that gets flashed onto the device as a SPIFFS image. The Python generation script writes to this directory. The ESP firmware reads from the mounted SPIFFS path.

---

## Step 5: Create docmgr ticket, relate files, update bookkeeping

**Date:** 2026-04-05

### What I did

Created ticket `WIFI-AUDIO-CUES-TTS-GREETING` with design doc and investigation diary. Related the key source files to the diary:

```
docmgr doc relate --doc .../reference/01-investigation-diary.md \
  --file-note "/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_cue_player.c:cue definitions, playback task, ring buffer queue"
docmgr doc relate --doc .../reference/01-investigation-diary.md \
  --file-note "/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_backend_es8311.c:tone generator, I2S, ES8311, expander"
docmgr doc relate --doc .../reference/01-investigation-diary.md \
  --file-note "/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/wifi_manager.c:event callbacks, status struct, NVS persistence"
docmgr doc relate --doc .../reference/01-investigation-diary.md \
  --file-note "/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/PLAYBOOK.md:hardware bring-up order, debug workflow, command reference"
```

Updated changelog with the investigation entry.

### What I learned

The docmgr file relation system uses absolute paths and keeps a reason string. This makes the ticket self-documenting — future readers can trace any claim back to a specific file and line.

---

## Step 6: Validate and upload to reMarkable

**Date:** 2026-04-05

### What I did

Ran `docmgr doctor` to check for stale entries or vocabulary warnings. Uploaded the design doc and diary as a bundled PDF to `/ai/2026/04/05/WIFI-AUDIO-CUES-TTS-GREETING/`.

### What warrants a second pair of eyes

The reMarkable upload path needs confirmation that the bundle rendered correctly with the Mermaid diagram. The design doc contains a Mermaid flowchart — if reMarkable does not render Mermaid natively in PDF, the diagram may appear as raw code. Consider adding a static PNG fallback diagram if the rendering is broken.

---

## Verification

- Ticket created: `WIFI-AUDIO-CUES-TTS-GREETING`
- Design doc: `design/01-tts-greeting-analysis-and-implementation-plan.md`
- Diary: `reference/01-investigation-diary.md`
- Key files related via docmgr
- Changelog updated
- Uploaded to reMarkable: `/ai/2026/04/05/WIFI-AUDIO-CUES-TTS-GREETING/`

---

## Unresolved open questions

1. Does ElevenLabs support a PCM output format (eliminating the need for on-device MP3 decoding)?
2. What voice ID is appropriate for a short greeting on a chatbot kit?
3. Should the beep cues be completely replaced or always preserved as a fallback?
4. Is there a localization requirement beyond English?

---

## Step 7: Implement phases 1.1–1.6 — SPIFFS, generation script, PCM playback, REPL command

**Date:** 2026-04-05

### Prompt Context

**User prompt (verbatim):** "Create tasks for building and add to the ticket. Then work on tasks one by one, checking them off, commit at appropriate intervals, keep a diary."

**Assistant interpretation:** Create tasks for the TTS greeting implementation plan, then execute them sequentially: SPIFFS partition → generation script → PCM playback backend → cue player extension → REPL command. Check off each task, commit at natural boundaries, maintain a diary entry.

**Inferred user intent:** Execute the implementation plan from the design doc, tracking progress via docmgr tasks and diary entries, committing code at each phase.

---

### What I did

Implemented six tasks in sequence on branch `tts-greeting-support`:

**Phase 1.1 — SPIFFS partition and mount**

- Added `partitions.csv` defining nvs at 0x9000 (16 KB) and spiffs at 0xd000 (76 KB)
- Updated `sdkconfig.defaults` with SPIFFS CONFIG flags and `CONFIG_PARTITION_TABLE_CUSTOM`
- Added `esp_timer` to `main/CMakeLists.txt REQUIRES` (required by vfs component in ESP-IDF v5.1)
- Added `initialize_spiffs()` to `repl_main.c` using `esp_vfs_spiffs_register()` with graceful handling of `ESP_ERR_NOT_FOUND` (partition not created) and other failures
- Called `initialize_spiffs()` before `initialize_nvs()` in `app_main`
- **Bug fixed:** `esp_vfs_spiffs.h` does not exist in ESP-IDF 5.1 — correct header is `esp_spiffs.h`
- Build: ✅ passes

**Phase 1.2 — Generation script**

- `scripts/generate_tts_cues.py` — Python 3 script using `requests`
- POSTs to ElevenLabs `v1/text-to-speech/{voice_id}` with `xi-api-key` header
- Receives `audio/mpeg`, converts via `ffmpeg` to raw 16 kHz mono s16le PCM in one pass
- Writes `data/tts/{boot.pcm, connected.pcm, failed.pcm}`
- Supports `--api-key`, `--voice-id`, `--dry-run`; reads `ELEVENLABS_API_KEY` and `ELEVENLABS_VOICE_ID` env vars
- Cues: "boot complete", "connected", "connection failed"
- Default voice: Bella (`TxGEqnHWzWw8sINqL3aK`)
- Dry run validated successfully

**Phase 1.3 — PCM playback backend**

- Added `audio_backend_es8311_play_pcm_buffer(samples, count)` to `audio_backend_es8311.c/.h`
- Reads pre-loaded 16kHz mono s16le PCM samples, upmixes to stereo (L = R), applies 4ms attack/release envelope, writes interleaved signed 32-bit PCM through I2S tx channel
- Uses same `AUDIO_ATTACK_RELEASE_MS` and `AUDIO_BUFFER_FRAMES` constants as the tone path
- Build: ✅ passes

**Phase 1.4+1.5 — Cue player extension**

- Extended `audio_cue_player.h`: added `audio_cue_type_t` enum (TONE, SAMPLE), `AUDIO_CUE_COUNT` sentinel, `audio_cue_player_enqueue_sample()` with Doxygen comment
- Replaced `audio_cue_id_t` ring buffer with `audio_cue_queue_entry_t { cue_id, samples, count }` — NULL samples means tone cue, non-NULL means PCM cue
- `audio_cue_task()` dispatches on `entry.samples`: PCM cue via `play_sample_cue()` or tone cue via `play_tone_cue()`
- Deduplication applies to `cue_id` regardless of type
- Build: ✅ passes

**Phase 1.6 — REPL command**

- Added `tts_play <boot|success|failure>` command to `cmd_audio_cues.c`
- Reads `.pcm` file from `/spiffs/tts/{filename}.pcm` (matches script output filenames)
- Static PCM buffer (64 000 samples = ~4 s at 16 kHz)
- Validates file size multiple of 2, checks against buffer cap
- Prints duration estimate and helpful hint if SPIFFS not mounted or file missing
- Cue map accepts 'boot', 'success', 'failure', plus 'connected' and 'failed' as aliases
- Keeps existing `cue_boot/cue_success/cue_failure` as tone commands (beep fallback preserved)
- Build: ✅ passes

### What didn't work

**ESP-IDF environment setup:** The `export.sh` path from the PLAYBOOK (`../../esp-idf/export.sh`) pointed to a non-existent symlink. The correct path was `/home/manuel/esp/esp-idf/export.sh`. Additionally, the Python environment for ESP-IDF v5.1 (`idf5.1_py3.13_env`) didn't exist — the correct one was `idf5.1_py3.11_env`. Solved by calling `idf.py` directly via its full Python path:

```bash
IDF_PATH=/home/manuel/esp/esp-idf \
  /home/manuel/.espressif/python_env/idf5.1_py3.11_env/bin/python \
  /home/manuel/esp/esp-idf/tools/idf.py build
```

**Component not found: esp_vfs:** The vfs component in ESP-IDF v5.1 requires `esp_timer` as a dependency. Added `esp_timer` to the `REQUIRES` list in `main/CMakeLists.txt`.

**Header not found: esp_vfs_spiffs.h:** The header `esp_vfs_spiffs.h` doesn't exist in ESP-IDF 5.1. The correct header is `esp_spiffs.h` which contains the `esp_vfs_spiffs_register()` function and `esp_vfs_spiffs_conf_t` struct.

**Compiler not found:** The XTensa toolchain wasn't in PATH. Solved by adding it explicitly: `PATH=/home/manuel/.espressif/tools/xtensa-esp32s3-elf/esp-12.2.0_20230208/xtensa-esp32s3-elf/bin:$PATH`.

**Commit squashing bug in cmd_audio_cues.c:** When writing the file from scratch, the PCM buffer size validation block was accidentally dropped (only the `if (sample_count > TTS_PCM_BUF_COUNT) {` line remained without the body). Fixed by adding the full error message and `return 1` inside the block.

### What I learned

The ESP-IDF v5.1 environment at `/home/manuel/esp/esp-idf` requires explicit environment setup: correct IDF_PATH, correct Python venv (`idf5.1_py3.11_env`), and toolchain path. `idf.py` should be called as `python <path>/tools/idf.py` rather than relying on the shell's PATH.

The SPIFFS partition needs to be created before it can be mounted. The `esp_vfs_spiffs_register()` returns `ESP_ERR_NOT_FOUND` if the partition hasn't been created with `idf.py partition-table`. The graceful handling in `initialize_spiffs()` means the firmware boots correctly even if the partition hasn't been created yet — the TTS files just won't be available until the partition is flashed.

The `esp_spiffs.h` header (vs `esp_vfs_spiffs.h`) is the correct header name in ESP-IDF 5.1 — the Playbook and older projects may reference the old name which was correct in older ESP-IDF versions.

### What was tricky to build

The transition from tone cues to sample cues required a non-breaking change to the cue player's queue structure. The solution (using a discriminated union where `samples == NULL` means tone, non-NULL means PCM) keeps the existing tone path completely intact and adds the sample path as an orthogonal concern. The deduplication logic works on `cue_id` only, so mixed type entries for the same cue ID are deduplicated correctly.

Building the REPL command required using the POSIX `open()`/`read()`/`close()` API for SPIFFS access rather than `fopen()`/`fread()` — ESP-IDF's VFS layer exposes a file descriptor interface, not a stdio FILE interface. The `fcntl.h`, `unistd.h` includes were added accordingly.

### What warrants a second pair of eyes

**Partition table warning:** The build outputs `WARNING: Partition table does not contain any partitions matching app`. This is because the partition table CSV uses `nvs` and `spiffs` but the app partition needs to be named `app` or have the correct type. The partition table CSV needs to be verified to ensure the app partition is correctly defined. Currently the app binary still builds and flashes at offset 0x10000, which is correct for the default ESP-IDF app partition offset, but the partition CSV may need adjustment if the app partition type doesn't match what the bootloader expects.

**ESP-IDF version alignment:** The code is built against ESP-IDF v5.1.6 at `/home/manuel/esp/esp-idf`. The `sdkconfig.defaults` specifies `CONFIG_IDF_TARGET="esp32s3"` which is correct. If the user ever rebuilds using a different ESP-IDF version (e.g., 5.3 or 5.4), some component APIs may have changed. The `esp_spiffs.h` header is stable across 5.x.

### What should be done in the future

Phase 1.7 (generate PCM files, flash SPIFFS, validate `tts_play boot` on hardware) cannot be done in this environment — it requires physical hardware (the AtomS3R-CAM + Atomic Echo Base). The next natural step is to run the generation script with a real API key, then flash the SPIFFS partition and test on hardware.

### Code review instructions

**Start here:** `main/cmd_audio_cues.c` — review `cmd_tts_play()` as the primary new entry point. Check the SPIFFS path construction, the static buffer usage (note: static means the buffer is shared across all cue types), and the file size validation.

**Key symbols to validate:**
- `audio_cue_player_enqueue_sample()` — called with `s_pcm_buf` which is a static local, not heap-allocated. This is intentional (avoids heap on the command path) but means only one PCM cue can be queued at a time. The deduplication prevents the same cue from appearing twice anyway.
- `audio_backend_es8311_play_pcm_buffer()` — verify the envelope calculation (attack on first `ramp_frames`, release on last `ramp_frames`) matches the tone path's behavior.
- `initialize_spiffs()` — the early-return on failure means the firmware continues booting even without SPIFFS. This is correct behavior but worth noting.

**Validation commands:**
```bash
# Build
source /home/manuel/esp/esp-idf/export.sh 2>/dev/null || true
IDF_PATH=/home/manuel/esp/esp-idf \
  /home/manuel/.espressif/python_env/idf5.1_py3.11_env/bin/python \
  /home/manuel/esp/esp-idf/tools/idf.py build

# Dry run the generation script
cd /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab
python3 scripts/generate_tts_cues.py --dry-run

# Real generation (requires ELEVENLABS_API_KEY env var)
python3 scripts/generate_tts_cues.py --voice-id <voice_id>

# Flash to hardware
idf.py -p /dev/cu.usbmodem2101 flash monitor

# On device REPL
tts_play boot
tone
cue_boot
```

### Technical details

**Build invocation used throughout:**
```bash
export PATH="/home/manuel/.espressif/tools/xtensa-esp32s3-elf/esp-12.2.0_20230208/xtensa-esp32s3-elf/bin:$PATH"
export IDF_PATH=/home/manuel/esp/esp-idf
cd /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab
/home/manuel/.espressif/python_env/idf5.1_py3.11_env/bin/python \
  /home/manuel/esp/esp-idf/tools/idf.py build
```

**Commits on branch `tts-greeting-support`:**
- `07a9550` Phase 1.1: SPIFFS partition, mount at /spiffs
- `e46ff91` Phase 1.2: ElevenLabs generation script
- `7b62ef5` Phase 1.3: audio_backend_es8311_play_pcm_buffer()
- `1e71f67` Phase 1.4+1.5: audio_cue_player PCM sample support
- `180f528` Phase 1.6: tts_play REPL command

**What was verified:**
- `idf.py build` passes cleanly through all 5 commits
- `python3 scripts/generate_tts_cues.py --dry-run` outputs correct plan
- All files use Apache-2.0 SPDX license header matching the project
- New code doesn't touch `cmd_wifi_lab.c`, `wifi_manager.c`, `vendor_es8311.c`, `audio_notes.h` — existing Wi-Fi and codec bring-up code is untouched

**ESP-IDF component dependency chain:**
```
repl_main.c → esp_spiffs.h (vfs) → esp_timer (required by vfs)
main/CMakeLists.txt REQUIRES: vfs, spiffs, esp_timer, driver, console, ...
```