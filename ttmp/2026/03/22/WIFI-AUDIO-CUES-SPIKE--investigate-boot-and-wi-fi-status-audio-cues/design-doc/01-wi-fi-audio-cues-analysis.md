---
Title: Wi-Fi audio cues analysis
Ticket: WIFI-AUDIO-CUES-SPIKE
Status: active
Topics:
    - embedded
    - wifi
    - audio
DocType: design-doc
Intent: long-term
Owners: []
RelatedFiles: []
ExternalSources:
    - https://shop.m5stack.com/products/atoms3r-cam-ai-chatbot-kit-8mb-psram
    - https://docs.m5stack.com/en/core/AtomS3R-CAM%20AI%20Chatbot
    - https://docs.m5stack.com/en/core/Atom_EchoS3R
Summary: |
    Analysis of how to build a new ESP-IDF sample project that emits short
    audio cues on boot and on Wi-Fi connection outcomes, using the existing
    `wifi_repl_lab` code plus relevant ESP-IDF I2S, codec, and Wi-Fi examples.
LastUpdated: 2026-03-22T12:49:00-07:00
WhatFor: |
    Decide how to implement the requested cue behavior on the confirmed AtomS3R
    CAM AI Chatbot kit hardware and which ESP-IDF examples are most relevant.
WhenToUse: |
    Use this when starting a `wifi_audio_cues_lab` style project or when
    deciding between buzzer/PWM, I2S PDM output, or codec-based playback.
---

# Wi-Fi audio cues analysis

## Executive Summary

The best next project is a new sibling lab, likely `wifi_audio_cues_lab`, built
on top of the current `wifi_repl_lab` structure and Wi-Fi lifecycle. The Wi-Fi
side is already in good shape: `wifi_repl_lab` has explicit boot restore, a
centralized event handler, and well-defined success/failure points that can
trigger cues.

The hardware question is now resolved. The AtomS3R-CAM AI Chatbot kit includes
the Atom EchoS3R audio base, which provides:
- `ES8311` mono audio codec
- `NS4150B` Class-D amplifier
- `8Ω 1W` speaker
- MEMS microphone

That means this project can target true sampled audio playback through the codec
and speaker path instead of falling back to buzzer-style PWM.

The most relevant ESP-IDF references are:
- `wifi_repl_lab/main/wifi_manager.c` for where Wi-Fi outcome cues should hook in
- `examples/wifi/getting_started/station` for canonical connection lifecycle and
  retry/fail state
- `examples/peripherals/i2s/i2s_basic/i2s_pdm` for note synthesis and PDM audio
  output on ESP32-S3
- `examples/peripherals/i2s/i2s_codec/i2s_es8311` for a full mic plus output
  codec path when the board has audio hardware
- `examples/peripherals/i2s/i2s_recorder` and `i2s_es7210_tdm` as microphone
  input references only

Recommendation:
- create a new project, not a patch to `wifi_repl_lab`
- keep the REPL and Wi-Fi command flow from `wifi_repl_lab`
- add a small `audio_cue_player` module with a queued playback API
- use a codec-backed audio backend first, not LEDC
- treat the microphone as optional future functionality, not part of the cue
  playback path

## Problem Statement

The next requested project should emit short musical cues:
- on boot: a three-note ascending sequence
- on successful Wi-Fi connection: a major chord
- on failed connection attempt: a minor chord

There are two separate problems hidden inside that request:

1. How to detect the right lifecycle events without destabilizing the existing
Wi-Fi REPL flow.

2. How to generate and play audible sound on the current ESP32-S3 device.

The first problem is straightforward. `wifi_repl_lab` already centralizes Wi-Fi
state in `wifi_manager.c`, including connection retries, disconnect reasons, and
the point where `IP_EVENT_STA_GOT_IP` marks success.

The second problem no longer depends on unknown hardware. The user provided the
exact kit, and M5Stack’s product documentation confirms a real output path via
ES8311 codec, NS4150B amplifier, and onboard speaker. The microphone remains
relevant only if we later want input-driven behavior.

There is another design constraint: a true major or minor chord means multiple
frequencies at once. A simple one-pin PWM buzzer path can easily play an
ascending three-note boot pattern, but not a true simultaneous triad unless we
synthesize and mix the frequencies into a single sampled waveform.

## Proposed Solution

Create a new project under `projects/` named `wifi_audio_cues_lab` with roughly
this structure:

```text
wifi_audio_cues_lab/
├── CMakeLists.txt
├── README.md
├── PLAYBOOK.md
├── sdkconfig.defaults
└── main/
    ├── CMakeLists.txt
    ├── repl_main.c
    ├── wifi_manager.c
    ├── wifi_manager.h
    ├── cmd_wifi_lab.c
    ├── cmd_wifi_lab.h
    ├── audio_cue_player.c
    ├── audio_cue_player.h
    ├── audio_backend_*.c
    └── audio_notes.h
```

The project should copy the proven REPL and Wi-Fi manager shape from
`wifi_repl_lab`, then add a tiny audio layer:

