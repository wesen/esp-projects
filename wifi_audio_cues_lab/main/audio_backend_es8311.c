/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "audio_backend_es8311.h"

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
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
#define AUDIO_TONE_AMPLITUDE 6500.0f
#define AUDIO_ATTACK_RELEASE_MS 4
#define AUDIO_BUFFER_FRAMES 128

/*
 * AtomS3R-CAM AI Chatbot kit + Atomic Echo Base pin map.
 * This differs from the standalone Atom EchoS3R board.
 */
#define AUDIO_I2C_SDA GPIO_NUM_38
#define AUDIO_I2C_SCL GPIO_NUM_39
#define AUDIO_I2S_BCLK GPIO_NUM_8
#define AUDIO_I2S_WS GPIO_NUM_6
#define AUDIO_I2S_DOUT GPIO_NUM_5
#define AUDIO_I2S_DIN GPIO_NUM_7

#define AUDIO_IO_EXPANDER_ADDR 0x43
#define AUDIO_IO_EXPANDER_REG_IO_PP 0x07
#define AUDIO_IO_EXPANDER_REG_IO_DIR 0x03
#define AUDIO_IO_EXPANDER_REG_IO_OUT 0x05
#define AUDIO_IO_EXPANDER_REG_IO_PULLUP 0x0D

static const char *TAG = "audio_backend";

typedef struct {
    bool initialized;
    i2s_chan_handle_t tx_handle;
} audio_backend_state_t;

static audio_backend_state_t s_state;

static esp_err_t write_i2c_register(uint8_t device_address, uint8_t reg_addr, uint8_t value)
{
    const uint8_t buffer[2] = { reg_addr, value };
    return i2c_master_write_to_device(
        AUDIO_I2C_PORT,
        device_address,
        buffer,
        sizeof(buffer),
        pdMS_TO_TICKS(1000));
}

static esp_err_t read_i2c_register(uint8_t device_address, uint8_t reg_addr, uint8_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return i2c_master_write_read_device(
        AUDIO_I2C_PORT,
        device_address,
        &reg_addr,
        sizeof(reg_addr),
        value,
        1,
        pdMS_TO_TICKS(1000));
}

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
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = AUDIO_I2S_BCLK,
            .ws = AUDIO_I2S_WS,
            .dout = AUDIO_I2S_DOUT,
            .din = AUDIO_I2S_DIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_config.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT;

    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_state.tx_handle, &std_config), TAG, "init std mode failed");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_state.tx_handle), TAG, "enable tx channel failed");
    return ESP_OK;
}

static esp_err_t initialize_output_expander(void)
{
    /*
     * The Atomic Echo Base uses a PI4IOE5V6408 I/O expander to gate mute and
     * related output control. Mirror the bring-up sequence from M5Stack's
     * Echo Base library and leave the output unmuted.
     */
    ESP_RETURN_ON_ERROR(
        write_i2c_register(AUDIO_IO_EXPANDER_ADDR, AUDIO_IO_EXPANDER_REG_IO_PP, 0x00),
        TAG,
        "configure expander push-pull failed");
    ESP_RETURN_ON_ERROR(
        write_i2c_register(AUDIO_IO_EXPANDER_ADDR, AUDIO_IO_EXPANDER_REG_IO_PULLUP, 0xFF),
        TAG,
        "configure expander pullups failed");
    ESP_RETURN_ON_ERROR(
        write_i2c_register(AUDIO_IO_EXPANDER_ADDR, AUDIO_IO_EXPANDER_REG_IO_DIR, 0x6F),
        TAG,
        "configure expander directions failed");
    ESP_RETURN_ON_ERROR(
        write_i2c_register(AUDIO_IO_EXPANDER_ADDR, AUDIO_IO_EXPANDER_REG_IO_OUT, 0xFF),
        TAG,
        "unmute output path failed");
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

    ESP_RETURN_ON_ERROR(install_i2c(), TAG, "install i2c failed");
    ESP_RETURN_ON_ERROR(initialize_output_expander(), TAG, "init output expander failed");
    ESP_RETURN_ON_ERROR(install_i2s(), TAG, "install i2s failed");
    ESP_RETURN_ON_ERROR(vendor_es8311_init(&codec_config, AUDIO_SAMPLE_RATE_HZ, 1024000), TAG, "init codec failed");
    ESP_RETURN_ON_ERROR(vendor_es8311_set_mute(false), TAG, "unmute codec failed");

    s_state.initialized = true;
    ESP_LOGI(TAG, "audio backend ready");
    return ESP_OK;
}

