#include "cmd_wifi_lab.h"

#include <stdio.h>
#include <string.h>

#include "esp_console.h"
#include "esp_err.h"
#include "lwip/ip4_addr.h"

#include "wifi_manager.h"

#define WIFI_CONNECT_TIMEOUT_MS 10000

static const char *wifi_mode_to_string(wifi_mode_t mode)
{
    switch (mode) {
    case WIFI_MODE_NULL:
        return "NULL";
    case WIFI_MODE_STA:
        return "STA";
    case WIFI_MODE_AP:
        return "AP";
    case WIFI_MODE_APSTA:
        return "APSTA";
    default:
        return "UNKNOWN";
    }
}

static void print_join_usage(void)
{
    printf("usage: wifi_join <ssid> [pass]\n");
}

static void print_autoconnect_usage(void)
{
    printf("usage: wifi_autoconnect <on|off>\n");
}

static int cmd_wifi_scan(int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_scan\n");
        return 1;
    }

    esp_err_t err = wifi_manager_scan();
    if (err != ESP_OK) {
        printf("wifi_scan failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    return 0;
}

static int cmd_wifi_join(int argc, char **argv)
{
    bool connected = false;
    const char *password = "";
    wifi_manager_status_t status;

    if (argc < 2 || argc > 3) {
        print_join_usage();
        return 1;
    }
    if (argc == 3) {
        password = argv[2];
    }

    esp_err_t err = wifi_manager_set_credentials(argv[1], password);
    if (err != ESP_OK) {
        printf("wifi_join failed to set credentials: %s\n", esp_err_to_name(err));
        return 1;
    }

    printf("connecting to '%s'\n", argv[1]);
    err = wifi_manager_connect(WIFI_CONNECT_TIMEOUT_MS, &connected);
    if (err == ESP_ERR_TIMEOUT) {
        printf("wifi_join timed out after %d ms\n", WIFI_CONNECT_TIMEOUT_MS);
        return 1;
    }
    if (err != ESP_OK) {
        printf("wifi_join failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    if (!connected) {
        printf("wifi_join did not reach connected state\n");
        return 1;
    }

    printf("connected\n");
    err = wifi_manager_get_status(&status);
    if (err == ESP_OK && status.has_ip) {
        printf("ipv4: " IPSTR "\n", IP2STR((ip4_addr_t *)&status.ipv4_addr));
    }
    return 0;
}

static int cmd_wifi_status(int argc, char **argv)
{
    wifi_manager_status_t status;

    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_status\n");
        return 1;
    }

    esp_err_t err = wifi_manager_get_status(&status);
    if (err != ESP_OK) {
        printf("wifi_status failed: %s\n", esp_err_to_name(err));
        return 1;
    }

    printf("initialized: %s\n", status.initialized ? "yes" : "no");
    printf("have_credentials: %s\n", status.have_credentials ? "yes" : "no");
    printf("saved_profile: %s\n", status.saved_profile ? "yes" : "no");
    printf("auto_connect: %s\n", status.auto_connect ? "yes" : "no");
    printf("connected: %s\n", status.connected ? "yes" : "no");
    printf("ssid: %s\n", status.have_credentials ? status.ssid : "(none)");
    printf("mode: %s\n", wifi_mode_to_string(status.mode));
    if (status.has_ip) {
        printf("ipv4: " IPSTR "\n", IP2STR((ip4_addr_t *)&status.ipv4_addr));
    } else {
        printf("ipv4: (none)\n");
    }
    printf("last_disconnect_reason: %d\n", status.last_disconnect_reason);
    return 0;
}

static int cmd_wifi_disconnect(int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_disconnect\n");
        return 1;
    }

    esp_err_t err = wifi_manager_disconnect();
    if (err != ESP_OK) {
        printf("wifi_disconnect failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    printf("disconnected\n");
    return 0;
}

static int cmd_wifi_save(int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_save\n");
        return 1;
    }

    esp_err_t err = wifi_manager_save_profile();
    if (err != ESP_OK) {
        printf("wifi_save failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    printf("saved current Wi-Fi profile\n");
    return 0;
}

static int cmd_wifi_load(int argc, char **argv)
{
    bool loaded = false;

    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_load\n");
        return 1;
    }

    esp_err_t err = wifi_manager_load_profile(&loaded);
    if (err != ESP_OK) {
        printf("wifi_load failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    if (!loaded) {
        printf("no saved Wi-Fi profile\n");
        return 0;
    }

    printf("loaded saved Wi-Fi profile\n");
    return 0;
}

static int cmd_wifi_clear(int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        printf("usage: wifi_clear\n");
        return 1;
    }

    esp_err_t err = wifi_manager_clear_profile();
    if (err != ESP_OK) {
        printf("wifi_clear failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    printf("cleared saved Wi-Fi profile\n");
    return 0;
}

static int cmd_wifi_autoconnect(int argc, char **argv)
{
    if (argc != 2) {
        print_autoconnect_usage();
        return 1;
    }

    bool enabled = false;
    if (strcmp(argv[1], "on") == 0) {
        enabled = true;
    } else if (strcmp(argv[1], "off") == 0) {
        enabled = false;
    } else {
        print_autoconnect_usage();
        return 1;
    }

    esp_err_t err = wifi_manager_set_autoconnect(enabled);
    if (err != ESP_OK) {
        printf("wifi_autoconnect failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    printf("auto_connect: %s\n", enabled ? "on" : "off");
    return 0;
}

void register_wifi_lab_commands(void)
{
    const esp_console_cmd_t scan_cmd = {
        .command = "wifi_scan",
        .help = "Scan visible Wi-Fi access points",
        .hint = NULL,
        .func = &cmd_wifi_scan,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&scan_cmd));

    const esp_console_cmd_t join_cmd = {
        .command = "wifi_join",
        .help = "Join a Wi-Fi access point as a station",
        .hint = NULL,
        .func = &cmd_wifi_join,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&join_cmd));

    const esp_console_cmd_t status_cmd = {
        .command = "wifi_status",
        .help = "Print current Wi-Fi status",
        .hint = NULL,
        .func = &cmd_wifi_status,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&status_cmd));

    const esp_console_cmd_t disconnect_cmd = {
        .command = "wifi_disconnect",
        .help = "Disconnect the Wi-Fi station",
        .hint = NULL,
        .func = &cmd_wifi_disconnect,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&disconnect_cmd));

    const esp_console_cmd_t save_cmd = {
        .command = "wifi_save",
        .help = "Save the current Wi-Fi profile to NVS",
        .hint = NULL,
        .func = &cmd_wifi_save,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&save_cmd));

    const esp_console_cmd_t load_cmd = {
        .command = "wifi_load",
        .help = "Load the saved Wi-Fi profile from NVS",
        .hint = NULL,
        .func = &cmd_wifi_load,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&load_cmd));

    const esp_console_cmd_t clear_cmd = {
        .command = "wifi_clear",
        .help = "Clear the saved Wi-Fi profile from NVS",
        .hint = NULL,
        .func = &cmd_wifi_clear,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&clear_cmd));

    const esp_console_cmd_t autoconnect_cmd = {
        .command = "wifi_autoconnect",
        .help = "Set boot auto-connect behavior for the saved Wi-Fi profile",
        .hint = NULL,
        .func = &cmd_wifi_autoconnect,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&autoconnect_cmd));
}
