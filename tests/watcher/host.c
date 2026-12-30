#ifdef NDEBUG
#error Watcher host tests need assertions enabled
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "port.h"
#ifdef WATCHER_BASELINE
#include "policy.h"
#else
#include "watcher.h"
#endif

enum phase { DISPLAY, KNOB, WIDTH, HEIGHT, PIXEL, DRAW, WRITE, REPORT, WAIT, READ, COUNTS, STOP, DIRECT };
enum event { IDLE = -1, BOOT, APPLIED, WRITE_ERROR, READ_ERROR };

typedef struct {
    int32_t pressed, counts;
    int32_t target;  // -1 expects no write
    enum event event;
    int32_t committed;
} sample_t;

static struct {
    enum phase phase, fault;
    int32_t width, height, x, y;
    const sample_t *sample, *end;
} panel;

static int writes;
static int32_t last_percent;
static int32_t write_error;

static int32_t advance(enum phase current, enum phase next)
{
    assert(panel.phase == current);
    if (panel.fault == current) {
        panel.phase = STOP;
        return 0x103;
    }
    panel.phase = next;
    return 0;
}

int32_t watcher_display_init(void)
{
    return advance(DISPLAY, KNOB);
}

int32_t watcher_knob_init(void)
{
    return advance(KNOB, WIDTH);
}

int32_t watcher_width(void)
{
    advance(WIDTH, HEIGHT);
    return panel.width;
}

int32_t watcher_height(void)
{
    advance(HEIGHT, PIXEL);
    return panel.height;
}

int32_t watcher_pixel(int32_t x, int32_t color)
{
    assert(panel.width > 0 && panel.width <= UINT16_MAX);
    assert(panel.height > 0 && panel.height <= UINT16_MAX);
    assert(x == panel.x && x < panel.width);
    // The first pixel in band n is ceil(n * width / 7).
    int band = 0;
    while (x >= ((band + 1) * panel.width + 6) / 7) {
        ++band;
    }
    assert(color == (band & 1 ? UINT16_MAX : 0));
    ++panel.x;
    return advance(PIXEL, panel.x == panel.width ? DRAW : PIXEL);
}

int32_t watcher_draw(int32_t y)
{
    assert(y == panel.y && y < panel.height);
    ++panel.y;
    return advance(DRAW, panel.y == panel.height ? WRITE : DRAW);
}

int32_t esp_blood_set_brightness(int32_t percent)
{
    if (panel.phase == DIRECT) {
        writes++;
        last_percent = percent;
        return write_error;
    }
    advance(WRITE, REPORT);
    assert(panel.sample < panel.end && percent == panel.sample->target);
    return panel.sample->event == WRITE_ERROR ? 0x103 : 0;
}

int32_t watcher_wait(int32_t ms)
{
    assert(ms == 40);
    advance(WAIT, READ);
    ++panel.sample;
    if (panel.sample == panel.end) {
        panel.phase = STOP;
        return 1;
    }
    return 0;
}

int32_t watcher_read(void)
{
    assert(panel.sample < panel.end);
    advance(READ, panel.sample->pressed < 0 ? REPORT : COUNTS);
    return panel.sample->pressed;
}

int32_t watcher_counts(void)
{
    assert(panel.sample < panel.end);
    advance(COUNTS, panel.sample->event == IDLE ? WAIT : WRITE);
    return panel.sample->counts;
}

int32_t watcher_report(int32_t event, int32_t counts, int32_t pressed, int32_t percent)
{
    advance(REPORT, WAIT);
    const sample_t *sample = panel.sample;
    assert(event == sample->event && percent == sample->committed);
    assert(counts == sample->counts && pressed == (event == READ_ERROR ? 0 : sample->pressed));
    return 0;
}

