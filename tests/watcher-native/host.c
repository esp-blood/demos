#ifdef NDEBUG
#error Watcher host tests need assertions enabled
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "watcher_native.h"

extern int32_t blood_main(void);

// One row per simulated wheel sample. The first row seeds the phase.
// A button read failure interrupts an otherwise sustained press.
static const struct { int phase, button, level; } samples[] = {
    {0, 0, 50}, {2, 0, 51}, {2, 0, 51}, {-8, 1, 51}, {0, 1, 50}, {1, -8, 49},
    {1, 1, 49}, {1, 1, 49}, {1, 1, 50}, {0, 1, 51}, {0, 0, 51}, {0, 0, 51},
    {0, 0, 51}, {0, 1, 51}, {0, 1, 51}, {0, 1, 50}, {0, 0, 50}, {0, 0, 50},
    {0, 0, 50},
};
enum { COUNT = sizeof samples / sizeof samples[0] };
enum fault { NONE, BUS, INIT, FRAME, PWM, REDRAW };
static struct {
    enum fault fault;
    int sample, level, commands, terminal, captures;
    int fields[2], used, edges, recoveries;
    uint32_t time, next_command;
} state;
static int pixels[412][412];

static void check_level(int percent)
{
    int lit = 0;
    for (int x = 0; x < 412; ++x)
        lit += pixels[320][x] == 0xf92a;
    assert(lit == 2 * percent);
}

int32_t esp32s3_timer_start(int32_t divider)
{
    assert(divider == 80);
    state.time = UINT32_MAX - 50000;
    return 0;
}

int32_t esp32s3_timer_capture(int32_t polls)
{
    ++state.captures;
    assert(polls > 0 && state.captures < 100);
    state.time += 35000;
    return state.sample == COUNT - 1 ? -8 : 0;
}

uint32_t esp32s3_timer_low(void) { return state.time; }
int32_t watcher_bus_init(void) { return state.fault == BUS ? -8 : 0; }
int32_t watcher_wheel_init(void) { return 0; }
int32_t watcher_backlight_init(void) { return 0; }

int32_t esp32s3_i2c0_read_reg(int32_t addr, int32_t index, int32_t polls)
{
    // SDK boards/sensecap-watcher/board.blood, PCA9535 P1 latch and direction.
    assert(addr == 0x21 && (index == 3 || index == 7) && polls > 0);
    return 255;
}

uint32_t esp_blood_load32(uint32_t address)
{
    assert(address == 0x60019024); // LEDC_LSCH1_DUTY_R, ESP32-S3 soc/ledc_reg.h v6.0.2
    return (uint32_t)(state.level * 1024 / 100) << 4;
}

int32_t watcher_button(int32_t polls)
{
    assert(polls > 0 && state.fault != BUS);
    return state.sample < 0 ? 0 : samples[state.sample].button;
}

int32_t watcher_wheel_read(void)
{
    if (state.sample >= 0) assert(state.level == samples[state.sample].level);
    if (state.sample == 2) check_level(51);
    if (state.sample == 6) check_level(49);
    ++state.sample;
    assert(state.sample < COUNT);
    return samples[state.sample].phase;
}

int32_t watcher_wheel_step(int32_t previous, int32_t current)
{
    if ((previous == 0 && current == 2) || (previous == 1 && current == 0)) return 1;
    assert((previous == 2 && current == 0) || (previous == 0 && current == 1));
    return -1;
}

int32_t watcher_lcd_power_on(int32_t polls)
{
    assert(polls > 0);
    state.next_command = state.time + 50000;
    return 0;
}

int32_t watcher_panel_attach(int32_t polls)
{
    assert(polls > 0 && (int32_t)(state.time - state.next_command) >= 0);
    return 0;
}

// SDK docs/watcher-panel.md and SPD2010 1.0.2 startup records.
int32_t watcher_panel_init_count(void) { return 408; }

int32_t watcher_panel_init_step(int32_t index, int32_t polls)
{
    assert(polls > 0 && index == state.commands);
    ++state.commands;
    assert((int32_t)(state.time - state.next_command) >= 0);
    if (state.fault == INIT && index == 2) return -8;
    int ms = index == 0 ? 20 : index == 405 ? 120 : 0;
    state.next_command = state.time + ms * 1000;
    return ms;
}

int32_t watcher_panel_fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t color, int32_t polls)
{
    assert(state.commands == 408 && polls > 0);
    assert(w > 0 && h > 0 && w <= 32 && h <= 32 && w * h <= 32);
    assert(x >= 0 && y >= 0 && x <= 412 - w && y <= 412 - h);
    assert(color >= 0 && color <= UINT16_MAX);
    if (state.fault == FRAME || (state.fault == REDRAW && state.level != 0)) return -8;
    for (int j = y; j < y + h; ++j)
        for (int i = x; i < x + w; ++i)
            pixels[j][i] = color;
    return 0;
}

int32_t watcher_backlight_set(int32_t level)
{
    if (state.sample < 0) {
        for (int y = 0; y < 412; ++y)
            for (int x = 0; x < 412; ++x)
                assert(pixels[y][x] >= 0);
        assert(level == 50 && pixels[96][205] == 0xf92a && pixels[176][80] == 0xffff);
        assert(pixels[280][160] == 0xf800 && pixels[280][200] == 0x07e0 && pixels[280][240] == 0x001f);
        check_level(level);
    } else if (state.fault == PWM) return -8;
    state.level = level;
    return 0;
}

int32_t esp_println_word(uint32_t value, int32_t count, int32_t polls)
{
    assert(value && count > 0 && polls > 0);
    return 0;
}

int32_t esp_println_decimal(int32_t value, int32_t polls)
{
    assert(polls > 0 && state.used < 2);
    state.fields[state.used++] = value;
    return 0;
}

int32_t esp_println_end(int32_t polls)
{
    assert(polls > 0 && state.used == 2);
    int id = state.fields[0], value = state.fields[1];
    state.used = 0;
    if (id == 22) {
        assert(value == 1 - state.edges % 2);
        ++state.edges;
    }
    if (id == 25) {
        assert(value == (state.recoveries ? 0 : -8));
        ++state.recoveries;
    }
    if (id == 99) state.terminal = value;
    return 0;
}

static void run(enum fault fault, int result, int terminal, int level)
{
    memset(&state, 0, sizeof state);
    memset(pixels, -1, sizeof pixels);
    state.sample = -1;
    state.fault = fault;
    int status = blood_main();
    assert(status == result && !blood_last_trap_code());
    assert(state.terminal == terminal && state.level == level);
}

int main(void)
{
    run(BUS, -2, 0, 0);
    run(INIT, -1, -11, 0);
    assert(state.commands == 3);
    run(FRAME, -1, -14, 0);
    run(PWM, -1, -26, 50);
    run(REDRAW, -1, -27, 51);
    run(NONE, -1, -20, 50);
    assert(state.sample == COUNT - 1 && state.edges == 4 && state.recoveries == 2);
    check_level(50);
    puts("Watcher native host passed: panel, wheel, debounce, I2C recovery, timer wrap and faults");
}
