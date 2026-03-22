#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

esp_err_t audio_backend_es8311_init(void);
esp_err_t audio_backend_es8311_play_frequency(float frequency_hz, uint32_t duration_ms);
bool audio_backend_es8311_is_initialized(void);
esp_err_t audio_backend_es8311_print_diagnostics(void);
