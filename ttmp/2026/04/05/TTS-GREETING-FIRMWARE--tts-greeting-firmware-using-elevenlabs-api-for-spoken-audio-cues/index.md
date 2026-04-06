---
Title: TTS greeting firmware using ElevenLabs API for spoken audio cues
Ticket: TTS-GREETING-FIRMWARE
Status: active
Topics:
    - audio
    - embedded
    - tts
    - cloud-api
    - wifi
DocType: index
Intent: long-term
Owners: []
RelatedFiles:
    - Path: wifi_audio_cues_lab/PLAYBOOK.md
      Note: Hardware bring-up playbook
    - Path: wifi_audio_cues_lab/main/audio_backend_es8311.c
      Note: I2C
    - Path: wifi_audio_cues_lab/main/audio_cue_player.c
      Note: Cue definitions
    - Path: wifi_audio_cues_lab/main/audio_notes.h
      Note: Note frequency constants
    - Path: wifi_audio_cues_lab/main/cmd_audio_cues.c
      Note: Existing REPL audio commands
    - Path: wifi_audio_cues_lab/main/repl_main.c
      Note: App entry point
    - Path: wifi_audio_cues_lab/main/vendor_es8311.c
      Note: Minimal vendored ES8311 codec driver
    - Path: wifi_audio_cues_lab/main/wifi_manager.c
      Note: Wi-Fi station lifecycle
    - Path: wifi_audio_cues_lab/sdkconfig.defaults
      Note: ESP32-S3 target
ExternalSources: []
Summary: ""
LastUpdated: 2026-04-05T14:19:07.488267546-04:00
WhatFor: ""
WhenToUse: ""
---


# TTS greeting firmware using ElevenLabs API for spoken audio cues

## Overview

<!-- Provide a brief overview of the ticket, its goals, and current status -->

## Key Links

- **Related Files**: See frontmatter RelatedFiles field
- **External Sources**: See frontmatter ExternalSources field

## Status

Current status: **active**

## Topics

- audio
- embedded
- tts
- cloud-api
- wifi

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
