/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cmd_audio_cues.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "audio_backend_es8311.h"
#include "audio_cue_player.h"
#include "esp_console.h"
#include "esp_err.h"

/* 16 kHz — must match AUDIO_SAMPLE_RATE_HZ in audio_backend_es8311.c */
#define TTS_SAMPLE_RATE_HZ 16000

/* Maximum PCM sample buffer — ~32 KB at 16kHz mono s16le (≈1 s of audio) */
#define TTS_PCM_BUF_COUNT (TTS_SAMPLE_RATE_HZ * 1)

static const char *SPIFFS_MOUNT_PATH = "/spiffs";

/*
 * Map user-facing cue names to SPIFFS .pcm filenames and audio_cue_id_t values.
 * The .pcm file names match the output from scripts/generate_tts_cues.py.
 */
static const struct {
    const char *name;
    const char *filename;
    audio_cue_id_t cue_id;
} s_cue_map[] = {
    { "boot",    "boot.pcm",     AUDIO_CUE_BOOT         },
    { "success", "connected.pcm", AUDIO_CUE_WIFI_SUCCESS },
    { "failure", "failed.pcm",   AUDIO_CUE_WIFI_FAILURE },
    { "connected", "connected.pcm", AUDIO_CUE_WIFI_SUCCESS },
    { "failed",  "failed.pcm",   AUDIO_CUE_WIFI_FAILURE },
};

static const size_t s_cue_map_count = sizeof(s_cue_map) / sizeof(s_cue_map[0]);

static const audio_cue_id_t *find_cue_id_by_name(const char *name)
{
    for (size_t i = 0; i < s_cue_map_count; ++i) {
        if (strcmp(name, s_cue_map[i].name) == 0) {
            return &s_cue_map[i].cue_id;
        }
    }
    return NULL;
}

static const char *find_filename_by_name(const char *name)
{
    for (size_t i = 0; i < s_cue_map_count; ++i) {
        if (strcmp(name, s_cue_map[i].name) == 0) {
            return s_cue_map[i].filename;
        }
    }
    return NULL;
}

/* Static PCM buffer — avoids heap allocation on the command path */
static int16_t s_pcm_buf[TTS_PCM_BUF_COUNT];

/*
 * tts_play <boot|success|failure>
 *
 * Read a pre-generated .pcm file from SPIFFS at /spiffs/tts/ and enqueue it
 * as a sample cue. The file must be raw 16 000 Hz mono signed 16-bit PCM.
 */
static int cmd_tts_play(int argc, char **argv)
{
    if (argc != 2) {
        printf("usage: tts_play <boot|success|failure>\n");
        return 1;
    }

    const char *cue_name = argv[1];
    const char *filename = find_filename_by_name(cue_name);
    const audio_cue_id_t *cue_id_ptr = find_cue_id_by_name(cue_name);

    if (filename == NULL || cue_id_ptr == NULL) {
        printf("tts_play: unknown cue '%s' — use boot, success, or failure\n", cue_name);
        return 1;
    }
    audio_cue_id_t cue_id = *cue_id_ptr;

    /* Build the full SPIFFS path */
    char path_buf[128];
    int len = snprintf(path_buf, sizeof(path_buf), "%s/tts/%s", SPIFFS_MOUNT_PATH, filename);
    if (len < 0 || (size_t)len >= sizeof(path_buf)) {
        printf("tts_play: path too long\n");
        return 1;
    }

    /* Open the .pcm file */
    int fd = open(path_buf, O_RDONLY);
    if (fd < 0) {
        printf("tts_play: could not open '%s' — SPIFFS may not be mounted or file is missing\n", path_buf);
        printf("  Hint: run 'idf.py partition-table' to create the SPIFFS partition,\n");
        printf("        then flash the TTS files with 'idf.py spiffs partition' or copy\n");
        printf("        them manually. See scripts/generate_tts_cues.py to generate the files.\n");
        return 1;
    }

    /* Read into the static buffer (up to TTS_PCM_BUF_COUNT samples) */
    size_t bytes_read = read(fd, s_pcm_buf, sizeof(s_pcm_buf));
    close(fd);

    if (bytes_read == 0) {
        printf("tts_play: '%s' is empty\n", path_buf);
        return 1;
    }

    /* Validate file size is a multiple of 2 (16-bit samples) */
    if (bytes_read % 2 != 0) {
        printf("tts_play: '%s' has odd byte count (%zu) — not valid 16-bit PCM\n", path_buf, bytes_read);
        return 1;
    }

    size_t sample_count = bytes_read / 2;
    if (sample_count > TTS_PCM_BUF_COUNT) {
        printf("tts_play: '%s' has %zu samples (%.2fs) — max is %zu (%.1fs).\n"
               "  Re-generate with shorter greeting text.\n",
               path_buf, sample_count, (float)sample_count / (float)TTS_SAMPLE_RATE_HZ,
               TTS_PCM_BUF_COUNT, (float)TTS_PCM_BUF_COUNT / (float)TTS_SAMPLE_RATE_HZ);
        return 1;
    }

    printf("tts_play: loaded %zu samples (%.2fs) from '%s'\n",
           sample_count,
           (float)sample_count / (float)TTS_SAMPLE_RATE_HZ,
           path_buf);

    esp_err_t err = audio_cue_player_enqueue_sample(cue_id, s_pcm_buf, sample_count);
    if (err != ESP_OK) {
        printf("tts_play: enqueue failed: %s\n", esp_err_to_name(err));
        return 1;
    }

    printf("queued %s (TTS sample)\n", audio_cue_player_name(cue_id));
    return 0;
}

