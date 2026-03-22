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
    - Path: wifi_audio_cues_lab/README.md
      Note: Project-level intent and status for the new lab
    - Path: wifi_audio_cues_lab/main/repl_main.c
      Note: REPL identity updated for the new project
ExternalSources: []
Summary: |
    Step-by-step implementation diary for `wifi_audio_cues_lab`, covering the
    vendored audio approach, Wi-Fi cue integration, build/test outcomes, and
    review guidance.
LastUpdated: 2026-03-22T12:42:00-07:00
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

## Usage Examples

- Read this diary top-to-bottom to understand the implementation sequence
- Use the commit hashes to inspect each step independently with `git show`

## Related

- [Audio cues analysis](/Users/kball/git/embedded/esp/projects/ttmp/2026/03/22/WIFI-AUDIO-CUES-SPIKE--investigate-boot-and-wi-fi-status-audio-cues/design-doc/01-wi-fi-audio-cues-analysis.md)
