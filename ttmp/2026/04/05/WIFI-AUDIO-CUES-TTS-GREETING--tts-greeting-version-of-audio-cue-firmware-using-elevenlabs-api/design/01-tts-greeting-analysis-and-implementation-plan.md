---
title: TTS Greeting Analysis and Implementation Plan
status: active
intent: long-term
topics:
  - audio
  - embedded
  - tts
  - elevenlabs
  - wifi
owners: []
---

# TTS Greeting Analysis and Implementation Plan

**Ticket:** `WIFI-AUDIO-CUES-TTS-GREETING`
**Date:** 2026-04-05
**Repo:** `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab`
**Type:** Design doc

---

## Executive Summary

The current `wifi_audio_cues_lab` firmware plays short synthesized beep cues on boot and Wi-Fi outcomes. This plan explores replacing those beep cues with ElevenLabs-generated text-to-speech (TTS) greetings — for example, "boot successful" or "connected to [SSID]" — delivered over the same ES8311 audio path on the AtomS3R-CAM + Atomic Echo Base hardware.

The challenge is that ElevenLabs is a cloud API requiring HTTP, while the ESP32-S3 firmware currently has no HTTP client dependency. The plan proposes three phases:

- **Phase 1 — Offline fallback**: keep all existing beep cues, add a TTS fetch utility that works when the device has Wi-Fi and an API key.
- **Phase 2 — Cached TTS**: pre-generate and store greetings in SPIFFS/NVS, play them back with the existing audio backend, no runtime API dependency.
- **Phase 3 — Live TTS**: optionally fetch a dynamic greeting at runtime using an ESP-HTTP-Client call to ElevenLabs.

The recommendation is to implement Phase 2 first: it is the most robust, works offline, and is the cheapest to operate. Phase 3 is optional and adds latency and network-dependency risk.

---

## Problem Statement and Scope

### What this project is trying to solve

The current beep cues convey system state (boot, success, failure) but do not carry semantic content. A spoken greeting like "network connected" or "boot complete" is more useful on a chatbot kit. The user wants to explore replacing beep cues with TTS-generated speech using the ElevenLabs API.

### In scope

- Understanding the existing audio cue architecture and identifying what needs to change
- Mapping the ElevenLabs TTS API surface relevant to this use case
- Designing how TTS audio (PCM/MP3) flows into the existing playback pipeline
- Planning how API credentials are stored and managed on the device
- Defining what Wi-Fi state information is available to construct greeting text
- Planning the three-phase rollout with clear exit criteria

### Out of scope

