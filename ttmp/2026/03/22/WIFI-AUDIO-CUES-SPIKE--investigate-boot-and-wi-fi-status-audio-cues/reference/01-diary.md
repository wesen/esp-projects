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
LastUpdated: 2026-03-22T16:10:00-07:00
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

## Step 3: Correct The Atomic Echo Base Hardware Assumptions

The first board boot made the real failure obvious: the audio backend never
initialized because the codec was not reachable over I2C. The key log line was
`vendor_es8311_init(...): reset start failed`, which means the very first write
to the ES8311 device address never reached a responding codec.

That failure traced back to a board-identity mistake in the implementation. I
had used the standalone Atom EchoS3R pin map, but your hardware is the
`AtomS3R-CAM + Atomic Echo Base` kit. The follow-up fix switches the backend to
the actual kit routing and mirrors M5Stack’s own Echo Base bring-up shape by
using the output I/O expander instead of a fake direct amp-enable GPIO.

### Prompt Context

**User prompt (verbatim):** "Thats from the boot logs"

**Assistant interpretation:** Diagnose the boot failure from the live device logs and fix the audio backend accordingly.

**Inferred user intent:** Get from a compiling project to a project that can actually initialize audio on the target board.

**Commit (code):** `a4fe150` — `fix(audio): use atomic echo base pin map`

### What I did
- Read the failing boot log and identified that the backend died on the first ES8311 I2C write
- Re-checked the kit-specific hardware routing against M5Stack’s Atomic Echo Base example
- Updated `main/audio_backend_es8311.c` to use the kit pin map:
  - I2C `G38` / `G39`
  - I2S `G5` / `G6` / `G7` / `G8`
- Removed the incorrect `G18` amplifier-enable handling
- Added the `PI4IOE5V6408` I/O-expander unmute sequence used by M5Stack’s library
- Updated `main/vendor_es8311.c` to use BCLK as the codec clock source and 32-bit serial framing, matching M5Stack’s Echo Base library assumptions
- Rebuilt with `source ../../esp-idf/export.sh && idf.py build`

### Why
- The previous pin map and GPIO assumptions were for the wrong board variant
- As long as the codec cannot be reached over I2C, every cue command will fail with `ESP_ERR_INVALID_STATE` because the player never initializes
- Matching the kit’s actual routing is the shortest path from “compiles” to “can plausibly play audio”

### What worked
- The rebuild passed after the backend correction
- The implementation now matches the M5Stack `Atomic Echo Base` example shape much more closely

### What didn't work
- The earlier implementation assumed the standalone Atom EchoS3R routing:
  - `G45` / `G0` for I2C
  - `G48` / `G3` / `G17` / `G11` for I2S
  - `G18` as a direct amplifier enable
- On the real device, that led to:
  - `E (...) vendor_es8311: vendor_es8311_init(...): reset start failed`
  - `W (...) wifi_audio_cues_lab: audio cue player unavailable: ESP_FAIL`

### What I learned
- The audio base and the standalone EchoS3R are not interchangeable from a pin-map perspective
- M5Stack’s Echo Base library also relies on an I/O expander for mute/output control, not only codec registers
- The kit-specific example is a better bring-up reference than the more generic board docs once live hardware is involved

### What was tricky to build
- Reconciling the earlier official board docs with the concrete M5Stack library example for this exact accessory
- Adjusting the codec clocking assumptions when there is no dedicated MCLK pin on the kit routing

### What warrants a second pair of eyes
- Whether the 32-bit framing and BCLK-sourced codec clock are exactly right for this ESP-IDF I2S configuration on hardware
- Whether the I/O-expander unmute sequence is sufficient or needs explicit mute toggling around playback

### What should be done in the future
- Reflash the board and confirm that the codec now initializes successfully
- Verify that `cue_boot`, `cue_success`, and `cue_failure` no longer return `ESP_ERR_INVALID_STATE`
- If the codec initializes but playback is still silent, inspect output-expander mute state and I2S framing on the wire

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_backend_es8311.c`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/vendor_es8311.c`
- Validation for this step:
  - `cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab`
  - `source ../../esp-idf/export.sh`
  - `idf.py build`

