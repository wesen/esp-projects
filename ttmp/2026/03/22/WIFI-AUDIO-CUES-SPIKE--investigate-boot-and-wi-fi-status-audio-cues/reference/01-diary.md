---
Title: Diary
Ticket: WIFI-AUDIO-CUES-SPIKE
Status: active
Topics:
    - embedded
    - wifi
    - audio
DocType: reference
Intent: long-term
Owners: []
RelatedFiles:
    - Path: wifi_audio_cues_lab/CMakeLists.txt
      Note: Project scaffold commit renamed the new lab
    - Path: wifi_audio_cues_lab/PLAYBOOK.md
      Note: Hardware pin map and validation workflow updated after audio implementation
    - Path: wifi_audio_cues_lab/README.md
      Note: Project-level intent and status for the new lab
    - Path: wifi_audio_cues_lab/main/audio_backend_es8311.c
      Note: Atom EchoS3R I2S playback backend added in commit e5d0132
    - Path: wifi_audio_cues_lab/main/audio_cue_player.c
      Note: Queued cue playback and pending-only deduplication added in commit e5d0132
    - Path: wifi_audio_cues_lab/main/cmd_audio_cues.c
      Note: Manual cue REPL commands added in commit e5d0132
    - Path: wifi_audio_cues_lab/main/repl_main.c
      Note: REPL identity updated for the new project
    - Path: wifi_audio_cues_lab/main/vendor_es8311.c
      Note: Vendored ES8311 bring-up adapted from Espressif source in commit e5d0132
ExternalSources: []
Summary: |
    Step-by-step implementation diary for `wifi_audio_cues_lab`, covering the
    vendored audio approach, Wi-Fi cue integration, build/test outcomes, and
    review guidance.
LastUpdated: 2026-03-22T14:02:00-07:00
WhatFor: |
    Capture what changed, why, what worked, what failed, and how to review the
    implementation of the Wi-Fi audio cues lab.
WhenToUse: |-
    Use this when reviewing the implementation history for
    `wifi_audio_cues_lab` or when continuing the work in a later session.
---



# Diary

## Goal

Capture the implementation journey for `wifi_audio_cues_lab` in small,
reviewable steps with the associated code commits.

## Context

This ticket builds a new sibling to `wifi_repl_lab` for the AtomS3R-CAM AI
Chatbot kit. The project keeps the existing REPL and Wi-Fi management flow, but
adds vendored audio support and queued cue playback on top of the Atom EchoS3R
hardware.

## Quick Reference

## Step 1: Scaffold The New Project

I started by creating `wifi_audio_cues_lab` as a clean sibling to the existing
`wifi_repl_lab` project rather than editing the old project in place. The goal
of this first step was not to add audio behavior yet; it was to establish a new
project boundary with the same proven ESP32-S3 console and Wi-Fi baseline.

This step keeps the history easy to review. The new project now exists in the
repo with its own identity, prompt, README, and playbook placeholder, while the
working Wi-Fi and REPL code remains intact as the base for the next step.

### Prompt Context

**User prompt (verbatim):** "Ok impelment, keep a diary and commit as you go."

**Assistant interpretation:** Create the new project, implement it incrementally, and keep ticket documentation updated alongside focused commits.

**Inferred user intent:** Build the new Wi-Fi audio cues project with an auditable history that is easy to review and continue.

**Commit (code):** `da06e52` — `feat(audio): scaffold wifi audio cues lab`

### What I did
- Copied the source-controlled `wifi_repl_lab` skeleton into a new project directory `wifi_audio_cues_lab`
- Excluded inherited local build output and `sdkconfig` from the copy
- Renamed the project in `CMakeLists.txt`
- Renamed the REPL identity in `repl_main.c`
- Rewrote the new `README.md` and `PLAYBOOK.md` headers to describe the audio-cues project rather than the old Wi-Fi-only lab

### Why
- The ticket explicitly calls for a new project, not an expansion of `wifi_repl_lab`
- Keeping the new work in its own directory preserves the old project as a stable baseline
- A dedicated scaffold commit makes later vendored codec work and cue logic much easier to review

### What worked
- The new project directory was created cleanly without inheriting `build/` or `sdkconfig`
- Git history now has a focused scaffold commit that establishes the project boundary

### What didn't work
- `git add wifi_audio_cues_lab` initially left the directory shown as untracked, so I restaged with `git add -A wifi_audio_cues_lab`
- No code or behavior failure yet in this step; this was a repository-structure step

### What I learned
- `wifi_repl_lab` is a good starting point, but it carries local build output that must be excluded explicitly during copy
- A separate scaffold commit is worth the extra step because it isolates naming and directory setup from the harder audio work

### What was tricky to build
- Avoiding accidental carry-over of generated ESP-IDF artifacts while still preserving the working source tree
- Making sure the new project identity was updated in enough places to avoid confusion during later build and flash work

### What warrants a second pair of eyes
- The scaffold commit intentionally carries over the old Wi-Fi command module names; that is fine for now, but later review should confirm whether those names still make sense once audio commands are added

### What should be done in the future
- Add the vendored ES8311 codec/I2S backend
- Add the queued cue player and manual cue REPL commands
- Wire boot, success, and failure events to the cue queue

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/CMakeLists.txt`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/repl_main.c`
- Review `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/README.md` and `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/PLAYBOOK.md` only as project-identity changes
- Validation for this step is repository-level:
  - `git show da06e52 --stat`

### Technical details
- Copy source:
  - `/Users/kball/git/embedded/esp/projects/wifi_repl_lab/`
- New target:
  - `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/`
- Copy command used:
  - `rsync -a --exclude build --exclude sdkconfig ...`