- Implementing the actual code changes (pseudocode and API signatures only per the user's request)
- Voice cloning or custom voice model training
- Streaming / low-latency live TTS as the primary mode
- Changes to the REPL command surface beyond optional new commands

---

## Current State Analysis

### Architecture of the existing audio cue player

The `audio_cue_player.c` module owns a ring-buffer queue, a mutex, and a FreeRTOS task. Cues are defined as static data tables of `(frequency_hz, duration_ms)` step pairs and are played sequentially through `audio_backend_es8311_play_frequency()`. The only output mechanism is a sine-wave generator — there is no concept of pre-recorded audio, external samples, or streamed data.

Key evidence from `main/audio_cue_player.c`:

```c
typedef struct {
    const audio_note_step_t *steps;
    size_t step_count;
    const char *name;
} audio_cue_definition_t;

static const audio_note_step_t s_boot_steps[] = {
    { AUDIO_NOTE_A4_HZ, 500 },
};
```

The playback task loops over `definition->step_count` and calls `audio_backend_es8311_play_frequency()` for each step. This is a pull-based, synchronous model — the task blocks for the full duration of each tone step.

### Architecture of the audio backend

The backend owns I2C (ES8311 + PI4IOE5V6408 expander), I2S (stereo Philips slot, 16kHz sample rate), and a sine-wave generator. The `play_frequency()` function generates PCM frames in a loop, applies a 4ms attack/release envelope, and writes stereo interleaved 32-bit PCM via the I2S channel.

```c
// From main/audio_backend_es8311.c, line ~120
float sample = sinf(phase) * AUDIO_TONE_AMPLITUDE * envelope;
int32_t pcm = ((int32_t)sample) << 16;
buffer[i * 2] = pcm;
buffer[i * 1] = pcm;  // stereo interleaved
```

The backend does not decode MP3, OGG, or WAV. It only synthesizes sine waves from numeric frequency parameters. The sample rate is 16,000 Hz.

### Wi-Fi state available to greeting constructors

From `wifi_manager.h`, the status struct exposes:

```c
typedef struct {
    bool connected;
    char ssid[33];
    bool has_ip;
    uint32_t ipv4_addr;
    wifi_err_reason_t last_disconnect_reason;
} wifi_manager_status_t;
```

The Wi-Fi manager also has event callbacks (`wifi_manager_event_callback_t`) that fire on `WIFI_MANAGER_EVENT_CONNECTED` and `WIFI_MANAGER_EVENT_CONNECT_FAILED`. The current event handler in `repl_main.c` maps these to cue IDs.

This means greeting text can be constructed from: connection success/failure, SSID (if available), and optionally the last error reason code.

### HTTP client availability in ESP-IDF

ESP-IDF v5.1 includes `esp-http-client` as a standard component. It supports HTTPS with certificate pinning, chunked transfer encoding, and streaming responses. The component is part of the standard distribution and does not require additional menuconfig installs.

This means adding an HTTP client to the firmware is a configuration decision, not an architectural one.

### Credential storage

The existing project already uses NVS for Wi-Fi profile storage under namespace `wifi_repl`. NVS can store arbitrary binary blobs, which is sufficient for an ElevenLabs API key. There is no need for a separate secrets management system.

---

## Gap Analysis

### What the current system can do

| Capability | Status |
|---|---|
| Play synthesized beeps | ✅ Working |
| Queue cues with deduplication | ✅ Working |
| Wire Wi-Fi events to cue playback | ✅ Working |
| Store data in NVS | ✅ Working |
| Make HTTP/HTTPS requests | ❌ Not configured |
| Decode MP3/OGG/WAV | ❌ Not available |
| Store and retrieve binary blobs from SPIFFS | ❌ Not configured |
| Manage API credentials | ❌ Not implemented |

### What needs to be added

1. **HTTP client**: Add `esp-http-client` to the build, configure menuconfig options
2. **Audio decoder**: Either add an MP3/WAV decoder component or convert TTS output to raw PCM (16-bit mono at 16kHz) at generate-time
3. **Storage**: SPIFFS or NVS for pre-cached TTS audio blobs
4. **API key management**: NVS-based storage with optional REPL command to set it
5. **New audio path**: A playback path that reads from stored audio data instead of synthesizing from frequency tables
6. **Greeting text builder**: A function that constructs greeting strings from Wi-Fi state

---

## Proposed Architecture

### High-level data flow

```mermaid
flowchart TD
    subgraph offline["Phase 2: Cached TTS (recommended)"]
        A1[ElevenLabs API] --> B1[TTS generation script<br/>Python / curl]
        B1 --> C1[Raw 16kHz PCM files]
        C1 --> D1[SPIFFS partition<br/>or NVS binary blob]
        D1 --> E1[ESP firmware]
        E1 --> F1[audio_cue_player_modified]
        F1 --> G1[audio_backend_es8311<br/>plays PCM samples]
    end

    subgraph online["Phase 3: Live TTS (optional)"]
        A2[Wi-Fi connected event] --> B2[greeting text builder]
        B2 --> C2[esp_http_client POST<br/>to ElevenLabs API]
        C2 --> D2[streaming PCM chunks]
        D2 --> E2[audio_cue_player_modified]
        E2 --> G1
    end

    subgraph keep["Existing path (always preserved)"]
        H1[beep cues] --> F1
    end
```

### Two audio output modes

Rather than replacing the tone synthesizer, the architecture keeps both modes:

1. **Tone mode** (existing): `audio_backend_es8311_play_frequency()` generates sine-wave PCM
2. **Sample mode** (new): `audio_backend_es8311_play_pcm_buffer()` writes a pre-loaded PCM buffer through I2S

The `audio_cue_player` gets a new `audio_cue_id_t` variant and a new playback path that reads from `audio_cue_sample_t` data instead of `audio_note_step_t[]` tables.

```c
// Signature only — no implementation in this doc

typedef enum {
    AUDIO_CUE_TYPE_TONE,   // existing: step through note table
    AUDIO_CUE_TYPE_SAMPLE, // new: play pre-loaded PCM blob
} audio_cue_type_t;

typedef struct {
    audio_cue_type_t type;
    const audio_note_step_t *steps;   // valid when type == TONE
    const int16_t *pcm_data;         // valid when type == SAMPLE
    size_t pcm_sample_count;         // valid when type == SAMPLE
    size_t pcm_sample_rate_hz;       // valid when type == SAMPLE
} audio_cue_definition_t;
```

### ElevenLabs API surface

Based on the ElevenLabs Text to Speech API (v1), the relevant endpoint for this use case is:

```
POST https://api.elevenlabs.io/v1/text-to-speech/{voice_id}
Headers:
  xi-api-key: <api_key>
  Content-Type: application/json
Body (JSON):
  {
    "text": "connected to MyNetwork",
    "model_id": "eleven_monolingual_v1",
    "voice_settings": {
      "stability": 0.5,
      "similarity_boost": 0.75,
      "style": 0.0,
      "use_speaker_boost": true
    }
  }
Response: audio/mpeg binary stream
```

For the Phase 2 cached approach, a Python script would:

1. Call the ElevenLabs API with a greeting string
2. Receive MP3 bytes
3. Decode MP3 to raw PCM (using `pydub` or `ffmpeg`)
4. Resample to 16,000 Hz mono 16-bit
5. Write the PCM file to a local `tts_greetings/` directory
6. The output filename maps to a `audio_cue_id_t` or a generated ID

For Phase 3 live TTS, the ESP firmware would:

1. Receive a Wi-Fi event
2. Build the greeting string
3. POST to `https://api.elevenlabs.io/v1/text-to-speech/{voice_id}`
4. Stream the response into a buffer
5. Play it through `audio_backend_es8311_play_pcm_buffer()` (new function)

### Credential management

```c
// Signature only

// Store API key in NVS (REPL command: tts_set_key <key>)
esp_err_t tts_store_api_key(const char *api_key);

// Retrieve API key (used by live TTS path only)
esp_err_t tts_load_api_key(char *buffer, size_t buffer_size);

// Set active voice ID (default: chosen once at generate time)
esp_err_t tts_set_voice_id(const char *voice_id);
```

### Greeting text builder

```c
// Signatures only

// Build a greeting string from current Wi-Fi state
// Returns allocated string — caller must free
char *wifi_greeting_build(wifi_manager_status_t *status,
                          wifi_manager_event_t event);

// Pre-defined static greetings (Phase 2)
const char *tts_greeting_boot(void);      // "boot complete"
const char *tts_greeting_success(void);   // "connected"
const char *tts_greeting_failure(void);   // "connection failed"
```

### Cached TTS file mapping

```
spiiffs/tts/
├── boot.pcm          # 16kHz mono 16-bit PCM, ~10–30 KB
├── connected.pcm     # "connected" greeting
└── failed.pcm        # "connection failed" greeting
```

The ESP firmware reads these files on demand (or pre-loads the ones likely to play at boot). Loading a 30 KB PCM file into RAM is well within ESP32-S3's constraints (8 MB PSRAM available, 512 KB SRAM).

### Storage sizing estimate

| Asset | Size estimate |
|---|---|
| Boot greeting | ~15–25 KB PCM |
| Connected greeting | ~20–30 KB PCM |
| Failed greeting | ~20–30 KB PCM |
| SPIFFS overhead | ~4 KB |
| **Total** | **~80–100 KB** |

The AtomS3R-CAM board has a 16 MB flash. A 256 KB SPIFFS partition is more than sufficient.

---

## Implementation Phases

### Phase 1: SPIFFS + TTS generation script

**Goal:** Generate PCM files and place them in SPIFFS, confirm the ESP can read and play them.

1. Add `esp_vfs_spiffs.h` and initialize a SPIFFS partition in `repl_main.c`
2. Define a `CONFIG_WIFI_AUDIO_TTS_SPIFFS_PARTITION` menuconfig entry
3. Add a Python script at `scripts/generate_tts_cues.py`:
   - Input: greeting text string, output filename
   - Calls ElevenLabs TTS API
   - Decodes MP3 to PCM via `ffmpeg` or `pydub`
   - Resamples to 16,000 Hz mono 16-bit signed integer PCM
   - Writes `.pcm` file to `data/tts/` in the project
4. Add `audio_backend_es8311_play_pcm_buffer()` function that:
   - Takes a `const int16_t *` buffer and a sample count
   - Writes directly to the I2S channel (bypassing the tone generator)
   - Preserves the 4ms attack/release envelope logic for click-free playback
5. Add a new `audio_cue_type_t` field and playback branch in `audio_cue_player.c`
6. Add REPL command `tts_play <boot|success|failure>` to validate the path

**Exit criteria:** `tone` command still works, `tts_play boot` plays the pre-generated boot greeting through the speaker.

### Phase 2: Wi-Fi event integration

**Goal:** Route real Wi-Fi events to TTS greetings instead of beep cues.

1. Add NVS storage for the ElevenLabs API key:
   - REPL command `tts_set_key <key>` — stores key in NVS
   - REPL command `tts_key_status` — shows whether a key is stored
2. Add a `wifi_greeting_build()` function that constructs dynamic text:
   - Boot: "boot complete"
   - Connected: "connected to {ssid}" or just "connected" if SSID is not available
   - Failed: "connection failed"
3. (Optional, Phase 2b) Add a `tts_prefetch()` function that fetches a greeting at Wi-Fi connection time and stores it in RAM, so the failure cue is ready to play without a network request
4. Modify the event handler in `repl_main.c` to call `tts_play_from_spiiffs()` with the appropriate cue ID instead of `audio_cue_player_enqueue(AUDIO_CUE_BOOT)` etc.

**Exit criteria:** On real Wi-Fi connect, the device plays the TTS greeting (not the beep) and the same on disconnect/failure.

### Phase 3: Live TTS (optional, experimental)

**Goal:** Fetch a greeting from ElevenLabs at runtime on demand.

1. Add `esp-http-client` to the ESP-IDF components
2. Add `CONFIG_WIFI_AUDIO_TTS_LIVE_ENABLED` menuconfig flag (default: off)
3. Implement `esp_err_t tts_fetch_live(const char *text, int16_t *out_buf, size_t buf_size)`:
   - Builds JSON POST body
   - Calls `esp_http_client_perform()` against ElevenLabs
   - Reads response into a buffer (or streams chunks)
   - Decodes MP3 to PCM using an in-firmware decoder (consider `minimp3` ESP component)
4. Add a timeout (5–10 seconds) and a fallback to the cached SPIFFS greeting on timeout/failure
5. Add a REPL command `tts_test_live <text>` to probe the live path

**Exit criteria:** `tts_test_live hello world` fetches and plays a greeting within 10 seconds.

---

## Testing and Validation Strategy

### Phase 1 validation

1. Run `python scripts/generate_tts_cues.py` and confirm `.pcm` files are produced
2. Flash the firmware and confirm SPIFFS mounts
3. Run `tts_play boot` and confirm the greeting plays
4. Compare audio clarity vs. the beep cue — the TTS should be noticeably more informative

### Phase 2 validation

1. Run `tts_set_key <key>` and `tts_key_status` confirming storage works
2. Run `wifi_join MyNetwork password` and confirm a connected greeting plays
3. Run `wifi_join BadNetwork badpass` and confirm a failure greeting plays
4. Disconnect and reconnect, confirming the greeting fires on every event
5. Confirm beep cues still work when SPIFFS is empty (graceful degradation)

### Phase 3 validation

1. Confirm `tts_test_live hello` fetches and plays in under 10 seconds on a good connection
2. Confirm that on network failure, the SPIFFS fallback plays instead
3. Confirm that rapid back-to-back live TTS requests do not cause memory exhaustion

---

## Risks, Alternatives, and Open Questions

### Risk: ElevenLabs API key on an embedded device

Storing an API key in NVS on an ESP device is not secret. The flash is readable with physical access. If this device ships to users, the key management approach needs hardening (e.g., key derived from a user-provided passphrase, or a per-device key with restrictive quotas).

**Mitigation:** Phase 2 does not require runtime API calls — the key is only used during the generation step on a development machine. For Phase 3, warn that the key must be stored securely and consider using an ESP secure boot configuration.

### Risk: MP3 decoding on ESP32-S3

Firm MP3 decoding in real time on an ESP32-S3 is challenging. The `minimp3` library can decode but requires CPU headroom. 16kHz mono MP3 at ~24 kbit/s decodes to ~16,000 samples/second, which is within the I2S TX rate.

**Alternative:** Avoid in-device MP3 decoding entirely by generating raw PCM on the host. The Phase 2 approach does exactly this. For Phase 3, consider adding a `/audio/output_format=pcm` query parameter to the ElevenLabs API if supported, which would return PCM directly and eliminate the need for on-device decoding.

### Risk: Wi-Fi state at boot vs. after reconnect

At boot, the SSID may not be available in the status struct (the profile is loaded but the connection may not have happened yet). The greeting builder must handle the case where `status.ssid[0] == '\0'`.

**Handling:** `wifi_greeting_build()` checks `status.have_credentials` and uses "boot complete" or "welcome" when SSID is not yet known.

### Open question: Should beep cues be preserved as a fallback?

If TTS playback fails for any reason (SPIFFS corrupt, PCM malformed), should the system fall back to the original beep cues?

**Recommendation:** Yes. Keep `AUDIO_CUE_TYPE_TONE` as a fallback. If `AUDIO_CUE_TYPE_SAMPLE` fails to load a cue, attempt `AUDIO_CUE_TYPE_TONE` for the same cue ID. This way the system degrades gracefully.

### Open question: Voice selection

ElevenLabs supports hundreds of voices. The script should be parameterized so a specific `voice_id` can be chosen at generate time. The current beep cues are not voice-like; a TTS voice could make the project feel more like a product. Consider a short, warm voice for the greeting role.

**Recommendation:** Add a `VOICE_ID` parameter to the generate script and store the selected voice ID in the same SPIFFS config as the API key.

### Open question: Language and localization

The greetings are currently in English. If the device is used in a non-English context, the generate script should support a `--lang` parameter that changes the greeting strings. The ElevenLabs API supports 70+ languages.

---

## Key Files and References

- `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_cue_player.c` — existing cue definitions, queue, playback task (lines 1–223)
- `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_backend_es8311.c` — tone generation, I2S, ES8311 bring-up (lines 1–278)
- `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/wifi_manager.c` — event callbacks, status struct, NVS persistence (full file)
- `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/repl_main.c` — event wiring, boot sequence (full file)
- `/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/PLAYBOOK.md` — hardware bring-up order, debug workflow
- [ElevenLabs Text to Speech API](https://elevenlabs.io/docs/overview/capabilities/text-to-speech) — API reference
- [ESP-IDF esp-http-client documentation](https://docs.espressif.com/projects/esp-idf/en/latest/api-reference/protocols/esp_http_client.html) — HTTP client component
- [ESP-IDF SPIFFS documentation](https://docs.espressif.com/projects/esp-idf/en/latest/api-reference/storage/spiffs.html) — filesystem component