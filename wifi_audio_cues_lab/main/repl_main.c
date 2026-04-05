#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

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

/* 16 kHz — must match audio_backend_es8311.c */
#define REPL_TTS_PCM_BUF_COUNT (16000 * 1)  /* 1 s max */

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

/*
 * Build a greeting string from a Wi-Fi connection outcome.
 * Returns a pointer to a static buffer — do not free or hold across calls.
 *
 * cue_id is the audio cue type (AUDIO_CUE_BOOT / WIFI_SUCCESS / WIFI_FAILURE).
 * ssid is the connected SSID (may be empty string if not available).
 * event is the wifi_manager_event_t that triggered this handler call.
 */
static const char *wifi_greeting_for_cue(audio_cue_id_t cue_id,
                                         const char *ssid,
                                         wifi_manager_event_t event)
{
    /*
     * Use pre-generated static greetings for now.
     * Phase 3 will enable dynamic greetings fetched from ElevenLabs.
     * The ssid parameter is available for future use (e.g., "connected to {ssid}").
     *
     * The file names here must match the output of scripts/generate_tts_cues.py:
     *   boot.pcm     → "boot complete"
     *   connected.pcm → "connected"
     *   failed.pcm    → "connection failed"
     *
     * The cue_id tells us which file to return; the caller is responsible for
     * checking whether that file exists in SPIFFS before using it.
     */
    (void)ssid;
    (void)event;

    switch (cue_id) {
    case AUDIO_CUE_BOOT:
        return "boot.pcm";
    case AUDIO_CUE_WIFI_SUCCESS:
        return "connected.pcm";
    case AUDIO_CUE_WIFI_FAILURE:
        return "failed.pcm";
    default:
        return NULL;
    }
}

/*
 * Try to enqueue a TTS cue from SPIFFS, falling back to a tone cue on failure.
 *
 * cue_id:   which cue type (BOOT / WIFI_SUCCESS / WIFI_FAILURE)
 * ssid:     current SSID from wifi_manager_status (may be empty)
 * event:    the wifi_manager_event_t that triggered this call
 *
 * If the SPIFFS greeting file for this cue exists, enqueue it as a sample cue.
 * Otherwise, fall back to the tone cue via audio_cue_player_enqueue().
 *
 * This function is safe to call from the Wi-Fi event handler context because
 * audio_cue_player_enqueue_sample() and audio_cue_player_enqueue() are both
 * thread-safe (they take a mutex and notify the playback task).
 */
static void try_enqueue_tts_cue(audio_cue_id_t cue_id,
                                const char *ssid,
                                wifi_manager_event_t event)
{
    const char *filename = wifi_greeting_for_cue(cue_id, ssid, event);
    if (filename == NULL) {
        goto fallback;
    }

    /* Build /spiffs/tts/<filename> */
    char path_buf[128];
    if ((size_t)snprintf(path_buf, sizeof(path_buf), "%s/tts/%s", SPIFFS_MOUNT_PATH, filename) >=
        sizeof(path_buf)) {
        ESP_LOGW(TAG, "SPIFFS path too long for cue %d", (int)cue_id);
        goto fallback;
    }

    /* Try to open the file — if it doesn't exist, fall back to tone */
    int fd = open(path_buf, O_RDONLY);
    if (fd < 0) {
        ESP_LOGI(TAG, "TTS file '%s' not found — falling back to tone cue", path_buf);
        goto fallback;
    }

    /* Read into the static PCM buffer (1 s max) */
    static int16_t s_pcm_buf[REPL_TTS_PCM_BUF_COUNT];
    size_t bytes_read = read(fd, s_pcm_buf, sizeof(s_pcm_buf));
    close(fd);

    if (bytes_read == 0 || bytes_read % 2 != 0) {
        ESP_LOGW(TAG, "TTS file '%s' empty or malformed — falling back to tone", path_buf);
        goto fallback;
    }

    size_t sample_count = bytes_read / 2;
    if (sample_count > REPL_TTS_PCM_BUF_COUNT) {
        ESP_LOGW(TAG, "TTS file '%s' has %zu samples (max %d) — falling back to tone",
                  path_buf, sample_count, REPL_TTS_PCM_BUF_COUNT);
        goto fallback;
    }

    esp_err_t err = audio_cue_player_enqueue_sample(cue_id, s_pcm_buf, sample_count);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "enqueued TTS cue: %s from %s", audio_cue_player_name(cue_id), path_buf);
        return;
    }

    ESP_LOGW(TAG, "TTS enqueue failed (%s) — falling back to tone", esp_err_to_name(err));

fallback:
    {
        esp_err_t err = audio_cue_player_enqueue(cue_id);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "tone fallback enqueue failed: %s", esp_err_to_name(err));
        }
    }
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

    /*
     * Get current SSID from the Wi-Fi manager so we can pass it to the
     * greeting builder. This is safe to call from the event handler context.
     *
     * The SSID may be empty if the connection completed before the profile
     * SSID was loaded into the status struct, but the greeting builder
     * handles that case gracefully.
     */
    wifi_manager_status_t status;
    char ssid_buf[sizeof(status.ssid)] = { 0 };
    if (wifi_manager_get_status(&status) == ESP_OK && status.have_credentials) {
        strlcpy(ssid_buf, status.ssid, sizeof(ssid_buf));
    }

    try_enqueue_tts_cue(cue_id, ssid_buf, event);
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
