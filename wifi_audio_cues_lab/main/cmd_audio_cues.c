/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cmd_audio_cues.h"

#include <stdlib.h>
#include <stdio.h>

#include "esp_console.h"
#include "esp_err.h"

#include "audio_backend_es8311.h"
#include "audio_cue_player.h"

static int enqueue_cue(audio_cue_id_t cue_id, const char *command, int argc)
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
    return enqueue_cue(AUDIO_CUE_BOOT, "cue_boot", argc);
}

static int cmd_cue_success(int argc, char **argv)
{
    (void)argv;
    return enqueue_cue(AUDIO_CUE_WIFI_SUCCESS, "cue_success", argc);
}

static int cmd_cue_failure(int argc, char **argv)
{
    (void)argv;
    return enqueue_cue(AUDIO_CUE_WIFI_FAILURE, "cue_failure", argc);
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
        .help = "Queue the boot audio cue",
        .hint = NULL,
        .func = &cmd_cue_boot,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&boot_cmd));

    const esp_console_cmd_t success_cmd = {
        .command = "cue_success",
        .help = "Queue the Wi-Fi success audio cue",
        .hint = NULL,
        .func = &cmd_cue_success,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&success_cmd));

    const esp_console_cmd_t failure_cmd = {
        .command = "cue_failure",
        .help = "Queue the Wi-Fi failure audio cue",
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
}
