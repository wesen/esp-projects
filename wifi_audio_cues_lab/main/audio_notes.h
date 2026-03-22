#pragma once

#include <stdint.h>

typedef struct {
    float frequency_hz;
    uint16_t duration_ms;
} audio_note_step_t;

#define AUDIO_NOTE_C4_HZ 261.63f
#define AUDIO_NOTE_EB4_HZ 311.13f
#define AUDIO_NOTE_E4_HZ 329.63f
#define AUDIO_NOTE_G4_HZ 392.00f
#define AUDIO_NOTE_A4_HZ 440.00f
#define AUDIO_NOTE_REST_HZ 0.0f
