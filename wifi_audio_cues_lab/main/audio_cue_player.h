#pragma once

#include "esp_err.h"

typedef enum {
    AUDIO_CUE_BOOT = 0,
    AUDIO_CUE_WIFI_SUCCESS,
    AUDIO_CUE_WIFI_FAILURE,
} audio_cue_id_t;

esp_err_t audio_cue_player_init(void);
esp_err_t audio_cue_player_enqueue(audio_cue_id_t cue_id);
const char *audio_cue_player_name(audio_cue_id_t cue_id);