1. `audio_cue_player`
- owns initialization and a small queue of cue requests
- exposes calls like:
  - `audio_cue_player_init()`
  - `audio_cue_player_play_boot()`
  - `audio_cue_player_play_wifi_success()`
  - `audio_cue_player_play_wifi_failure()`
- runs playback in a task so Wi-Fi event handlers only enqueue cue IDs
- should keep cue definitions data-driven, with note tables and per-note timing
  stored separately from playback logic so the musical feel is easy to retune

2. backend-specific output
- `audio_backend_codec_es8311.c`
  primary backend for this kit using the documented ES8311 + NS4150B + speaker
  path
- optional future `audio_backend_ledc.c`
  fallback only if we later want a stripped-down buzzer-style variant for a
  different board

3. event integration
- boot cue:
  call `audio_cue_player_play_boot()` once startup is far enough along that the
  audio backend is initialized
- Wi-Fi success cue:
  trigger when `IP_EVENT_STA_GOT_IP` is received
- Wi-Fi failure cue:
  trigger only after a connection attempt actually fails after retries or
  timeout, not on every transient disconnect

4. note generation
- represent cues as short tables of note frequencies and durations
- for this sampled codec backend, synthesize PCM buffers from one or more sine
  waves and write them through I2S
- keep the first version single-note-at-a-time rather than mixing multiple
  simultaneous frequencies

Suggested cue shapes:
- boot: C4 -> E4 -> G4, short ascending notes
- Wi-Fi success: a short major arpeggio, e.g. C4 -> E4 -> G4
- Wi-Fi failure: a short minor arpeggio, e.g. C4 -> Eb4 -> G4

Suggested first timing:
- each cue should complete in about `500 ms`
- a good starting point is three notes at roughly `150 ms` each with a very
  short gap or ramp between notes
- keep these timings in a note table rather than hard-coding them in the audio
  backend
- use separate data-driven note/timing tables per cue so each cue can be tuned
  independently later

That preserves the musical intent while keeping the code small and explicit.

## Design Decisions

### 1. Build a new project instead of modifying `wifi_repl_lab`

Rationale:
- `wifi_repl_lab` remains valuable as the Wi-Fi-only baseline
- audio brings a new hardware axis and should have its own docs and playbook
- separating the projects makes failures easier to reason about

### 2. Reuse `wifi_repl_lab` as the software base

Rationale:
- it already contains the validated ESP32-S3 REPL flow and monitor path
- it already has explicit NVS init and boot restore behavior
- `wifi_manager.c` already centralizes success and failure state

This is a better base than the plain station example because the current
workspace already proved it on the board.

### 3. Use the board’s codec-backed speaker path as the primary backend

Rationale:
- the Atom EchoS3R docs explicitly confirm `ES8311`, `NS4150B`, and an onboard
  `8Ω 1W` speaker
- this is a better fit than PDM TX or LEDC for true chord playback
- it aligns well with the existing `i2s_es8311` ESP-IDF example

This resolves the earlier feasibility risk.

### 4. Treat microphone examples as input references, not playback templates

Rationale:
- `i2s_recorder` and `i2s_es7210_tdm` show how to capture from digital
  microphones
- they do not solve cue playback
- they may become useful later if we add wake-word or record/playback features

This still matters because the request mentioned the microphone, but the current
feature is speaker output.

### 5. Use short arpeggiated cues instead of true simultaneous chords

Rationale:
- the user explicitly does not require true simultaneous triads
- arpeggios are simpler to synthesize, easier to tune, and easier to recognize
- this removes the need for waveform mixing in the first version

For this hardware, sampled I2S output remains the cleanest route, but the cue
content can stay single-note-at-a-time.

### 6. Keep PWM/LEDC as a fallback, not the default recommendation

Rationale:
- LEDC is the simplest hardware/software path for a buzzer
- it works on ESP32-S3 and is easy to configure
- but it is a poor fit for true simultaneous triads

It remains useful as a portability fallback for non-audio boards, not for this
kit.

### 7. Do not use the DAC examples as a base for ESP32-S3

Rationale:
- the `dac_audio` example only supports `ESP32` and `ESP32-S2`
- it does not match the current `ESP32-S3` target
- it would send us toward an unavailable peripheral path

### 8. Queue cues instead of generating sound inside Wi-Fi callbacks

Rationale:
- event handlers should stay short and deterministic
- audio playback may block on DMA or run for hundreds of milliseconds
- a queue-based player isolates timing and prevents callback abuse

The callback should enqueue "boot", "success", or "failure" and return.

### 9. Deduplicate pending cues at enqueue time

Rationale:
- repeated failures or repeated manual commands can otherwise flood the queue
- the user wants queued playback preserved, not interrupt-driven replacement
- deduplicating pending cues is a good first compromise between fidelity and
  noise control

Recommended first rule:
- if a cue is already pending in the queue, do not enqueue another copy
- do not interrupt the cue currently playing

