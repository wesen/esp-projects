#include <stdio.h>

#include "esp_console.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "cmd_wifi_lab.h"
#include "wifi_manager.h"

static const char *TAG = "wifi_audio_cues_lab";
static const uint32_t BOOT_AUTOCONNECT_TIMEOUT_MS = 10000;

static void initialize_nvs(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    bool loaded = false;
    bool connected = false;

    initialize_nvs();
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
