/*
 * SPDX-FileCopyrightText: 2026 Kevin Ball
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "audio_cue_player.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "audio_backend_es8311.h"
#include "audio_notes.h"

#define AUDIO_CUE_QUEUE_CAPACITY 8
#define AUDIO_CUE_TASK_STACK_WORDS 4096

/*
 * A queue entry carries either a tone cue (samples == NULL) or a PCM
 * sample cue (samples != NULL, count > 0). The cue_id is used for naming
 * and deduplication only — for sample cues, playback uses the caller's
 * sample pointer directly.
 */
typedef struct {
    audio_cue_id_t cue_id;
    const int16_t *samples;  /* NULL for tone cues, non-NULL for PCM cues */
    size_t count;            /* 0 for tone cues, sample count for PCM cues */
} audio_cue_queue_entry_t;

typedef struct {
    bool initialized;
    SemaphoreHandle_t mutex;
    TaskHandle_t task_handle;
    audio_cue_queue_entry_t pending[AUDIO_CUE_QUEUE_CAPACITY];
    size_t head;
    size_t count;
} audio_cue_player_state_t;

/*
 * Tone cue definitions — static compile-time tables of (frequency, duration)
 * step pairs, used only for AUDIO_CUE_TYPE_TONE entries.
 */
typedef struct {
    const audio_note_step_t *steps;
    size_t step_count;
    const char *name;
} audio_cue_tone_definition_t;

static const char *TAG = "audio_cue_player";
static audio_cue_player_state_t s_state;

static const audio_note_step_t s_boot_steps[] = {
    { AUDIO_NOTE_A4_HZ, 500 },
};

static const audio_note_step_t s_wifi_success_steps[] = {
    { AUDIO_NOTE_C4_HZ, 150 },
    { AUDIO_NOTE_REST_HZ, 15 },
    { AUDIO_NOTE_E4_HZ, 150 },
    { AUDIO_NOTE_REST_HZ, 15 },
    { AUDIO_NOTE_G4_HZ, 170 },
};

static const audio_note_step_t s_wifi_failure_steps[] = {
    { AUDIO_NOTE_G4_HZ, 70 },
    { AUDIO_NOTE_REST_HZ, 30 },
    { AUDIO_NOTE_G4_HZ, 70 },
    { AUDIO_NOTE_REST_HZ, 30 },
    { AUDIO_NOTE_G4_HZ, 90 },
    { AUDIO_NOTE_REST_HZ, 10 },
    { AUDIO_NOTE_EB4_HZ, 90 },
    { AUDIO_NOTE_REST_HZ, 10 },
    { AUDIO_NOTE_C4_HZ, 100 },
};

static const audio_cue_tone_definition_t s_tone_definitions[] = {
    [AUDIO_CUE_BOOT] = {
        .steps = s_boot_steps,
        .step_count = sizeof(s_boot_steps) / sizeof(s_boot_steps[0]),
        .name = "boot",
    },
    [AUDIO_CUE_WIFI_SUCCESS] = {
        .steps = s_wifi_success_steps,
        .step_count = sizeof(s_wifi_success_steps) / sizeof(s_wifi_success_steps[0]),
        .name = "wifi_success",
    },
    [AUDIO_CUE_WIFI_FAILURE] = {
        .steps = s_wifi_failure_steps,
        .step_count = sizeof(s_wifi_failure_steps) / sizeof(s_wifi_failure_steps[0]),
        .name = "wifi_failure",
    },
};

static bool is_valid_cue_id(audio_cue_id_t cue_id)
{
    return cue_id >= AUDIO_CUE_BOOT && cue_id < AUDIO_CUE_COUNT;
}

const char *audio_cue_player_name(audio_cue_id_t cue_id)
{
    if (!is_valid_cue_id(cue_id)) {
        return "unknown";
    }
    return s_tone_definitions[cue_id].name;
}

/*
 * Deduplication: scan the pending queue for a matching cue_id.
 * Both tone and PCM sample entries with the same cue_id are considered
 * equivalent for deduplication purposes — we never queue two copies of
 * the same cue regardless of type.
 */
static bool pending_contains(audio_cue_id_t cue_id)
{
    for (size_t i = 0; i < s_state.count; ++i) {
        size_t index = (s_state.head + i) % AUDIO_CUE_QUEUE_CAPACITY;
        if (s_state.pending[index].cue_id == cue_id) {
            return true;
        }
    }
    return false;
}

/*
 * Pop the head of the ring buffer into *out. Returns false if the
 * queue is empty.
 */
static bool pop_pending(audio_cue_queue_entry_t *out)
{
    if (out == NULL || s_state.count == 0) {
        return false;
    }

    *out = s_state.pending[s_state.head];
    s_state.head = (s_state.head + 1) % AUDIO_CUE_QUEUE_CAPACITY;
    s_state.count--;
    return true;
}

