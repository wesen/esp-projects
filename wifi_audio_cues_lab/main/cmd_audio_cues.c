/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cmd_audio_cues.h"

#include <stdio.h>

#include "esp_console.h"
#include "esp_err.h"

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
}
