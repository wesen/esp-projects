#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_wifi.h"

typedef struct {
    bool initialized;
    bool connected;
    bool have_credentials;
    bool saved_profile;
    bool auto_connect;
    wifi_mode_t mode;
    char ssid[33];
    bool has_ip;
    uint32_t ipv4_addr;
    wifi_err_reason_t last_disconnect_reason;
} wifi_manager_status_t;

typedef enum {
    WIFI_MANAGER_EVENT_CONNECTED = 0,
    WIFI_MANAGER_EVENT_CONNECT_FAILED,
} wifi_manager_event_t;

typedef void (*wifi_manager_event_callback_t)(wifi_manager_event_t event, void *context);

esp_err_t wifi_manager_init(void);
esp_err_t wifi_manager_scan(void);
esp_err_t wifi_manager_set_credentials(const char *ssid, const char *password);
esp_err_t wifi_manager_connect(uint32_t timeout_ms, bool *connected);
esp_err_t wifi_manager_disconnect(void);
esp_err_t wifi_manager_get_status(wifi_manager_status_t *status);
esp_err_t wifi_manager_save_profile(void);
esp_err_t wifi_manager_load_profile(bool *loaded);
esp_err_t wifi_manager_clear_profile(void);
esp_err_t wifi_manager_set_autoconnect(bool enabled);
esp_err_t wifi_manager_get_autoconnect(bool *enabled);
esp_err_t wifi_manager_restore_profile(uint32_t timeout_ms, bool *loaded, bool *connected);
esp_err_t wifi_manager_set_event_callback(wifi_manager_event_callback_t callback, void *context);
