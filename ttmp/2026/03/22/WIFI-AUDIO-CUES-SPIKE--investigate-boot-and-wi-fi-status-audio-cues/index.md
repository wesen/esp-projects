---
Title: Investigate boot and Wi-Fi status audio cues
Ticket: WIFI-AUDIO-CUES-SPIKE
Status: active
Topics:
    - embedded
    - wifi
    - audio
DocType: index
Intent: long-term
Owners: []
RelatedFiles:
    - Path: /Users/kball/git/embedded/esp/projects/wifi_repl_lab/main/wifi_manager.c
      Note: Existing Wi-Fi lifecycle and event handling that can trigger cues
    - Path: /Users/kball/git/embedded/esp/esp-idf/examples/wifi/getting_started/station/main/station_example_main.c
      Note: Canonical STA success and failure event flow
    - Path: /Users/kball/git/embedded/esp/esp-idf/examples/peripherals/i2s/i2s_basic/i2s_pdm/main/i2s_pdm_tx.c
      Note: Example of generated musical note playback on ESP32-S3-class targets
    - Path: /Users/kball/git/embedded/esp/esp-idf/examples/peripherals/i2s/i2s_codec/i2s_es8311/main/i2s_es8311_example.c
      Note: Codec-based mic plus output reference when hardware supports it
ExternalSources:
    - https://shop.m5stack.com/products/atoms3r-cam-ai-chatbot-kit-8mb-psram
    - https://docs.m5stack.com/en/core/AtomS3R-CAM%20AI%20Chatbot
    - https://docs.m5stack.com/en/core/Atom_EchoS3R
Summary: |
    Research ticket for a new ESP32-S3 sample project that plays short audio
    cues on boot and on Wi-Fi success or failure, with analysis focused on
    feasible output paths and the ESP-IDF examples available in the workspace.
LastUpdated: 2026-03-22T12:49:00-07:00
WhatFor: |
    Determine how to approach a cue-playing Wi-Fi lab project on the confirmed
    AtomS3R-CAM AI Chatbot kit hardware.
WhenToUse: |
    Use this ticket when deciding how to build a `wifi_audio_cues_lab` project
    or when checking which ESP-IDF examples are relevant to audio cue output.
---

# Investigate boot and Wi-Fi status audio cues

## Overview

This ticket investigates a new project that reuses the current ESP32-S3 Wi-Fi
REPL flow and adds short audible cues for boot, successful Wi-Fi connection,
and failed connection attempts.

The core finding so far is that the Wi-Fi event side is straightforward to
reuse, and the hardware question is now resolved: the M5Stack AtomS3R-CAM AI
Chatbot kit includes the Atom EchoS3R audio base with `ES8311` codec,
`NS4150B` amplifier, microphone, and onboard speaker. That makes codec-backed
sample playback the primary implementation path for this project.

## Key Links

- **Related Files**: See frontmatter RelatedFiles field
- **External Sources**: See frontmatter ExternalSources field

## Status

Current status: **active**

## Topics

- embedded
- wifi
- audio

## Tasks

See [tasks.md](./tasks.md) for the current task list.

## Changelog

See [changelog.md](./changelog.md) for recent changes and decisions.

## Structure

- design/ - Architecture and design documents
- reference/ - Prompt packs, API contracts, context summaries
- playbooks/ - Command sequences and test procedures
- scripts/ - Temporary code and tooling
- various/ - Working notes and research
- archive/ - Deprecated or reference-only artifacts
