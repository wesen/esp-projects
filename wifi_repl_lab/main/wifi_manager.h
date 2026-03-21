#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_wifi.h"

typedef struct {
    bool initialized;
    bool connected;
    bool have_credentials;
    wifi_mode_t mode;
    char ssid[33];
    bool has_ip;
    uint32_t ipv4_addr;
    wifi_err_reason_t last_disconnect_reason;
} wifi_manager_status_t;

esp_err_t wifi_manager_init(void);
esp_err_t wifi_manager_scan(void);
esp_err_t wifi_manager_set_credentials(const char *ssid, const char *password);
esp_err_t wifi_manager_connect(uint32_t timeout_ms, bool *connected);
esp_err_t wifi_manager_disconnect(void);
esp_err_t wifi_manager_get_status(wifi_manager_status_t *status);
