#ifdef NDEBUG
#error Watcher host tests need assertions enabled
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "control.h"
#include "policy.h"

static int writes;
static int32_t last_percent;
static int32_t write_error;

int32_t esp_blood_set_brightness(int32_t percent)
{
    writes++;
    last_percent = percent;
    return write_error;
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

int main(void)
{
    watcher_state_t state = {.percent = 100};
    assert(watcher_apply(&state, 0, true) == WATCHER_APPLIED);
    assert(writes == 1 && last_percent == 50 && state.percent == 50 && !state.pressed);
    writes = 0;
    assert(watcher_sample(&state, 0, false) == WATCHER_IDLE);
    assert(writes == 0);
    assert(watcher_sample(&state, 7, false) == WATCHER_APPLIED);
    assert(writes == 1 && last_percent == 57 && state.percent == 57);

    write_error = 0x103;
    assert(watcher_sample(&state, -10, false) == WATCHER_FAILED);
    assert(writes == 2 && last_percent == 47 && state.percent == 57);
    write_error = 0;
    assert(watcher_sample(&state, -2, false) == WATCHER_APPLIED);
    assert(writes == 3 && last_percent == 55 && state.percent == 55);

    assert(watcher_sample(&state, INT32_MAX, false) == WATCHER_APPLIED);
    assert(writes == 4 && last_percent == 100 && state.percent == 100);
    assert(watcher_sample(&state, INT32_MIN, false) == WATCHER_APPLIED);
    assert(writes == 5 && last_percent == 0 && state.percent == 0);

    assert(watcher_sample(&state, INT32_MAX, true) == WATCHER_APPLIED);
    assert(writes == 6 && last_percent == 50 && state.percent == 50);
    assert(watcher_sample(&state, 0, true) == WATCHER_IDLE);
    assert(writes == 6);
    assert(watcher_sample(&state, -8, true) == WATCHER_APPLIED);
    assert(writes == 7 && last_percent == 42 && state.percent == 42);
    assert(watcher_sample(&state, 0, false) == WATCHER_IDLE);
    assert(watcher_sample(&state, 0, true) == WATCHER_APPLIED);
    assert(writes == 8 && last_percent == 50 && state.percent == 50);
    puts("Watcher control and callback tests passed");
    verify_policy();
    return 0;
}
