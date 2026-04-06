---
title: Existing Firmware Architecture Reference
doc_type: reference
topics: embedded, audio, wifi
intent: long-term
status: active
created: 2026-04-05
source_files:
  - /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/repl_main.c
  - /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_cue_player.c
  - /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_backend_es8311.c
  - /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/vendor_es8311.c
  - /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/wifi_manager.c
---

# Existing Firmware Architecture Reference

This document summarizes the architecture of the existing `wifi_audio_cues_lab` firmware that the TTS version will build upon.

## Source Files

All files live under:
`/home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/`

| File | Role | Lines |
|------|------|-------|
| `repl_main.c` | Entry point: NVS init, audio init, boot cue, Wi-Fi restore, REPL | ~80 |
| `wifi_manager.c` / `.h` | Wi-Fi STA lifecycle, NVS persistence, event callback | ~400 |
| `cmd_wifi_lab.c` / `.h` | REPL Wi-Fi commands (scan, join, status, save, etc.) | ~300 |
| `audio_cue_player.c` / `.h` | Data-driven cue definitions, circular queue, playback task | ~200 |
| `audio_backend_es8311.c` / `.h` | I2C, I2S, expander unmute, sine wave generation | ~250 |
| `vendor_es8311.c` / `.h` | Minimal vendored ES8311 codec register driver | ~200 |
| `audio_notes.h` | Note frequency constants (C4, E4, G4, A4, Eb4) | ~15 |
| `cmd_audio_cues.c` / `.h` | REPL audio commands (cue_boot, tone, audio_diag) | ~120 |

## Audio Pipeline (Current)

```
Cue event
  → audio_cue_player_enqueue(cue_id)
  → Circular queue (capacity 8, pending-only dedup)
  → FreeRTOS task wakes via xTaskNotifyGive
  → Iterates note_step_t array for that cue
  → For each step: audio_backend_es8311_play_frequency(hz, ms)
  → Sine wave generation in software (phase accumulator)
  → PCM samples written to I2S TX channel (16 kHz, 32-bit stereo)
  → ES8311 DAC → NS4150B amplifier → onboard speaker
```

## Key Types

```c
// audio_cue_player.h
typedef enum {
    AUDIO_CUE_BOOT = 0,
    AUDIO_CUE_WIFI_SUCCESS,
    AUDIO_CUE_WIFI_FAILURE,
} audio_cue_id_t;

// audio_notes.h
typedef struct {
    float frequency_hz;   // 0.0 = rest
    uint16_t duration_ms;
} audio_note_step_t;

// wifi_manager.h
typedef enum {
    WIFI_MANAGER_EVENT_CONNECTED = 0,
    WIFI_MANAGER_EVENT_CONNECT_FAILED,
} wifi_manager_event_t;

typedef void (*wifi_manager_event_callback_t)(wifi_manager_event_t event, void *context);
```

## Audio Backend API (to be extended)

```c
// Current API (sine wave only)
esp_err_t audio_backend_es8311_init(void);
esp_err_t audio_backend_es8311_play_frequency(float frequency_hz, uint32_t duration_ms);
bool audio_backend_es8311_is_initialized(void);
esp_err_t audio_backend_es8311_print_diagnostics(void);
```

The TTS firmware will add a new function to the backend for playing raw PCM buffers:

```c
// New API (to be added)
esp_err_t audio_backend_es8311_play_pcm(const int16_t *pcm_data, size_t sample_count);
```

## Hardware Pin Map

AtomS3R-CAM + Atomic Echo Base:

| Function | GPIO | Peripheral |
|----------|------|------------|
| I2C SDA | 38 | ES8311 codec + PI4IOE5V6408 expander |
| I2C SCL | 39 | ES8311 codec + PI4IOE5V6408 expander |
| I2S DOUT | 5 | Audio data to codec |
| I2S WS | 6 | Word select |
| I2S BCLK | 8 | Bit clock |
| I2S DIN | 7 | Audio data from codec (unused for playback) |

## I2S Configuration

```c
#define AUDIO_SAMPLE_RATE_HZ 16000
// Standard Philips mode, 32-bit slot width, stereo
// Sine wave samples are duplicated to both L and R channels:
//   buffer[i * 2] = pcm;     // Left
//   buffer[i * 2 + 1] = pcm; // Right
```

This means PCM data from ElevenLabs (16 kHz, 16-bit mono) needs to be:
1. Up-scaled from 16-bit to 32-bit (shift left by 16)
2. Duplicated to both stereo channels