### Technical details
- Kit routing reference:
  - M5Stack `Atomic Echo Base` example uses `38/39/7/6/5/8` for `SDA/SCL/DIN/WS/DOUT/BCK`
- The corrected backend now:
  - uses I2C on `G38/G39`
  - uses I2S on `G5/G6/G7/G8`
  - uses the `PI4IOE5V6408` expander at `0x43` to unmute the output path
  - uses BCLK-sourced ES8311 clocking with 32-bit serial framing assumptions

## Usage Examples

## Step 4: Add Direct Audio Diagnostics And Tone Probing

Once the backend initialized cleanly, the next problem shifted from "not
initialized" to "initialized but silent". I added a narrow diagnostic path so
we could separate codec bring-up from cue-player behavior instead of guessing
at the whole stack at once.

This step exposed two useful truths quickly: the codec and expander were
reachable over I2C, and a direct sustained tone could be used as the simplest
human validation path before retuning the actual cue tables.

### Prompt Context

**User prompt (verbatim):** "Yes do"

**Assistant interpretation:** Add the requested `audio_diag` and direct tone commands to debug the silent playback path.

**Inferred user intent:** Prove whether the backend is alive and make it easy to validate speaker output without going through the queued cue path.

**Commit (code):** `c8dc56b` — `feat(audio): add backend diagnostics commands`

### What I did
- Added `audio_diag` to dump core backend state, I2C/I2S pin assignments, expander registers, and key ES8311 registers
- Added `tone [hz] [ms]` to drive a direct synthesized tone through the backend
- Left the cue queue intact and kept the new commands as bring-up-only helpers
- Rebuilt the project with `source ../../esp-idf/export.sh && idf.py build`

### Why
- The live log already showed queued cues being accepted, so the remaining uncertainty was the physical audio path rather than command registration
- A direct tone command is the fastest way to prove speaker output and perceived loudness without the shorter cue envelopes masking the result
- Register dumps help separate "wrong board wiring" from "muted output" from "bad tone synthesis"

### What worked
- The build passed after adding the new commands
- The user was able to run `audio_diag`, `tone`, and `tone 880 2000`
- `audio_diag` showed the backend was initialized and the codec/expander registers were readable
- The user reported hearing both direct tones, which confirmed the physical output path was now functional

### What didn't work
- The queued cue commands were still effectively inaudible even though the backend was alive
- No firmware crash or command error occurred, but the practical outcome was still "too quiet to use" for the target cues

### What I learned
- The silent-cue problem was not transport, queueing, or codec reachability
- Direct tone playback is a much better bring-up primitive than a short melodic cue because it removes ambiguity about timing and envelope
- The diagnostics confirmed that backend debugging could shift from wiring/init to gain and cue-shape tuning

### What was tricky to build
- Choosing a small set of registers worth printing without turning `audio_diag` into a noisy dump of the whole codec map
- Keeping the diagnostic path reusable without letting it become part of the normal product surface

### What warrants a second pair of eyes
- Whether the selected ES8311 registers in `audio_diag` are the most useful long-term bring-up set
- Whether the direct tone path should eventually share more code with the queued cue renderer to avoid drift

### What should be done in the future
- Retune playback gain now that the backend is confirmed audible
- Recheck the cue-note balance once gain is in a usable range

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/cmd_audio_cues.c`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_backend_es8311.c`
- Validation for this step:
  - `cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab`
  - `source ../../esp-idf/export.sh`
  - `idf.py build`
  - In the REPL: `audio_diag`, `tone`, `tone 880 2000`

### Technical details
- Observed diagnostic output during bring-up:
  - `audio_initialized: yes`
  - `i2c_pins: sda=38 scl=39`
  - `i2s_pins: dout=5 din=7 ws=6 bclk=8`
  - `codec[0x31]: 0x00`
  - `codec[0x32]: 0x98`