## Step 2: Add Queued Audio Playback And Wi-Fi Cue Hooks

This step turned the scaffold into a buildable audio project. I added a small
audio backend for the Atom EchoS3R speaker path, a queued cue player with
pending-only deduplication, manual REPL cue commands, and Wi-Fi event hooks
that request success and failure cues without doing audio work inside the Wi-Fi
manager itself.

The main design choice in this step was to vendor only a narrow ES8311 bring-up
slice instead of pulling a managed dependency into the project. That kept the
build offline and local, matched the user’s "Prefer vendoring" instruction, and
left the rest of the audio stack as normal project code rather than opaque
component-manager state.

### Prompt Context

**User prompt (verbatim):** "Prefer vendoring"

**Assistant interpretation:** Implement the audio path with vendored local code instead of adding a remote component dependency.

**Inferred user intent:** Keep the new project self-contained and reproducible without relying on component-manager downloads.

**Commit (code):** `e5d0132` — `feat(audio): add queued wifi audio cues`

### What I did
- Added `main/audio_cue_player.c` and `main/audio_cue_player.h` for queued cue playback with pending-only deduplication
- Added `main/audio_notes.h` with the current note constants
- Added `main/cmd_audio_cues.c` and `main/cmd_audio_cues.h` for `cue_boot`, `cue_success`, and `cue_failure`
- Added `main/audio_backend_es8311.c` and `main/audio_backend_es8311.h` for I2C, I2S, amplifier enable, and PCM tone generation
- Added `main/vendor_es8311.c` and `main/vendor_es8311.h` as a minimal vendored codec bring-up layer adapted from Espressif’s `esp-bsp` `es8311` component
- Updated `main/repl_main.c` to initialize audio, queue the boot cue, register cue commands, and connect Wi-Fi manager events to cue requests
- Updated `main/wifi_manager.h` and `main/wifi_manager.c` to expose a small success/failure callback registration API
- Updated `main/CMakeLists.txt` to compile the new source files and require `driver`
- Built the project with `source ../../esp-idf/export.sh && idf.py reconfigure build`

### Why
- The ticket called for boot, success, and failure cues without interrupting in-flight playback
- A dedicated player task keeps audio work out of the Wi-Fi event callback path
- Vendoring the codec bring-up avoids a hidden network dependency and keeps the implementation auditable inside the repo

### What worked
- `idf.py reconfigure build` passed on ESP-IDF v5.1
- The binary still fits comfortably inside the `2MB` image header layout
- The player/task split and callback approach compiled cleanly against the existing Wi-Fi lab code

### What didn't work
- `curl -L https://raw.githubusercontent.com/espressif/esp-bsp/master/components/es8311/es8311.c | head -n 40` initially failed inside the sandbox with `curl: (6) Could not resolve host: raw.githubusercontent.com`
- I reran the fetch with escalated network access and used Espressif’s source as the vendoring reference
- The first attempt to patch `wifi_manager.c` failed because the patch context no longer matched after earlier edits, so I re-read the file and applied a narrower patch

### What I learned
- A very small subset of the ES8311 driver is enough for this project: reset, clock tree, 16-bit serial format, DAC unmute, and volume
- The vendored path is easier to reason about here than a full managed component because the project only needs one fixed sample-rate/output mode
- The current cue definitions can stay simple because the queue/task architecture already gives room for future tuning

### What was tricky to build
- Picking a minimal codec slice without pulling in more of Espressif’s component than the project needs
- Keeping Wi-Fi event emission narrow enough to avoid playing failure cues on ordinary disconnect flows
- Making the playbook truthful again after the scaffold, because the placeholder still described `wifi_repl_lab`

### What warrants a second pair of eyes
- The exact ES8311 register sequence may still need adjustment on real hardware even though the build is clean
- The success/failure cue triggers should be reviewed on-device to confirm they line up with the intended user experience around retries and timeouts
- Queue deduplication is intentionally scoped only to pending entries; that is correct for the ticket, but worth validating audibly

### What should be done in the future
- Flash the board and verify audible playback for `cue_boot`, `cue_success`, and `cue_failure`
- Validate that Wi-Fi-triggered success and failure cues play at the right times on the device
- Decide whether failure cues need extra rate limiting beyond pending-queue deduplication

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_cue_player.c`
- Then review `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_backend_es8311.c` and `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/vendor_es8311.c`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/repl_main.c`
- Finish with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/wifi_manager.c` and `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/cmd_audio_cues.c`
- Validation for this step:
  - `cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab`
  - `source ../../esp-idf/export.sh`
  - `idf.py reconfigure build`

### Technical details
- Current cue note tables:
  - boot: `C4 -> E4 -> G4`
  - success: `C4 -> E4 -> G4`
  - failure: `C4 -> Eb4 -> G4`
- Queue behavior:
  - currently playing cue is never interrupted
  - identical pending cues are deduplicated at enqueue time
  - deduplication does not suppress the cue currently playing
- Vendoring reference:
  - Espressif `esp-bsp` `components/es8311`
- Build result:
  - `wifi_audio_cues_lab.bin binary size 0xc9d80 bytes`
  - smallest app partition `0x100000`
  - free space `0x36280 bytes (21%)`

## Usage Examples

- Read this diary top-to-bottom to understand the implementation sequence
- Use the commit hashes to inspect each step independently with `git show`

## Related

- [Audio cues analysis](/Users/kball/git/embedded/esp/projects/ttmp/2026/03/22/WIFI-AUDIO-CUES-SPIKE--investigate-boot-and-wi-fi-status-audio-cues/design-doc/01-wi-fi-audio-cues-analysis.md)