/*
 * Play a tone cue by stepping through its frequency/duration table.
 */
static esp_err_t play_tone_cue(audio_cue_id_t cue_id)
{
    const audio_cue_tone_definition_t *def = &s_tone_definitions[cue_id];
    for (size_t i = 0; i < def->step_count; ++i) {
        ESP_RETURN_ON_ERROR(
            audio_backend_es8311_play_frequency(def->steps[i].frequency_hz, def->steps[i].duration_ms),
            TAG,
            "play %s step %u failed",
            def->name,
            (unsigned int)i);
    }
    return ESP_OK;
}

/*
 * Play a PCM sample cue by passing samples directly to the I2S backend.
 */
static esp_err_t play_sample_cue(const int16_t *samples, size_t count)
{
    return audio_backend_es8311_play_pcm_buffer(samples, count);
}

static void audio_cue_task(void *arg)
{
    (void)arg;

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        while (true) {
            audio_cue_queue_entry_t entry;

            if (xSemaphoreTake(s_state.mutex, portMAX_DELAY) != pdTRUE) {
                continue;
            }
            bool have_entry = pop_pending(&entry);
            xSemaphoreGive(s_state.mutex);

            if (!have_entry) {
                break;
            }

            ESP_LOGI(TAG, "playing cue: %s", audio_cue_player_name(entry.cue_id));

            esp_err_t err;
            if (entry.samples != NULL && entry.count > 0) {
                err = play_sample_cue(entry.samples, entry.count);
            } else {
                err = play_tone_cue(entry.cue_id);
            }

            if (err != ESP_OK) {
                ESP_LOGE(TAG, "cue %s failed: %s", audio_cue_player_name(entry.cue_id), esp_err_to_name(err));
            }
        }
    }
}

esp_err_t audio_cue_player_init(void)
{
    if (s_state.initialized) {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(audio_backend_es8311_init(), TAG, "audio backend init failed");

    s_state.mutex = xSemaphoreCreateMutex();
    if (s_state.mutex == NULL) {
        return ESP_ERR_NO_MEM;
    }

    BaseType_t task_ok = xTaskCreate(
        audio_cue_task,
        "audio_cue_task",
        AUDIO_CUE_TASK_STACK_WORDS,
        NULL,
        tskIDLE_PRIORITY + 2,
        &s_state.task_handle);
    if (task_ok != pdPASS) {
        return ESP_ERR_NO_MEM;
    }

    s_state.initialized = true;
    return ESP_OK;
}

esp_err_t audio_cue_player_enqueue(audio_cue_id_t cue_id)
{
    if (!is_valid_cue_id(cue_id)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (xSemaphoreTake(s_state.mutex, portMAX_DELAY) != pdTRUE) {
        return ESP_FAIL;
    }

    if (pending_contains(cue_id)) {
        xSemaphoreGive(s_state.mutex);
        return ESP_OK;
    }

    if (s_state.count >= AUDIO_CUE_QUEUE_CAPACITY) {
        xSemaphoreGive(s_state.mutex);
        return ESP_ERR_NO_MEM;
    }

    size_t tail = (s_state.head + s_state.count) % AUDIO_CUE_QUEUE_CAPACITY;
    s_state.pending[tail].cue_id = cue_id;
    s_state.pending[tail].samples = NULL;
    s_state.pending[tail].count = 0;
    s_state.count++;
    xSemaphoreGive(s_state.mutex);

    xTaskNotifyGive(s_state.task_handle);
    return ESP_OK;
}

esp_err_t audio_cue_player_enqueue_sample(audio_cue_id_t cue_id, const int16_t *samples, size_t count)
{
    if (!is_valid_cue_id(cue_id)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (samples == NULL || count == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_state.mutex, portMAX_DELAY) != pdTRUE) {
        return ESP_FAIL;
    }

    if (pending_contains(cue_id)) {
        xSemaphoreGive(s_state.mutex);
        return ESP_OK;
    }

    if (s_state.count >= AUDIO_CUE_QUEUE_CAPACITY) {
        xSemaphoreGive(s_state.mutex);
        return ESP_ERR_NO_MEM;
    }

    size_t tail = (s_state.head + s_state.count) % AUDIO_CUE_QUEUE_CAPACITY;
    s_state.pending[tail].cue_id = cue_id;
    s_state.pending[tail].samples = samples;
    s_state.pending[tail].count = count;
    s_state.count++;
    xSemaphoreGive(s_state.mutex);

    xTaskNotifyGive(s_state.task_handle);
    return ESP_OK;
}