- New manual commands:
  - `audio_diag`
  - `tone [hz] [ms]`

## Step 5: Boost Cue Playback Into An Audible Range

After the diagnostic commands proved the speaker path worked, the next change
was a deliberate gain increase so the short boot and Wi-Fi cues would actually
be noticeable. The earlier settings were technically correct but not useful in
practice because the cue envelopes disappeared at normal listening distance.

This step intentionally favored audibility over comfort. It was a bring-up
move, not the final product tuning, and it succeeded in making the boot cue
obviously audible on the target device.

### Prompt Context

**User prompt (verbatim):** "ok I heard boot! It is now too loud. Somewhere in between."

**Assistant interpretation:** The previous gain increase overshot; record that context because it explains why the next tuning step is a reduction rather than a new backend fix.

**Inferred user intent:** Find a practical middle ground where tones and cues are clearly audible without being harsh.

**Commit (code):** `c461e49` — `fix(audio): boost cue playback gain`

### What I did
- Increased the synthesized tone amplitude in `main/audio_backend_es8311.c`
- Increased the codec volume setting in `main/vendor_es8311.c`
- Rebuilt and handed the firmware back for live listening tests

### Why
- The direct tone diagnostics showed the backend worked, so louder cue playback was the shortest path to confirm that the melodic path worked too
- A temporary overshoot is acceptable during bring-up because it reveals whether the cue player is fundamentally healthy

### What worked
- The user confirmed `cue_boot` became audible after this gain increase
- The tone command and the boot cue were both now clearly present on hardware

### What didn't work
- The resulting playback level was too loud for normal use
- This was not a backend failure, but it was still a usability failure that required another tuning pass

### What I learned
- The cue path and direct tone path share enough of the backend that gain changes affect both predictably
- The project needed a midpoint, not another structural change

### What was tricky to build
- Balancing cue audibility with direct-tone comfort on hardware without a calibrated reference level

### What warrants a second pair of eyes
- Whether future tuning should expose a configurable gain constant instead of hard-coding the current values

### What should be done in the future
- Reduce both amplitude and codec volume to land between the too-quiet and too-loud extremes

### Code review instructions
- Inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_backend_es8311.c`
- Inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/vendor_es8311.c`
- Validation for this step:
  - flash the firmware
  - run `tone`
  - run `cue_boot`

### Technical details
- The louder bring-up settings were:
  - `AUDIO_TONE_AMPLITUDE 10000.0f`
  - `vendor_es8311_set_volume(100)`

## Step 6: Retune Playback Gain To A Midpoint

With the hardware path proven and the overly loud bring-up settings identified,
I pulled the gain back to a midpoint instead of continuing to change cue shape.
This keeps the fix targeted: the project already had the right plumbing, it
just needed more reasonable output levels for both direct tones and queued
cues.

This is deliberately a small tuning step. It reduces both the synthesized
sample amplitude and the codec-side volume so neither path dominates the other,
while staying above the original "too quiet to hear confidently" threshold.

### Prompt Context

**User prompt (verbatim):** "Tone also too loud."

**Assistant interpretation:** Reduce the current playback gain to a middle level that keeps cues audible but less harsh.

**Inferred user intent:** Stabilize the audio tuning now that the backend is working, without reopening the larger audio design.

**Commit (code):** `478e668` — `fix(audio): reduce playback gain`

### What I did
- Lowered `AUDIO_TONE_AMPLITUDE` in `main/audio_backend_es8311.c` from `10000.0f` to `6500.0f`
- Lowered the codec volume in `main/vendor_es8311.c` from `100` to `80`
- Rebuilt with `source ../../esp-idf/export.sh && idf.py build`

### Why
- Both `tone` and `cue_boot` were confirmed audible, so the remaining problem was straightforward loudness tuning
- Reducing both synthesis amplitude and codec volume is safer than changing only one side because it preserves headroom at both stages

### What worked
- `idf.py build` passed with the lower gain settings
- The change stayed isolated to the two audio gain constants and did not disturb the rest of the audio path

