/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "audio_backend_es8311.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_log.h"

#include "vendor_es8311.h"

#define AUDIO_I2C_PORT I2C_NUM_0
#define AUDIO_I2S_PORT I2S_NUM_0
#define AUDIO_SAMPLE_RATE_HZ 16000
#define AUDIO_MCLK_MULTIPLE I2S_MCLK_MULTIPLE_256
#define AUDIO_MCLK_HZ (AUDIO_SAMPLE_RATE_HZ * 256)
#define AUDIO_TONE_AMPLITUDE 2200.0f
#define AUDIO_ATTACK_RELEASE_MS 8
#define AUDIO_BUFFER_FRAMES 128

#define AUDIO_I2C_SDA GPIO_NUM_45
#define AUDIO_I2C_SCL GPIO_NUM_0
#define AUDIO_I2S_MCLK GPIO_NUM_11
#define AUDIO_I2S_BCLK GPIO_NUM_17
#define AUDIO_I2S_WS GPIO_NUM_3
#define AUDIO_I2S_DOUT GPIO_NUM_48
#define AUDIO_AMP_ENABLE GPIO_NUM_18

static const char *TAG = "audio_backend";

typedef struct {
    bool initialized;
    i2s_chan_handle_t tx_handle;
} audio_backend_state_t;

static audio_backend_state_t s_state;

static esp_err_t install_i2c(void)
{
    const i2c_config_t config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = AUDIO_I2C_SDA,
        .scl_io_num = AUDIO_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000,
    };

    esp_err_t err = i2c_param_config(AUDIO_I2C_PORT, &config);
    if (err != ESP_OK) {
        return err;
    }

    err = i2c_driver_install(AUDIO_I2C_PORT, config.mode, 0, 0, 0);
    if (err == ESP_ERR_INVALID_STATE) {
        return ESP_OK;
    }
    return err;
}

static esp_err_t install_i2s(void)
{
    i2s_chan_config_t channel_config = I2S_CHANNEL_DEFAULT_CONFIG(AUDIO_I2S_PORT, I2S_ROLE_MASTER);
    channel_config.auto_clear = true;

    ESP_RETURN_ON_ERROR(i2s_new_channel(&channel_config, &s_state.tx_handle, NULL), TAG, "create i2s channel failed");

    i2s_std_config_t std_config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE_HZ),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = AUDIO_I2S_MCLK,
            .bclk = AUDIO_I2S_BCLK,
            .ws = AUDIO_I2S_WS,
            .dout = AUDIO_I2S_DOUT,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_config.clk_cfg.mclk_multiple = AUDIO_MCLK_MULTIPLE;

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_state.tx_handle, &std_config), TAG, "init std mode failed");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_state.tx_handle), TAG, "enable tx channel failed");
    return ESP_OK;
}

static esp_err_t enable_amplifier(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = BIT64(AUDIO_AMP_ENABLE),
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    ESP_RETURN_ON_ERROR(gpio_config(&config), TAG, "configure amp enable pin failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(AUDIO_AMP_ENABLE, 1), TAG, "enable amplifier failed");
    return ESP_OK;
}

esp_err_t audio_backend_es8311_init(void)
{
    vendor_es8311_config_t codec_config = {
        .i2c_port = AUDIO_I2C_PORT,
        .device_address = VENDOR_ES8311_ADDRESS_0,
    };

    if (s_state.initialized) {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(enable_amplifier(), TAG, "amp setup failed");
    ESP_RETURN_ON_ERROR(install_i2c(), TAG, "install i2c failed");
    ESP_RETURN_ON_ERROR(install_i2s(), TAG, "install i2s failed");
    ESP_RETURN_ON_ERROR(vendor_es8311_init(&codec_config, AUDIO_SAMPLE_RATE_HZ, AUDIO_MCLK_HZ), TAG, "init codec failed");
    ESP_RETURN_ON_ERROR(vendor_es8311_set_mute(false), TAG, "unmute codec failed");

    s_state.initialized = true;
    ESP_LOGI(TAG, "audio backend ready");
    return ESP_OK;
}

esp_err_t audio_backend_es8311_play_frequency(float frequency_hz, uint32_t duration_ms)
{
    int16_t buffer[AUDIO_BUFFER_FRAMES * 2];
    size_t bytes_written = 0;
    uint32_t frames_remaining = (AUDIO_SAMPLE_RATE_HZ * duration_ms) / 1000;
    uint32_t total_frames = frames_remaining;
    float phase = 0.0f;

    if (!s_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (frames_remaining == 0) {
        return ESP_OK;
    }

    while (frames_remaining > 0) {
        uint32_t chunk_frames = frames_remaining > AUDIO_BUFFER_FRAMES ? AUDIO_BUFFER_FRAMES : frames_remaining;
        memset(buffer, 0, sizeof(buffer));

        if (frequency_hz > 0.0f) {
            for (uint32_t i = 0; i < chunk_frames; ++i) {
                uint32_t frame_index = total_frames - frames_remaining + i;
                float envelope = 1.0f;
                uint32_t ramp_frames = (AUDIO_SAMPLE_RATE_HZ * AUDIO_ATTACK_RELEASE_MS) / 1000;
                if (ramp_frames > 0 && frame_index < ramp_frames) {
                    envelope = (float)frame_index / (float)ramp_frames;
                }
                if (ramp_frames > 0 && frame_index + ramp_frames > total_frames) {
                    uint32_t release_index = total_frames - frame_index;
                    float release = (float)release_index / (float)ramp_frames;
                    if (release < envelope) {
                        envelope = release;
                    }
                }

                float sample = sinf(phase) * AUDIO_TONE_AMPLITUDE * envelope;
                int16_t pcm = (int16_t)sample;
                buffer[i * 2] = pcm;
                buffer[i * 2 + 1] = pcm;
                phase += (2.0f * (float)M_PI * frequency_hz) / (float)AUDIO_SAMPLE_RATE_HZ;
                if (phase > (2.0f * (float)M_PI)) {
                    phase -= (2.0f * (float)M_PI);
                }
            }
        }

        ESP_RETURN_ON_ERROR(
            i2s_channel_write(s_state.tx_handle, buffer, chunk_frames * sizeof(buffer[0]) * 2, &bytes_written, portMAX_DELAY),
            TAG,
            "write audio failed");
        frames_remaining -= chunk_frames;
    }

    return ESP_OK;
}
