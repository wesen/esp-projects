#include <stdio.h>
#include <string.h>

#include "esp_console.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_vfs.h"
#include "esp_spiffs.h"
#include "nvs_flash.h"

#include "audio_cue_player.h"
#include "cmd_audio_cues.h"
#include "cmd_wifi_lab.h"
#include "wifi_manager.h"

static const char *TAG = "wifi_audio_cues_lab";
static const uint32_t BOOT_AUTOCONNECT_TIMEOUT_MS = 10000;
static const char *SPIFFS_MOUNT_PATH = "/spiffs";

static void initialize_spiffs(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = SPIFFS_MOUNT_PATH,
        .partition_label = "spiffs",
        .max_files = 5,
        .format_if_mount_failed = false,
    };

    esp_err_t err = esp_vfs_spiffs_register(&conf);
    if (err != ESP_OK) {
        if (err == ESP_ERR_NOT_FOUND) {
            ESP_LOGW(TAG, "SPIFFS partition not found — run 'idf.py partition-table' to create it");
        } else {
            ESP_LOGW(TAG, "SPIFFS mount failed: %s", esp_err_to_name(err));
        }
        return;
    }

    ESP_LOGI(TAG, "SPIFFS mounted at '%s'", SPIFFS_MOUNT_PATH);
}

static void initialize_nvs(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

static void wifi_audio_event_handler(wifi_manager_event_t event, void *context)
{
    (void)context;

    audio_cue_id_t cue_id = AUDIO_CUE_WIFI_FAILURE;
    switch (event) {
    case WIFI_MANAGER_EVENT_CONNECTED:
        cue_id = AUDIO_CUE_WIFI_SUCCESS;
        break;
    case WIFI_MANAGER_EVENT_CONNECT_FAILED:
        cue_id = AUDIO_CUE_WIFI_FAILURE;
        break;
    default:
        return;
    }

    esp_err_t err = audio_cue_player_enqueue(cue_id);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "failed to enqueue %s cue: %s", audio_cue_player_name(cue_id), esp_err_to_name(err));
    }
}

void app_main(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    bool loaded = false;
    bool connected = false;

    initialize_spiffs();
    initialize_nvs();
    esp_err_t audio_err = audio_cue_player_init();
    if (audio_err != ESP_OK) {
        ESP_LOGW(TAG, "audio cue player unavailable: %s", esp_err_to_name(audio_err));
    } else {
        ESP_ERROR_CHECK(wifi_manager_set_event_callback(wifi_audio_event_handler, NULL));
        ESP_ERROR_CHECK(audio_cue_player_enqueue(AUDIO_CUE_BOOT));
    }

    ESP_ERROR_CHECK(wifi_manager_restore_profile(BOOT_AUTOCONNECT_TIMEOUT_MS, &loaded, &connected));
    if (loaded && connected) {
        ESP_LOGI(TAG, "saved Wi-Fi profile restored and connected");
    } else if (loaded) {
        ESP_LOGI(TAG, "saved Wi-Fi profile restored");
    } else {
        ESP_LOGI(TAG, "no saved Wi-Fi profile");
    }

    repl_config.prompt = "wifi_audio> ";
    repl_config.max_cmdline_length = 256;

    esp_console_register_help_command();
    register_audio_cue_commands();
    register_wifi_lab_commands();

    ESP_LOGI(TAG, "Starting Wi-Fi audio cues lab");

#if defined(CONFIG_ESP_CONSOLE_UART_DEFAULT) || defined(CONFIG_ESP_CONSOLE_UART_CUSTOM)
    ESP_LOGI(TAG, "Console transport: UART");
    esp_console_dev_uart_config_t uart_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_uart(&uart_config, &repl_config, &repl));
#elif defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG)
    ESP_LOGI(TAG, "Console transport: USB Serial/JTAG");
    esp_console_dev_usb_serial_jtag_config_t usb_serial_jtag_config =
        ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_serial_jtag(&usb_serial_jtag_config, &repl_config, &repl));
#else
#error Unsupported console transport for wifi_audio_cues_lab
#endif

    ESP_ERROR_CHECK(esp_console_start_repl(repl));
}
