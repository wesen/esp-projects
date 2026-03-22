#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c.h"
#include "esp_err.h"

#define VENDOR_ES8311_ADDRESS_0 0x18u

typedef struct {
    i2c_port_t i2c_port;
    uint16_t device_address;
} vendor_es8311_config_t;

esp_err_t vendor_es8311_init(const vendor_es8311_config_t *config, int sample_rate_hz, int mclk_hz);
esp_err_t vendor_es8311_set_volume(int volume_percent);
esp_err_t vendor_es8311_set_mute(bool muted);
esp_err_t vendor_es8311_read_register(uint8_t reg_addr, uint8_t *value);
