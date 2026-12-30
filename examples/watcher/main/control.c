#include "control.h"
#include "policy.h"

watcher_result_t watcher_apply(watcher_state_t *state, int32_t counts, bool reset)
{
    const int32_t next = watcher_step(state->percent, counts, reset);
#if !defined(WATCHER_BASELINE) && !defined(ESP_PLATFORM)
    // Host static libraries return zero on a trap. Freestanding Xtensa traps abort.
    if (blood_last_trap_code() != 0) {
        return WATCHER_FAILED;
    }
#endif
    if (next < 0 || next > 100) {
        return WATCHER_FAILED;
    }
    state->percent = next;
    return WATCHER_APPLIED;
}

watcher_result_t watcher_sample(watcher_state_t *state, int32_t counts, bool pressed)
{
    const bool reset = pressed && !state->pressed;
    state->pressed = pressed;
    if (!counts && !reset) {
        return WATCHER_IDLE;
    }
    return watcher_apply(state, counts, reset);
}