## Alternatives Considered

### Alternative A: Use the microphone directly to "play" sound

Rejected because:
- a microphone is an input transducer
- it can capture audio, not emit it
- this only becomes viable if the board also has a codec or speaker output path

### Alternative B: Build directly from `examples/wifi/getting_started/station`

Rejected because:
- it solves Wi-Fi connection but not REPL management
- it would throw away the local REPL transport and persistence work already
  validated in `wifi_repl_lab`

### Alternative C: Build directly from `i2s_recorder`

Rejected because:
- it is a mic capture example, not a cue playback example
- it adds SD card recording concerns that are irrelevant here

### Alternative D: Use LEDC only

Conditionally acceptable, but not the first recommendation because:
- it is simple and may be enough for audible status beeps
- it does not naturally support true mixed chords on one output
- it weakens the meaning of "major chord" and "minor chord"

### Alternative E: Use an audio codec example as the universal base

Rejected as the universal base, but accepted as the best backend reference for
this board because:
- codec examples assume specific external hardware like ES8311
- this board really does have ES8311-class codec-backed output
- we still do not want to inherit unrelated example complexity wholesale

## Implementation Plan

Phase 1. Lock the board-specific hardware assumptions
- target the AtomS3R-CAM AI Chatbot kit with the Atom EchoS3R base
- encode the documented audio pin map in the project:
  - `G45` SDA
  - `G0` SCL
  - `G48` I2S DOUT
  - `G4` I2S DIN
  - `G3` WS
  - `G17` BCLK
  - `G11` MCLK
  - `G18` `NS4150_CTR` amp enable
- base the backend on ES8311 initialization and I2S TX

Phase 2. Scaffold `wifi_audio_cues_lab`
- copy the proven REPL and Wi-Fi shape from `wifi_repl_lab`
- preserve ESP32-S3 target and USB Serial/JTAG console
- keep the conservative small image header convention used elsewhere in this
  workspace, even though the kit is documented as `8MB Flash + 8MB PSRAM`

Phase 3. Add audio cue abstraction
- add `audio_cue_player` module and queue
- add one concrete backend
- add a compact note table for boot, success, and failure cues
- target roughly `500 ms` total per cue and keep the timing easy to tune later

Phase 4. Wire lifecycle events
- play boot sequence once during startup
- play success cue only when IP acquisition succeeds
- play failure cue when a connect attempt fails after retry budget or timeout
- avoid replaying cues on every transient disconnect
- if a new cue arrives while another cue is playing, queue both rather than
  interrupting or replacing the current cue
- deduplicate identical pending cues during enqueue so they do not accumulate
- keep deduplication scoped to the pending queue only; do not suppress a cue
  just because the same cue is currently playing

Phase 5. Add manual validation commands
- expose REPL commands such as:
  - `cue_boot`
  - `cue_success`
  - `cue_failure`
- use these commands for fast bring-up before tying everything to Wi-Fi events

Phase 6. Validate behavior
- confirm boot cue plays once per reboot
- confirm success cue plays on manual `wifi_join` success
- confirm failure cue plays on incorrect credentials or inaccessible SSID
- confirm REPL remains responsive during or after playback
- confirm back-to-back cue requests are queued and both play
- confirm repeated identical cue requests are deduplicated while leaving the
  currently playing cue untouched

Phase 7. Document hardware and usage
- document wiring
- document backend-specific limitations
- document expected logs and audible behavior

## Open Questions

1. Should repeated failure cues also have rate limiting beyond pending-queue
   deduplication?
   The current design only deduplicates pending entries, which is a good first
   behavior but may still be noisy in some failure loops.

2. Should the manual REPL cue commands print only enqueue success/failure, or
   also expose queue depth / current cue information for debugging?

## References

- `projects/wifi_repl_lab/main/wifi_manager.c`
- `esp-idf/examples/wifi/getting_started/station/main/station_example_main.c`
- `esp-idf/examples/peripherals/i2s/i2s_basic/i2s_pdm/README.md`
- `esp-idf/examples/peripherals/i2s/i2s_basic/i2s_pdm/main/i2s_pdm_tx.c`
- `esp-idf/examples/peripherals/i2s/i2s_recorder/README.md`
- `esp-idf/examples/peripherals/i2s/i2s_codec/i2s_es8311/README.md`
- `esp-idf/examples/peripherals/i2s/i2s_codec/i2s_es8311/main/i2s_es8311_example.c`
- `esp-idf/examples/peripherals/i2s/i2s_codec/i2s_es7210_tdm/README.md`
- `esp-idf/examples/peripherals/ledc/ledc_basic/README.md`
- `esp-idf/examples/peripherals/dac/dac_continuous/dac_audio/README.md`
- `https://shop.m5stack.com/products/atoms3r-cam-ai-chatbot-kit-8mb-psram`
- `https://docs.m5stack.com/en/core/AtomS3R-CAM%20AI%20Chatbot`
- `https://docs.m5stack.com/en/core/Atom_EchoS3R`
