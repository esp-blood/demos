#pragma once

#include <stdbool.h>
#include <stdint.h>

int32_t esp_blood_set_brightness(int32_t percent);

typedef struct {
    int32_t percent;
    bool pressed;
} watcher_state_t;

typedef enum { WATCHER_IDLE, WATCHER_APPLIED, WATCHER_FAILED } watcher_result_t;

watcher_result_t watcher_apply(watcher_state_t *state, int32_t counts, bool reset);
watcher_result_t watcher_sample(watcher_state_t *state, int32_t counts, bool pressed);