### What didn't work
- The previous loudness setting overshot the usable range on the target hardware
- Final hardware listening validation for this midpoint still needs to be confirmed after reflashing

### What I learned
- The audible working range on this speaker path is fairly narrow, so direct hardware feedback matters more than paper assumptions
- Small changes to both codec volume and synthesized amplitude are enough to move the perceived level materially

### What was tricky to build
- Picking a midpoint without overfitting to one cue or one listening distance
- Keeping the tuning change narrow so it remains easy to back out or retune later

### What warrants a second pair of eyes
- Whether `80` codec volume and `6500` sample amplitude still leave enough headroom for the success and failure cues, not just `tone` and `cue_boot`

### What should be done in the future
- Reflash and compare `tone`, `cue_boot`, `cue_success`, and `cue_failure`
- If the midpoint is still off, consider exposing a single shared gain constant for faster retuning

### Code review instructions
- Inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_backend_es8311.c`
- Inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/vendor_es8311.c`
- Validation for this step:
  - `cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab`
  - `source ../../esp-idf/export.sh`
  - `idf.py build`
  - flash and run `tone`, `cue_boot`, `cue_success`, and `cue_failure`

### Technical details
- New midpoint settings:
  - `AUDIO_TONE_AMPLITUDE 6500.0f`
  - `vendor_es8311_set_volume(80)`

## Step 7: Separate The Cue Shapes More Aggressively

Once the loudness landed in a usable range, the next problem was perceptual:
the boot cue and the Wi-Fi success cue still sounded too similar. I kept this
change strictly data-driven by only editing the cue tables, not the player or
backend behavior.

The goal here was recognizability, not musical sophistication. Boot is now a
single sustained tone, success keeps the upward motion, and failure becomes two
short beeps followed by a descending pattern.

### Prompt Context

**User prompt (verbatim):** "Ok... I can now hear the audio reasonable on boot, success, and failure. But boot and success are too similar, I can't hear a difference. Lets make boot be a single tone boot sound, success can be the going up, and failure should be like two beeps and then downward scale"

**Assistant interpretation:** Retune the cue definitions so the three event sounds are more distinct without changing the underlying playback architecture.

**Inferred user intent:** Make the event sounds immediately recognizable in real use, especially separating boot from Wi-Fi success.

**Commit (code):** `d47b269` — `fix(audio): distinguish cue shapes`

### What I did
- Added `AUDIO_NOTE_A4_HZ` to `main/audio_notes.h`
- Changed the boot cue in `main/audio_cue_player.c` to one `A4` tone lasting `500 ms`
- Left the success cue as the existing ascending `C4 -> E4 -> G4` pattern
- Changed the failure cue to:
  - two short `G4` beeps
  - then `G4 -> Eb4 -> C4`
- Rebuilt with `source ../../esp-idf/export.sh && idf.py build`

### Why
- The previous boot cue and success cue both rose through the same notes, so they were perceptually too close
- A single sustained boot tone is easier to distinguish from a three-note success arpeggio
- The failure cue benefits from a stronger rhythm marker before the descent

### What worked
- `idf.py build` passed after the cue-table edits
- The change remained fully data-driven in the cue definitions with no player/backend edits

### What didn't work
- The earlier boot cue shape was still too similar to success even after the loudness issue was fixed

### What I learned
- Once the hardware path is stable, cue identity is mostly about contour and rhythm, not just pitch selection
- Keeping the cue data in small tables makes this kind of retuning cheap and low-risk

### What was tricky to build
- Packing the failure cue into the existing short duration budget while still making the two beeps and the descending tail audible as separate ideas

### What warrants a second pair of eyes
- Whether the new failure rhythm is clear enough at the current volume and speaker size
- Whether the boot cue should eventually move to a lower or less piercing register than `A4`

