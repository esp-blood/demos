#include "policy.h"

// Independent C reference. Only the comparison build links this file.
enum { BOOTED, APPLIED, WRITE_FAILED, READ_FAILED };

static int draw_bars(void)
{
    const int32_t width = watcher_width();
    const int32_t height = watcher_height();
    if (width < 1 || width > UINT16_MAX || height < 1 || height > UINT16_MAX) {
        return -1;
    }
    for (int32_t x = 0; x < width; ++x) {
        const int32_t band = 7 * x / width;
        if (watcher_pixel(x, band % 2 ? UINT16_MAX : 0) != 0) {
            return -1;
        }
    }
    for (int32_t y = 0; y < height; ++y) {
        if (watcher_draw(y) != 0) {
            return -1;
        }
    }
    return 0;
}

int32_t watcher_run(void)
{
    if (watcher_display_init() != 0 || watcher_knob_init() != 0 || draw_bars() != 0) {
        return -1;
    }

    // CodeCraft e9305c7, sensecap-watcher/targets/bsp/include/bsp_display.h
    // specifies 100% brightness after successful display initialization.
    const int32_t initial = watcher_step(100, 0, 1);
    int32_t percent = initial < 0 ? 100 : initial;
    watcher_report(initial < 0 ? WRITE_FAILED : BOOTED, 0, 0, percent);

    int32_t previous = 0;
    while (watcher_wait(40) == 0) {
        const int32_t pressed = watcher_read();
        if (pressed < 0) {
            watcher_report(READ_FAILED, 0, 0, percent);
            continue;
        }
        const int32_t counts = watcher_counts();
        const int32_t reset = pressed && !previous;
        previous = pressed;
        if (!counts && !reset) {
            continue;
        }
        const int32_t next = watcher_step(percent, counts, reset);
        if (next >= 0) {
            percent = next;
        }
        watcher_report(next < 0 ? WRITE_FAILED : APPLIED, counts, pressed, percent);
    }
    return percent;
}
