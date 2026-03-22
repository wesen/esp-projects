#include "wifi_manager.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/ip4_addr.h"
#include "nvs.h"

#define WIFI_MANAGER_CONNECTED_BIT BIT0
#define WIFI_MANAGER_FAILED_BIT BIT1

#define WIFI_MANAGER_CONNECT_RETRIES 3
#define WIFI_MANAGER_PROFILE_VERSION 1

static const char *NVS_NAMESPACE = "wifi_repl";
static const char *NVS_KEY_VERSION = "version";
static const char *NVS_KEY_SSID = "ssid";
static const char *NVS_KEY_PASSWORD = "password";
static const char *NVS_KEY_AUTOCONNECT = "auto_conn";

static const char *TAG = "wifi_manager";

typedef struct {
    bool initialized;
    bool connect_in_progress;
    bool connected;
    bool have_credentials;
    bool profile_saved;
    bool auto_connect;
    int retry_count;
    EventGroupHandle_t event_group;
    esp_netif_t *sta_netif;
    char ssid[sizeof(((wifi_sta_config_t *)0)->ssid)];
    char password[sizeof(((wifi_sta_config_t *)0)->password)];
    esp_ip4_addr_t ipv4_addr;
    wifi_err_reason_t last_disconnect_reason;
    wifi_manager_event_callback_t event_callback;
    void *event_callback_context;
} wifi_manager_state_t;

static wifi_manager_state_t s_state;

static void notify_manager_event(wifi_manager_event_t event)
{
    if (s_state.event_callback != NULL) {
        s_state.event_callback(event, s_state.event_callback_context);
    }
}

static const char *authmode_to_string(wifi_auth_mode_t authmode)
{
    switch (authmode) {
    case WIFI_AUTH_OPEN:
        return "OPEN";
    case WIFI_AUTH_WEP:
        return "WEP";
    case WIFI_AUTH_WPA_PSK:
        return "WPA_PSK";
    case WIFI_AUTH_WPA2_PSK:
        return "WPA2_PSK";
    case WIFI_AUTH_WPA_WPA2_PSK:
        return "WPA_WPA2_PSK";
    case WIFI_AUTH_WPA2_ENTERPRISE:
        return "WPA2_ENTERPRISE";
    case WIFI_AUTH_WPA3_PSK:
        return "WPA3_PSK";
    case WIFI_AUTH_WPA2_WPA3_PSK:
        return "WPA2_WPA3_PSK";
    case WIFI_AUTH_WAPI_PSK:
        return "WAPI_PSK";
    default:
        return "UNKNOWN";
    }
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *event = (wifi_event_sta_disconnected_t *)event_data;
        s_state.connected = false;
        s_state.ipv4_addr.addr = 0;
        s_state.last_disconnect_reason = event->reason;
        xEventGroupClearBits(s_state.event_group, WIFI_MANAGER_CONNECTED_BIT);

        if (s_state.connect_in_progress && s_state.retry_count < WIFI_MANAGER_CONNECT_RETRIES) {
            s_state.retry_count++;
            ESP_LOGI(TAG, "retrying connect to '%s' (%d/%d)",
                     s_state.ssid, s_state.retry_count, WIFI_MANAGER_CONNECT_RETRIES);
            esp_wifi_connect();
            return;
        }

        xEventGroupSetBits(s_state.event_group, WIFI_MANAGER_FAILED_BIT);
        if (s_state.connect_in_progress) {
            notify_manager_event(WIFI_MANAGER_EVENT_CONNECT_FAILED);
        }
        ESP_LOGI(TAG, "station disconnected, reason=%d", event->reason);
        return;
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        s_state.connected = true;
        s_state.connect_in_progress = false;
        s_state.retry_count = 0;
        s_state.ipv4_addr = event->ip_info.ip;
        xEventGroupClearBits(s_state.event_group, WIFI_MANAGER_FAILED_BIT);
        xEventGroupSetBits(s_state.event_group, WIFI_MANAGER_CONNECTED_BIT);
        notify_manager_event(WIFI_MANAGER_EVENT_CONNECTED);
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
    }
}

