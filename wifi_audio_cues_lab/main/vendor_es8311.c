/*
 * SPDX-FileCopyrightText: 2015-2026 Espressif Systems (Shanghai) CO LTD
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "vendor_es8311.h"

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Minimal vendored ES8311 bring-up adapted from Espressif's esp-bsp
 * `components/es8311` driver. This project only needs 16 kHz,
 * slave-mode playback for the Atomic Echo Base speaker path.
 */

#define ES8311_RESET_REG00 0x00
#define ES8311_CLK_MANAGER_REG01 0x01
#define ES8311_CLK_MANAGER_REG02 0x02
#define ES8311_CLK_MANAGER_REG03 0x03
#define ES8311_CLK_MANAGER_REG04 0x04
#define ES8311_CLK_MANAGER_REG05 0x05
#define ES8311_CLK_MANAGER_REG06 0x06
#define ES8311_CLK_MANAGER_REG07 0x07
#define ES8311_CLK_MANAGER_REG08 0x08
#define ES8311_SDPIN_REG09 0x09
#define ES8311_SDPOUT_REG0A 0x0A
#define ES8311_SYSTEM_REG0D 0x0D
#define ES8311_SYSTEM_REG0E 0x0E
#define ES8311_SYSTEM_REG12 0x12
#define ES8311_SYSTEM_REG13 0x13
#define ES8311_SYSTEM_REG14 0x14
#define ES8311_ADC_REG17 0x17
#define ES8311_ADC_REG1C 0x1C
#define ES8311_DAC_REG31 0x31
#define ES8311_DAC_REG32 0x32
#define ES8311_DAC_REG37 0x37

typedef struct {
    i2c_port_t i2c_port;
    uint16_t device_address;
    bool initialized;
} vendor_es8311_state_t;

static const char *TAG = "vendor_es8311";
static vendor_es8311_state_t s_state;

static esp_err_t es8311_write_reg(uint8_t reg_addr, uint8_t value)
{
    const uint8_t buffer[2] = { reg_addr, value };
    return i2c_master_write_to_device(
        s_state.i2c_port,
        s_state.device_address,
        buffer,
        sizeof(buffer),
        pdMS_TO_TICKS(1000));
}

static esp_err_t es8311_read_reg(uint8_t reg_addr, uint8_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return i2c_master_write_read_device(
        s_state.i2c_port,
        s_state.device_address,
        &reg_addr,
        sizeof(reg_addr),
        value,
        1,
        pdMS_TO_TICKS(1000));
}

static esp_err_t configure_clock_tree(int sample_rate_hz)
{
    uint8_t regv = 0;

    if (sample_rate_hz != 16000) {
        return ESP_ERR_INVALID_ARG;
    }

    /*
     * The Atomic Echo Base routes the codec without a dedicated MCLK pin.
     * Match M5Stack's library: source the internal clock from BCLK and use
     * 32-bit I2S framing so BCLK runs at 1.024 MHz for 16 kHz stereo.
     */
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG01, 0xBF), TAG, "set clock source failed");

    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_CLK_MANAGER_REG02, &regv), TAG, "read reg02 failed");
    regv &= 0x07;
    regv |= (0x01 - 1) << 5;
    regv |= (0x02 << 3);
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG02, regv), TAG, "write reg02 failed");

    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG03, 0x10), TAG, "write reg03 failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG04, 0x10), TAG, "write reg04 failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG05, 0x00), TAG, "write reg05 failed");

    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_CLK_MANAGER_REG06, &regv), TAG, "read reg06 failed");
    regv &= 0xE0;
    regv |= 0x03;
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG06, regv), TAG, "write reg06 failed");

    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_CLK_MANAGER_REG07, &regv), TAG, "read reg07 failed");
    regv &= 0xC0;
    regv |= 0x00;
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG07, regv), TAG, "write reg07 failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_CLK_MANAGER_REG08, 0xFF), TAG, "write reg08 failed");
    return ESP_OK;
}

static esp_err_t configure_serial_port(void)
{
    uint8_t reg00 = 0;
    uint8_t reg31 = 0;

    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_RESET_REG00, &reg00), TAG, "read reset reg failed");
    reg00 &= 0xBF;
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_RESET_REG00, reg00), TAG, "write reset reg failed");

    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SDPIN_REG09, 0x10), TAG, "write sdpin failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SDPOUT_REG0A, 0x10), TAG, "write sdpout failed");

    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SYSTEM_REG0D, 0x01), TAG, "power analog failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SYSTEM_REG0E, 0x02), TAG, "enable pga failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SYSTEM_REG12, 0x00), TAG, "power dac failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SYSTEM_REG13, 0x10), TAG, "enable hp drive failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_ADC_REG1C, 0x6A), TAG, "configure adc eq failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_DAC_REG37, 0x08), TAG, "configure dac eq failed");

    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_ADC_REG17, 0xC8), TAG, "set adc gain failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_SYSTEM_REG14, 0x1A), TAG, "configure mic path failed");

    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_DAC_REG31, &reg31), TAG, "read dac mute failed");
    reg31 &= ~(BIT(6) | BIT(5));
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_DAC_REG31, reg31), TAG, "unmute dac failed");
    return ESP_OK;
}

esp_err_t vendor_es8311_init(const vendor_es8311_config_t *config, int sample_rate_hz, int mclk_hz)
{
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_state.initialized) {
        return ESP_OK;
    }

    s_state.i2c_port = config->i2c_port;
    s_state.device_address = config->device_address;

    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_RESET_REG00, 0x1F), TAG, "reset start failed");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_RESET_REG00, 0x00), TAG, "reset clear failed");
    ESP_RETURN_ON_ERROR(es8311_write_reg(ES8311_RESET_REG00, 0x80), TAG, "power on failed");

    if (mclk_hz != 0 && mclk_hz != 1024000) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(configure_clock_tree(sample_rate_hz), TAG, "clock config failed");
    ESP_RETURN_ON_ERROR(configure_serial_port(), TAG, "serial config failed");
    ESP_RETURN_ON_ERROR(vendor_es8311_set_volume(100), TAG, "set volume failed");

    s_state.initialized = true;
    ESP_LOGI(TAG, "initialized ES8311 at 0x%02x", config->device_address);
    return ESP_OK;
}

esp_err_t vendor_es8311_set_volume(int volume_percent)
{
    if (volume_percent < 0) {
        volume_percent = 0;
    } else if (volume_percent > 100) {
        volume_percent = 100;
    }

    uint8_t reg_value = 0;
    if (volume_percent > 0) {
        reg_value = (uint8_t)(((volume_percent * 256) / 100) - 1);
    }
    return es8311_write_reg(ES8311_DAC_REG32, reg_value);
}

esp_err_t vendor_es8311_set_mute(bool muted)
{
    uint8_t reg31 = 0;
    ESP_RETURN_ON_ERROR(es8311_read_reg(ES8311_DAC_REG31, &reg31), TAG, "read dac mute failed");
    if (muted) {
        reg31 |= BIT(6) | BIT(5);
    } else {
        reg31 &= ~(BIT(6) | BIT(5));
    }
    return es8311_write_reg(ES8311_DAC_REG31, reg31);
}

esp_err_t vendor_es8311_read_register(uint8_t reg_addr, uint8_t *value)
{
    return es8311_read_reg(reg_addr, value);
}