static int enqueue_tone_cue(audio_cue_id_t cue_id, const char *command, int argc)
{
    if (argc != 1) {
        printf("usage: %s\n", command);
        return 1;
    }

    esp_err_t err = audio_cue_player_enqueue(cue_id);
    if (err != ESP_OK) {
        printf("%s failed: %s\n", command, esp_err_to_name(err));
        return 1;
    }

    printf("queued %s\n", audio_cue_player_name(cue_id));
    return 0;
}

static int cmd_cue_boot(int argc, char **argv)
{
    (void)argv;
    return enqueue_tone_cue(AUDIO_CUE_BOOT, "cue_boot", argc);
}

static int cmd_cue_success(int argc, char **argv)
{
    (void)argv;
    return enqueue_tone_cue(AUDIO_CUE_WIFI_SUCCESS, "cue_success", argc);
}

static int cmd_cue_failure(int argc, char **argv)
{
    (void)argv;
    return enqueue_tone_cue(AUDIO_CUE_WIFI_FAILURE, "cue_failure", argc);
}

static int cmd_audio_diag(int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        printf("usage: audio_diag\n");
        return 1;
    }

    esp_err_t err = audio_backend_es8311_init();
    if (err != ESP_OK) {
        printf("audio_diag init failed: %s\n", esp_err_to_name(err));
        return 1;
    }

    err = audio_backend_es8311_print_diagnostics();
    if (err != ESP_OK) {
        printf("audio_diag failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    return 0;
}

static int cmd_tone(int argc, char **argv)
{
    long frequency_hz = 440;
    long duration_ms = 2000;

    if (argc > 3) {
        printf("usage: tone [hz] [ms]\n");
        return 1;
    }
    if (argc >= 2) {
        frequency_hz = strtol(argv[1], NULL, 10);
    }
    if (argc == 3) {
        duration_ms = strtol(argv[2], NULL, 10);
    }
    if (frequency_hz <= 0 || duration_ms <= 0) {
        printf("tone requires positive hz and ms values\n");
        return 1;
    }

    esp_err_t err = audio_backend_es8311_init();
    if (err != ESP_OK) {
        printf("tone init failed: %s\n", esp_err_to_name(err));
        return 1;
    }

    printf("playing tone: %ld Hz for %ld ms\n", frequency_hz, duration_ms);
    err = audio_backend_es8311_play_frequency((float)frequency_hz, (uint32_t)duration_ms);
    if (err != ESP_OK) {
        printf("tone failed: %s\n", esp_err_to_name(err));
        return 1;
    }
    return 0;
}

void register_audio_cue_commands(void)
{
    const esp_console_cmd_t boot_cmd = {
        .command = "cue_boot",
        .help = "Queue the boot tone cue",
        .hint = NULL,
        .func = &cmd_cue_boot,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&boot_cmd));

    const esp_console_cmd_t success_cmd = {
        .command = "cue_success",
        .help = "Queue the Wi-Fi success tone cue",
        .hint = NULL,
        .func = &cmd_cue_success,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&success_cmd));

    const esp_console_cmd_t failure_cmd = {
        .command = "cue_failure",
        .help = "Queue the Wi-Fi failure tone cue",
        .hint = NULL,
        .func = &cmd_cue_failure,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&failure_cmd));

    const esp_console_cmd_t diag_cmd = {
        .command = "audio_diag",
        .help = "Probe audio backend state and dump key codec/expander registers",
        .hint = NULL,
        .func = &cmd_audio_diag,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&diag_cmd));

    const esp_console_cmd_t tone_cmd = {
        .command = "tone",
        .help = "Play a direct test tone: tone [hz] [ms]",
        .hint = NULL,
        .func = &cmd_tone,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&tone_cmd));

    const esp_console_cmd_t tts_cmd = {
        .command = "tts_play",
        .help = "Play a TTS cue from SPIFFS: tts_play <boot|success|failure>",
        .hint = NULL,
        .func = &cmd_tts_play,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&tts_cmd));
}