### What should be done in the future
- Flash and compare `cue_boot`, `cue_success`, and `cue_failure` on hardware
- If the failure cue still feels crowded, lengthen it slightly or reduce one of the repeated `G4` segments

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_cue_player.c`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/main/audio_notes.h`
- Validation for this step:
  - `cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab`
  - `source ../../esp-idf/export.sh`
  - `idf.py build`
  - flash and run `cue_boot`, `cue_success`, and `cue_failure`

### Technical details
- Cue tables after retuning:
  - boot: `A4` for `500 ms`
  - success: `C4 -> E4 -> G4`
  - failure: `G4 beep, G4 beep, G4 -> Eb4 -> C4`

## Step 8: Distill The Working Patterns Into A Reusable Audio Playbook

With the hardware path proven and the cues retuned on-device, the next useful
artifact was not more code. It was a future-facing playbook that captures the
bring-up order, validation workflow, and debugging shortcuts that actually
worked on this kit.

I treated this as a synthesis step rather than just a doc refresh. The result
is a playbook that is still grounded in `wifi_audio_cues_lab`, but is written
to be reused for later audio-enabled projects on the same hardware family.

### Prompt Context

**User prompt (verbatim):** "ok great. Reflect on what you learned and write a playbook for future audio enabled work"

**Assistant interpretation:** Summarize the working lessons from the audio bring-up and turn them into a reusable guide for later projects.

**Inferred user intent:** Avoid repeating the same debugging path next time by preserving the practical sequence and heuristics that led to a working system.

**Commit (code):** pending

### What I did
- Expanded `wifi_audio_cues_lab/PLAYBOOK.md` from a project snapshot into a future-oriented audio bring-up playbook
- Added sections for:
  - what we learned
  - recommended bring-up order
  - audio debug workflow
  - cue design guidelines
  - suggested validation checklist
- Updated `wifi_audio_cues_lab/README.md` to reflect that hardware audio validation is complete and diagnostics commands now exist

### Why
- The recent work surfaced a repeatable debugging order: config, codec reachability, direct tone, manual cues, then event cues
- The project had already generated real hardware knowledge that would be expensive to rediscover later
- The older playbook still described outdated cue definitions and was too narrow to serve future audio work

### What worked
- The playbook now captures the highest-signal lessons from the working implementation
- The README status is now aligned with reality instead of still describing audio output as unvalidated

### What didn't work
- The original playbook still listed the old cue definitions and lacked the audio diagnostic workflow, so it was no longer an accurate guide once the project matured

### What I learned
- The most valuable documentation after hardware bring-up is procedural, not architectural
- Future audio work on this kit will go faster if the direct-tone and `audio_diag` steps are treated as mandatory checkpoints rather than optional debugging helpers

### What was tricky to build
- Writing a playbook that is reusable for future work without turning it into generic advice that ignores the very specific kit and config pitfalls we hit

### What warrants a second pair of eyes
- Whether the balance between project-specific detail and reusable guidance in `PLAYBOOK.md` feels right for future labs on adjacent hardware

### What should be done in the future
- Reuse this playbook as the starting point for any new speaker-enabled project on the AtomS3R-CAM + Atomic Echo Base kit
- If a future project diverges on transport, sample rate, or codec path, update the playbook immediately rather than letting it drift

### Code review instructions
- Start with `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/PLAYBOOK.md`
- Then inspect `/Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab/README.md`
- Validation for this step:
  - read the bring-up order and compare it against the recent debugging history
  - confirm the documented cue definitions match `main/audio_cue_player.c`

### Technical details
- New playbook sections:
  - `What We Learned`
  - `Recommended Bring-Up Order`
  - `Audio Debug Workflow`
  - `Cue Design Guidelines`
  - `Suggested Validation Checklist`

## Usage Examples

- Read this diary top-to-bottom to understand the implementation sequence
- Use the commit hashes to inspect each step independently with `git show`

## Related

- [Audio cues analysis](/Users/kball/git/embedded/esp/projects/ttmp/2026/03/22/WIFI-AUDIO-CUES-SPIKE--investigate-boot-and-wi-fi-status-audio-cues/design-doc/01-wi-fi-audio-cues-analysis.md)