esp_err_t audio_backend_es8311_play_frequency(float frequency_hz, uint32_t duration_ms)
{
    int32_t buffer[AUDIO_BUFFER_FRAMES * 2];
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
                int32_t pcm = ((int32_t)sample) << 16;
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

bool audio_backend_es8311_is_initialized(void)
{
    return s_state.initialized;
}

esp_err_t audio_backend_es8311_play_pcm_buffer(const int16_t *samples, size_t count)
{
    if (!s_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (samples == NULL || count == 0) {
        return ESP_OK;
    }

    size_t bytes_written = 0;
    size_t frames_remaining = count;
    const uint32_t total_frames = count;
    const uint32_t ramp_frames = (AUDIO_SAMPLE_RATE_HZ * AUDIO_ATTACK_RELEASE_MS) / 1000;

    while (frames_remaining > 0) {
        uint32_t chunk_frames = frames_remaining > AUDIO_BUFFER_FRAMES ? AUDIO_BUFFER_FRAMES : frames_remaining;
        /* buffer is sized for stereo frames (2 × int32 per frame) */
        int32_t buffer[AUDIO_BUFFER_FRAMES * 2];
        memset(buffer, 0, sizeof(buffer));

        for (uint32_t i = 0; i < chunk_frames; ++i) {
            uint32_t frame_index = total_frames - frames_remaining + i;

            /* Envelope: ramp up on first ramp_frames, ramp down on last ramp_frames */
            float envelope = 1.0f;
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

            /* Mono sample upmixed to stereo: L = R = mono */
            int32_t mono_sample = (int32_t)samples[frame_index];
            int32_t pcm = (int32_t)((float)mono_sample * envelope);
            /* I2S slot is 32-bit; upper 16 bits hold the signed 16-bit sample */
            buffer[i * 2]     = pcm << 16;
            buffer[i * 2 + 1] = pcm << 16;
        }

        ESP_RETURN_ON_ERROR(
            i2s_channel_write(s_state.tx_handle, buffer, chunk_frames * sizeof(buffer[0]) * 2, &bytes_written, portMAX_DELAY),
            TAG,
            "write PCM failed");
        frames_remaining -= chunk_frames;
    }

    return ESP_OK;
}

esp_err_t audio_backend_es8311_print_diagnostics(void)
{
    static const uint8_t codec_registers[] = {
        0x00, 0x01, 0x09, 0x0A, 0x0D, 0x0E, 0x12, 0x13, 0x14, 0x31, 0x32, 0x37
    };
    static const uint8_t expander_registers[] = {
        AUDIO_IO_EXPANDER_REG_IO_DIR, AUDIO_IO_EXPANDER_REG_IO_OUT, AUDIO_IO_EXPANDER_REG_IO_PP, AUDIO_IO_EXPANDER_REG_IO_PULLUP
    };
    uint8_t value = 0;

    printf("audio_initialized: %s\n", s_state.initialized ? "yes" : "no");
    printf("i2c_pins: sda=%d scl=%d\n", AUDIO_I2C_SDA, AUDIO_I2C_SCL);
    printf("i2s_pins: dout=%d din=%d ws=%d bclk=%d\n", AUDIO_I2S_DOUT, AUDIO_I2S_DIN, AUDIO_I2S_WS, AUDIO_I2S_BCLK);

    for (size_t i = 0; i < sizeof(expander_registers); ++i) {
        esp_err_t err = read_i2c_register(AUDIO_IO_EXPANDER_ADDR, expander_registers[i], &value);
        if (err != ESP_OK) {
            printf("expander[0x%02x]: read failed: %s\n", expander_registers[i], esp_err_to_name(err));
        } else {
            printf("expander[0x%02x]: 0x%02x\n", expander_registers[i], value);
        }
    }

    for (size_t i = 0; i < sizeof(codec_registers); ++i) {
        esp_err_t err = vendor_es8311_read_register(codec_registers[i], &value);
        if (err != ESP_OK) {
            printf("codec[0x%02x]: read failed: %s\n", codec_registers[i], esp_err_to_name(err));
        } else {
            printf("codec[0x%02x]: 0x%02x\n", codec_registers[i], value);
        }
    }

    return ESP_OK;
}
