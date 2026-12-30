#pragma once

#include "control.h"

#ifdef WATCHER_BASELINE
static inline int32_t watcher_step(int32_t current, int32_t counts, int32_t reset)
{
    const int64_t sum = reset ? 50 : (int64_t)current + counts;
    const int32_t next = sum < 0 ? 0 : sum > 100 ? 100 : (int32_t)sum;
    return esp_blood_set_brightness(next) == 0 ? next : -1;
}
#else
#include "watcher.h"
#endif
