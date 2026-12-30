#pragma once

#include <stdint.h>

// Services for one task. A zero status means success.
int32_t watcher_display_init(void);
int32_t watcher_knob_init(void);
int32_t watcher_width(void);
int32_t watcher_height(void);
// Fill one row before the first draw. It stays immutable while queued for DMA.
int32_t watcher_pixel(int32_t x, int32_t color);
int32_t watcher_draw(int32_t y);
int32_t esp_blood_set_brightness(int32_t percent);

// A nonzero wait result ends the host simulation.
int32_t watcher_wait(int32_t ms);
// Read returns -1 for a failed sample, 0 for released, 1 for pressed.
// Only consume counts after a successful read.
int32_t watcher_read(void);
int32_t watcher_counts(void);

// Events 0..3 mean boot success, write success, write failure and read failure.
int32_t watcher_report(int32_t event, int32_t counts, int32_t pressed, int32_t percent);