static esp_err_t ensure_wifi_mode_sta(void)
{
    wifi_mode_t mode = WIFI_MODE_NULL;
    ESP_ERROR_CHECK(esp_wifi_get_mode(&mode));
    if (mode != WIFI_MODE_STA) {
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    }
    return ESP_OK;
}

static esp_err_t open_nvs_handle(nvs_open_mode_t mode, nvs_handle_t *handle)
{
    if (handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return nvs_open(NVS_NAMESPACE, mode, handle);
}

static esp_err_t read_nvs_string(nvs_handle_t handle, const char *key, char *buffer, size_t buffer_size)
{
    size_t required_size = buffer_size;
    return nvs_get_str(handle, key, buffer, &required_size);
}

esp_err_t wifi_manager_init(void)
{
    if (s_state.initialized) {
        return ESP_OK;
    }

    s_state.event_group = xEventGroupCreate();
    if (s_state.event_group == NULL) {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    s_state.sta_netif = esp_netif_create_default_wifi_sta();
    if (s_state.sta_netif == NULL) {
        return ESP_FAIL;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    s_state.initialized = true;
    return ESP_OK;
}

esp_err_t wifi_manager_scan(void)
{
    uint16_t ap_count = 0;
    wifi_scan_config_t scan_config = { 0 };

    ESP_RETURN_ON_ERROR(wifi_manager_init(), TAG, "wifi init failed");
    ESP_RETURN_ON_ERROR(ensure_wifi_mode_sta(), TAG, "set STA mode failed");
    ESP_RETURN_ON_ERROR(esp_wifi_scan_start(&scan_config, true), TAG, "scan start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_scan_get_ap_num(&ap_count), TAG, "scan count failed");

    if (ap_count == 0) {
        printf("no access points found\n");
        return ESP_OK;
    }

    wifi_ap_record_t *records = calloc(ap_count, sizeof(*records));
    if (records == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = esp_wifi_scan_get_ap_records(&ap_count, records);
    if (err != ESP_OK) {
        free(records);
        return err;
    }

    printf("found %u access point(s)\n", ap_count);
    printf("%-3s %-32s %-5s %s\n", "#", "SSID", "RSSI", "AUTH");
    for (uint16_t i = 0; i < ap_count; ++i) {
        printf("%-3u %-32s %-5d %s\n",
               (unsigned int)i + 1,
               (const char *)records[i].ssid,
               records[i].rssi,
               authmode_to_string(records[i].authmode));
    }

    free(records);
    return ESP_OK;
}

esp_err_t wifi_manager_set_credentials(const char *ssid, const char *password)
{
    if (ssid == NULL || ssid[0] == '\0') {
        return ESP_ERR_INVALID_ARG;
    }
    if (strlen(ssid) >= sizeof(s_state.ssid)) {
        return ESP_ERR_INVALID_SIZE;
    }
    if (password != NULL && strlen(password) >= sizeof(s_state.password)) {
        return ESP_ERR_INVALID_SIZE;
    }

    strlcpy(s_state.ssid, ssid, sizeof(s_state.ssid));
    strlcpy(s_state.password, password != NULL ? password : "", sizeof(s_state.password));
    s_state.have_credentials = true;
    return ESP_OK;
}

esp_err_t wifi_manager_connect(uint32_t timeout_ms, bool *connected)
{
    wifi_config_t wifi_config = { 0 };
    EventBits_t bits;

    if (!s_state.have_credentials) {
        return ESP_ERR_INVALID_STATE;
    }

    ESP_RETURN_ON_ERROR(wifi_manager_init(), TAG, "wifi init failed");
    ESP_RETURN_ON_ERROR(ensure_wifi_mode_sta(), TAG, "set STA mode failed");

    memcpy(wifi_config.sta.ssid, s_state.ssid, strlen(s_state.ssid));
    memcpy(wifi_config.sta.password, s_state.password, strlen(s_state.password));
    wifi_config.sta.threshold.authmode = WIFI_AUTH_OPEN;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;

    s_state.connect_in_progress = true;
    s_state.retry_count = 0;
    s_state.last_disconnect_reason = 0;
    xEventGroupClearBits(s_state.event_group, WIFI_MANAGER_CONNECTED_BIT | WIFI_MANAGER_FAILED_BIT);

    if (s_state.connected) {
        ESP_ERROR_CHECK(esp_wifi_disconnect());
        s_state.connected = false;
    }

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_connect());

    bits = xEventGroupWaitBits(
        s_state.event_group,
        WIFI_MANAGER_CONNECTED_BIT | WIFI_MANAGER_FAILED_BIT,
        pdFALSE,
        pdFALSE,
        pdMS_TO_TICKS(timeout_ms));

    s_state.connect_in_progress = false;

    if (connected != NULL) {
        *connected = (bits & WIFI_MANAGER_CONNECTED_BIT) != 0;
    }

    if (bits & WIFI_MANAGER_CONNECTED_BIT) {
        return ESP_OK;
    }
    if (bits & WIFI_MANAGER_FAILED_BIT) {
        return ESP_FAIL;
    }
    notify_manager_event(WIFI_MANAGER_EVENT_CONNECT_FAILED);
    return ESP_ERR_TIMEOUT;
}

esp_err_t wifi_manager_disconnect(void)
{
    ESP_RETURN_ON_ERROR(wifi_manager_init(), TAG, "wifi init failed");
    s_state.connect_in_progress = false;
    s_state.retry_count = 0;
    xEventGroupClearBits(s_state.event_group, WIFI_MANAGER_CONNECTED_BIT);

    esp_err_t err = esp_wifi_disconnect();
    if (err == ESP_ERR_WIFI_NOT_CONNECT) {
        s_state.connected = false;
        s_state.ipv4_addr.addr = 0;
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(err, TAG, "disconnect failed");
    s_state.connected = false;
    s_state.ipv4_addr.addr = 0;
    return ESP_OK;
}

esp_err_t wifi_manager_set_event_callback(wifi_manager_event_callback_t callback, void *context)
{
    s_state.event_callback = callback;
    s_state.event_callback_context = context;
    return ESP_OK;
}

esp_err_t wifi_manager_get_status(wifi_manager_status_t *status)
{
    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_RETURN_ON_ERROR(wifi_manager_init(), TAG, "wifi init failed");

    memset(status, 0, sizeof(*status));
    status->initialized = s_state.initialized;
    status->connected = s_state.connected;
    status->have_credentials = s_state.have_credentials;
    status->saved_profile = s_state.profile_saved;
    status->auto_connect = s_state.auto_connect;
    status->has_ip = s_state.ipv4_addr.addr != 0;
    status->ipv4_addr = s_state.ipv4_addr.addr;
    status->last_disconnect_reason = s_state.last_disconnect_reason;
    strlcpy(status->ssid, s_state.ssid, sizeof(status->ssid));
    ESP_RETURN_ON_ERROR(esp_wifi_get_mode(&status->mode), TAG, "get mode failed");
    return ESP_OK;
}

esp_err_t wifi_manager_save_profile(void)
{
    nvs_handle_t handle;

    if (!s_state.have_credentials) {
        return ESP_ERR_INVALID_STATE;
    }

    ESP_RETURN_ON_ERROR(open_nvs_handle(NVS_READWRITE, &handle), TAG, "open nvs failed");
    esp_err_t err = nvs_set_u8(handle, NVS_KEY_VERSION, WIFI_MANAGER_PROFILE_VERSION);
    if (err == ESP_OK) {
        err = nvs_set_str(handle, NVS_KEY_SSID, s_state.ssid);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(handle, NVS_KEY_PASSWORD, s_state.password);
    }
    if (err == ESP_OK) {
        err = nvs_set_u8(handle, NVS_KEY_AUTOCONNECT, s_state.auto_connect ? 1 : 0);
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    ESP_RETURN_ON_ERROR(err, TAG, "save profile failed");
    s_state.profile_saved = true;
    return ESP_OK;
}

esp_err_t wifi_manager_load_profile(bool *loaded)
{
    nvs_handle_t handle;
    uint8_t version = 0;
    uint8_t auto_connect = 0;
    char ssid[sizeof(s_state.ssid)];
    char password[sizeof(s_state.password)];

    if (loaded != NULL) {
        *loaded = false;
    }

    esp_err_t err = open_nvs_handle(NVS_READONLY, &handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_state.profile_saved = false;
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(err, TAG, "open nvs failed");

    err = nvs_get_u8(handle, NVS_KEY_VERSION, &version);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        s_state.profile_saved = false;
        return ESP_OK;
    }
    if (err != ESP_OK) {
        nvs_close(handle);
        return err;
    }
    if (version != WIFI_MANAGER_PROFILE_VERSION) {
        nvs_close(handle);
        return ESP_ERR_INVALID_VERSION;
    }

    err = read_nvs_string(handle, NVS_KEY_SSID, ssid, sizeof(ssid));
    if (err == ESP_OK) {
        err = read_nvs_string(handle, NVS_KEY_PASSWORD, password, sizeof(password));
    }
    if (err == ESP_OK) {
        err = nvs_get_u8(handle, NVS_KEY_AUTOCONNECT, &auto_connect);
    }
    nvs_close(handle);

    ESP_RETURN_ON_ERROR(err, TAG, "load profile failed");
    ESP_RETURN_ON_ERROR(wifi_manager_set_credentials(ssid, password), TAG, "set loaded credentials failed");
    s_state.auto_connect = auto_connect != 0;
    s_state.profile_saved = true;

    if (loaded != NULL) {
        *loaded = true;
    }
    return ESP_OK;
}

esp_err_t wifi_manager_clear_profile(void)
{
    nvs_handle_t handle;

    ESP_RETURN_ON_ERROR(open_nvs_handle(NVS_READWRITE, &handle), TAG, "open nvs failed");

    esp_err_t err = nvs_erase_key(handle, NVS_KEY_VERSION);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        return err;
    }
    err = nvs_erase_key(handle, NVS_KEY_SSID);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        return err;
    }
    err = nvs_erase_key(handle, NVS_KEY_PASSWORD);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        return err;
    }
    err = nvs_erase_key(handle, NVS_KEY_AUTOCONNECT);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        return err;
    }
    err = nvs_commit(handle);
    nvs_close(handle);

    ESP_RETURN_ON_ERROR(err, TAG, "clear profile failed");
    s_state.profile_saved = false;
    s_state.auto_connect = false;
    return ESP_OK;
}

esp_err_t wifi_manager_set_autoconnect(bool enabled)
{
    nvs_handle_t handle;

    ESP_RETURN_ON_ERROR(open_nvs_handle(NVS_READWRITE, &handle), TAG, "open nvs failed");
    esp_err_t err = nvs_set_u8(handle, NVS_KEY_AUTOCONNECT, enabled ? 1 : 0);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    ESP_RETURN_ON_ERROR(err, TAG, "set autoconnect failed");
    s_state.auto_connect = enabled;
    return ESP_OK;
}

esp_err_t wifi_manager_get_autoconnect(bool *enabled)
{
    if (enabled == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *enabled = s_state.auto_connect;
    return ESP_OK;
}

esp_err_t wifi_manager_restore_profile(uint32_t timeout_ms, bool *loaded, bool *connected)
{
    if (loaded != NULL) {
        *loaded = false;
    }
    if (connected != NULL) {
        *connected = false;
    }

    ESP_RETURN_ON_ERROR(wifi_manager_init(), TAG, "wifi init failed");

    bool profile_loaded = false;
    esp_err_t err = wifi_manager_load_profile(&profile_loaded);
    ESP_RETURN_ON_ERROR(err, TAG, "restore profile failed");

    if (loaded != NULL) {
        *loaded = profile_loaded;
    }
    if (!profile_loaded || !s_state.auto_connect) {
        return ESP_OK;
    }

    ESP_LOGI(TAG, "saved Wi-Fi profile loaded, boot auto-connect enabled");
    return wifi_manager_connect(timeout_ms, connected);
}