static void verify_count(int32_t current, int32_t counts)
{
    int32_t expected;
    if (counts < -current) {
        expected = 0;
    } else if (counts > 100 - current) {
        expected = 100;
    } else {
        expected = current + counts;
    }

    for (int reset = 0; reset <= 1; ++reset) {
        const int32_t target = reset ? 50 : expected;
        for (int fail = 0; fail <= 1; ++fail) {
            const int before = writes;
            write_error = fail ? -1 : 0;
            const int32_t result = watcher_step(current, counts, reset);
#ifndef WATCHER_BASELINE
            assert(blood_last_trap_code() == 0);
#endif
            assert(writes == before + 1);
            assert(last_percent == target);
            assert(result == (fail ? -1 : target));
        }
    }
}

static void verify_policy(void)
{
    writes = 0;
    for (int32_t current = 0; current <= 100; ++current) {
        for (int32_t counts = -101; counts <= 101; ++counts) {
            verify_count(current, counts);
        }
        verify_count(current, INT32_MIN);
        verify_count(current, INT32_MAX);
    }
    assert(writes == 101 * 205 * 2 * 2);
    printf("Watcher policy passed %d direct calls with one callback each\n", writes);
}

static void run(int32_t width, int32_t height, enum phase fault, const sample_t *samples, size_t length)
{
    panel.phase = DISPLAY;
    panel.fault = fault;
    panel.width = width;
    panel.height = height;
    panel.x = panel.y = 0;
    panel.sample = samples;
    panel.end = samples + length;

    const int32_t result = watcher_run();
#ifndef WATCHER_BASELINE
    assert(blood_last_trap_code() == 0);
#endif
    if (width < 1 || width > UINT16_MAX || height < 1 || height > UINT16_MAX) {
        assert(result == -1 && panel.x == 0);
        assert(panel.phase == PIXEL || (panel.phase == HEIGHT && (width < 1 || width > UINT16_MAX)));
    } else {
        assert(panel.phase == STOP);
        assert(result == (length ? samples[length - 1].committed : -1));
    }
}

int main(void)
{
    // First row is boot. Each later row expects one wait and one input sample.
    const sample_t normal[] = {
        // button, counts, target, event, committed level
        { 0,         0,  50, BOOT,         50},
        { 0,         0,  -1, IDLE,         50},
        { 0,         7,  57, APPLIED,      57},
        { 0,       -10,  47, WRITE_ERROR,  57},
        { 0,        -2,  55, APPLIED,      55},
        { 0, INT32_MAX, 100, APPLIED,     100},
        { 0, INT32_MIN,   0, APPLIED,       0},
        { 1, INT32_MAX,  50, APPLIED,      50},
        { 1,         0,  -1, IDLE,         50},
        { 1,        -8,  42, APPLIED,      42},
        {-1,         0,  -1, READ_ERROR,   42},
        { 1,         0,  -1, IDLE,         42},
        { 0,         0,  -1, IDLE,         42},
        { 1,         0,  50, WRITE_ERROR,  42},
        { 1,         0,  -1, IDLE,         42},
        { 1,         1,  43, APPLIED,      43},
        { 0,         0,  -1, IDLE,         43},
        { 1,         0,  50, APPLIED,      50},
        { 0,       -50,   0, APPLIED,       0},
    };
    const sample_t boot_error[] = {
        { 0,         0,  50, WRITE_ERROR, 100},
        { 0,        -5,  95, APPLIED,      95},
    };
    run(17, 3, STOP, normal, sizeof normal / sizeof *normal);
    run(1, 1, STOP, boot_error, sizeof boot_error / sizeof *boot_error);
    run(UINT16_MAX, UINT16_MAX, STOP, normal, 1);

    const enum phase failures[] = {DISPLAY, KNOB, PIXEL, DRAW};
    for (size_t i = 0; i < sizeof failures / sizeof *failures; ++i) {
        run(17, 3, failures[i], normal, 0);
    }
    const int32_t invalid[] = {-1, 0, 65536};
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; ++i) {
        run(invalid[i], 3, STOP, normal, 0);
        run(17, invalid[i], STOP, normal, 0);
    }
    puts("Watcher boot, drawing, input and recovery checks passed");
    panel.phase = DIRECT;
    verify_policy();
    return 0;
}
