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
enum scenario {
    NONE, BUS, INIT, FRAME, PWM, REDRAW, TOUCH_OFFLINE, TOUCH,
    CHIME_FAILED, CONTACT, HOLD_ON, HOLD_OFF, HOLD_FAILED, POWER_LOST,
    RAW_TIMEOUT, RAW_FAILED, ICON_FAILED, ICON_REDRAW, PROBE_FAILED, MAP_FAILED, BAD_RAM,
    RETENTION, STACK, BUS_RECOVERED
};
static struct {
    enum scenario scenario;
    int sample, level, commands, terminal, captures;
    int fields[2], used, edges, recoveries;
    int touch_init, touch_reads, touch_reports;
    int windows, audio_failed, play_errors, plays, held, hold_calls, raw_reads, battery_reads;
    int beats, reports, guard_reads, mapped, ram_reads, ram_writes, bus_resets;
    uint32_t time, next_command, next_touch, guard[2048];
    unsigned writes;
    int16_t pcm[6120];
} state;
static int pixels[412][412];
// examples/watcher-native/memory.blood probes one word in each 64 KiB page.
enum { RAM = 0x3c000000, SIZE = 8 * 1024 * 1024, GUARD = 0x3fcc4000 };
static uint32_t psram[SIZE / 65536];

static int long_press(void)
{
    return state.scenario == HOLD_ON || state.scenario == HOLD_OFF ||
           state.scenario == HOLD_FAILED || state.scenario == ICON_REDRAW;
}

static int turn_wheel(void)
{
    return state.scenario == NONE || state.scenario == TOUCH_OFFLINE ||
           state.scenario == REDRAW || state.scenario == PWM;
}

static int wait_for_heartbeat(void)
{
    return long_press() || state.scenario == POWER_LOST || state.scenario == PROBE_FAILED ||
           state.scenario == MAP_FAILED || state.scenario == BAD_RAM ||
           state.scenario == RETENTION || state.scenario == STACK;
}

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
    state.time += state.sample >= 0 && wait_for_heartbeat() ? 350000 : 35000;
    return state.sample == COUNT - 1 ? -8 : 0;
}

uint32_t esp32s3_timer_low(void) { return state.time; }
int32_t watcher_bus_init(void)
{
    return state.scenario == BUS || state.scenario == BUS_RECOVERED ? -8 : 0;
}

int32_t watcher_bus_recover(int32_t polls)
{
    assert(polls > 0 && (state.scenario == BUS || state.scenario == BUS_RECOVERED ||
                         state.scenario == POWER_LOST));
    ++state.bus_resets;
    return state.scenario == BUS ? -8 : 0;
}

int32_t watcher_wheel_init(void) { return 0; }
int32_t watcher_backlight_init(void) { return 0; }

int32_t esp32s3_i2c0_read_reg(int32_t addr, int32_t index, int32_t polls)
{
    // SDK boards/sensecap-watcher/board.blood, PCA9535 P1 latch and direction.
    assert(addr == 0x21 && (index == 3 || index == 7) && polls > 0);
    return index == 7 && state.held ? 0xfb : 0xff;
}

int32_t watcher_battery_status(int32_t polls)
{
    assert(polls > 0);
    ++state.battery_reads;
    if (state.scenario == POWER_LOST) return state.battery_reads == 1 ? 3 : -8;
    if (state.scenario == HOLD_OFF) return 5;
    if (state.scenario == CONTACT) return 0;
    return 11; // VBUS and CHRG, plus the independent fourth input.
}

int32_t watcher_battery_raw(int32_t polls)
{
    ++state.raw_reads;
    assert(polls > 0 && state.raw_reads == 1);
    if (state.scenario == RAW_FAILED) return -9;
    if (state.scenario == RAW_TIMEOUT) return -2;
    return 1976;
}

int32_t watcher_battery_hold(int32_t enable, int32_t polls)
{
    assert(polls > 0 && long_press() && state.sample >= 6);
    ++state.hold_calls;
    assert(enable == !state.held && state.hold_calls == 1);
    if (state.scenario == HOLD_FAILED) return -8;
    state.held = enable;
    return 0;
}

int32_t esp32s3_psram_probe(int32_t polls)
{
    assert(polls > 0 && !state.mapped);
    return state.scenario == PROBE_FAILED ? -2 : SIZE;
}

int32_t esp32s3_psram_map(int32_t bytes, int32_t polls)
{
    assert(bytes == SIZE && polls > 0 && !state.mapped && state.scenario != PROBE_FAILED);
    if (state.scenario == MAP_FAILED) return -2;
    memset(psram, 0, sizeof psram);
    state.mapped = 1;
    return RAM;
}

// Reserved scratch ranges in the native linker script and chime.blood.
// The host never dereferences a target address.
void esp_blood_store32(uint32_t address, uint32_t value)
{
    assert(!(address & 3));
    if (address >= RAM && address < RAM + SIZE) {
        assert(state.mapped && (address & 65535) == 0x100);
        ++state.ram_writes;
        psram[(address - RAM) / 65536] = value;
        return;
    }
    if (address >= GUARD && address < GUARD + sizeof state.guard) {
        state.guard[(address - GUARD) / 4] = value;
        return;
    }
    assert(!state.audio_failed);
    if (state.writes < 6120) {
        assert(address == 0x3fcb0000 + state.writes * 4);
        assert((value >> 16) == (value & 0xffff));
        state.pcm[state.writes] = (int16_t)value;
    } else {
        assert(state.writes < 6123 && address == 0x3fcb6000 + (state.writes - 6120) * 4);
        assert(value == 0);
    }
    ++state.writes;
}

int32_t watcher_speaker_sequence(uint32_t src, int32_t blocks, uint32_t desc, int32_t polls)
{
    assert(src == 0x3fcb0000 && blocks == 6 && desc == 0x3fcb6000 && polls > 0);
    assert(state.writes == 6123 && !state.audio_failed);
    int sum = 0;
    for (int i = 0; i < 6120; ++i) {
        int sample = state.pcm[i];
        int start = i < 3060 ? 1148 : 3188;
        int end = i < 3060 ? 2940 : 6004;
        if (i < start || i >= end) assert(!sample);
        assert(sample >= -24576 && sample <= 24576);
        if (i >= start + 128 && i <= end - 128) {
            int phase = ((i - start) / (i < 3060 ? 2 : 1)) % 16;
            if (phase == 4) assert(sample == 24576);
            if (phase == 12) assert(sample == -24576);
        }
        sum += sample;
    }
    assert(!sum);
    state.writes = 0;
    ++state.plays;
    state.audio_failed = state.scenario == CHIME_FAILED;
    return state.audio_failed ? -5 : 0;
}

uint32_t esp_blood_load32(uint32_t address)
{
    if (address >= RAM && address < RAM + SIZE) {
        assert(state.mapped && (address & 65535) == 0x100);
        ++state.ram_reads;
        if (state.scenario == BAD_RAM || (state.scenario == RETENTION && state.sample >= 0))
            state.mapped = 0;
        return psram[(address - RAM) / 65536] ^ !state.mapped;
    }
    if (address >= GUARD && address < GUARD + sizeof state.guard) {
        assert(!(address & 3));
        ++state.guard_reads;
        if (state.scenario == STACK && state.sample >= 0) return 0;
        return state.guard[(address - GUARD) / 4];
    }
    assert(address == 0x60019024); // LEDC_LSCH1_DUTY_R, ESP32-S3 soc/ledc_reg.h v6.0.2
    return (uint32_t)(state.level * 1024 / 100) << 4;
}

int32_t watcher_button(int32_t polls)
{
    assert(polls > 0 && state.scenario != BUS);
    if (state.sample < 0) return 0;
    if (long_press()) return state.sample <= 14;
    return turn_wheel() ? samples[state.sample].button : 0;
}

int32_t watcher_touch_init(int32_t polls)
{
    ++state.touch_init;
    assert(state.touch_init == 1 && state.level == 50 && polls > 0);
    state.next_touch = state.time + 50000;
    return state.scenario == TOUCH_OFFLINE ? -8 : 0;
}

static int32_t touch(int x, int y)
{
    return 1 + (y << 9) + x;
}

int32_t watcher_touch_read(int32_t polls)
{
    assert(state.touch_init && state.scenario != TOUCH_OFFLINE && polls > 0);
    assert((int32_t)(state.time - state.next_touch) >= 0);
    ++state.touch_reads;
    if (state.touch_reads == 1) {
        state.next_touch = state.time + 100000;
        return touch(343, 320); // Wakeup sample must not set brightness.
    }
    state.next_touch = state.time + 3000;
    if (state.scenario == CHIME_FAILED || state.scenario == CONTACT) {
        // Keep one contact down while moving across the logo. The touch
        // marker must leave the independently painted power icon intact.
        if (state.touch_reads <= 5) return touch(200 + state.touch_reads, 96);
        if (state.touch_reads == 10) return touch(214, 361);
        if (state.touch_reads == 11) assert(pixels[361][214] == 0);
        return 0;
    }
    if (state.scenario != TOUCH) return 0;

    // Samples are 35,000 ticks apart. Check the previous frame before
    // providing the next touch. The marker expires after 100,000 ticks.
    switch (state.touch_reads) {
    case 2: assert(state.level == 50); return touch(205, 96);
    case 3:
        assert(pixels[96][205] == 0x07ff && pixels[88][205] == 0x07ff);
        assert(pixels[96][197] == 0x07ff && pixels[88][197] != 0x07ff);
        break;
    case 5: assert(pixels[96][205] == 0x07ff); break;
    case 6: assert(pixels[96][205] == 0xf92a); return -8;
    case 7: assert(state.level == 50); return touch(68, 320);
    case 9: check_level(5); return touch(343, 320);
    case 11: check_level(100); return touch(122, 320);
    case 13: check_level(20); return touch(205, 320);
    case 15: check_level(50); return touch(411, 411);
    case 16: assert(pixels[411][411] == 0x07ff); break;
    }
    return 0;
}

int32_t watcher_wheel_read(void)
{
    if (!turn_wheel()) {
        ++state.sample;
        assert(state.sample < COUNT);
        return 0;
    }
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
    if (state.scenario == INIT && index == 2) return -8;
    int ms = index == 0 ? 20 : index == 405 ? 120 : 0;
    state.next_command = state.time + ms * 1000;
    return ms;
}

int32_t watcher_panel_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t color, int32_t polls)
{
    assert(state.commands == 408 && polls > 0);
    assert(w > 0 && h > 0 && w <= 412 && h <= 412);
    assert(x >= 0 && y >= 0 && x <= 412 - w && y <= 412 - h);
    assert(color >= 0 && color <= UINT16_MAX);
    ++state.windows;
    if (state.scenario == FRAME || (state.scenario == REDRAW && y == 320 && state.level != 0)) return -8;
    if (y >= 352 && (state.scenario == ICON_FAILED ||
        (state.scenario == ICON_REDRAW && state.hold_calls))) return -8;
    for (int j = y; j < y + h; ++j)
        for (int i = x; i < x + w; ++i)
            pixels[j][i] = color;
    return 0;
}

int32_t watcher_panel_fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t color, int32_t polls)
{
    assert(w > 0 && h > 0 && w <= 32 && h <= 32 && w * h <= 32);
    return watcher_panel_rect(x, y, w, h, color, polls);
}

int32_t watcher_backlight_set(int32_t level)
{
    if (state.sample < 0) {
        for (int y = 0; y < 412; ++y)
            for (int x = 0; x < 412; ++x)
                assert(pixels[y][x] >= 0);
        // FNV-1a over RGB565 words above the slider in the original 21a74e2 frame.
        uint32_t artwork = 2166136261u;
        for (int y = 0; y < 320; ++y)
            for (int x = 0; x < 412; ++x)
                artwork = (artwork ^ (uint32_t)pixels[y][x]) * 16777619u;
        assert(artwork == 0xba2cbba5 && state.windows < 200);
        assert(level == 50 && pixels[96][205] == 0xf92a && pixels[176][80] == 0xffff);
        assert(pixels[280][160] == 0xf800 && pixels[280][200] == 0x07e0 && pixels[280][240] == 0x001f);
        check_level(level);
    } else if (state.scenario == PWM) return -8;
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
    if (id == 0) assert(value == 5301);
    if (id == 23 || state.reports) {
        static const int heartbeat[] = {23, 30, 31, 33, 34, 35, 36, 38};
        assert(id == heartbeat[state.reports]);
        ++state.reports;
        if (id == 34) assert(value == state.beats);
        if (id == 35 && state.scenario == POWER_LOST) assert(value == -8);
        if (id == 36) {
            int status = 0;
            if (state.scenario == PROBE_FAILED) status = -50;
            if (state.scenario == MAP_FAILED) status = -51;
            if (state.scenario == BAD_RAM) status = -2;
            if (state.scenario == RETENTION) status = -1;
            assert(value == status);
        }
        if (id == 38) {
            assert(value == (state.scenario == STACK ? -1 : 0) && state.guard_reads > 2048);
            ++state.beats;
            state.reports = 0;
        }
    }
    if (id == 22) {
        assert(value == 1 - state.edges % 2);
        ++state.edges;
    }
    if (id == 25) {
        assert(value == (state.recoveries ? 0 : -8));
        ++state.recoveries;
    }
    if (id == 42) {
        assert(value == (state.touch_reports ? 0 : -8));
        ++state.touch_reports;
    }
    if (id == 46 && value < 0) {
        assert(state.audio_failed && value == -5);
        ++state.play_errors;
    }
    if (id == 99) state.terminal = value;
    return 0;
}

static void run(enum scenario scenario, int result, int terminal, int level)
{
    memset(&state, 0, sizeof state);
    memset(pixels, -1, sizeof pixels);
    state.sample = -1;
    state.scenario = scenario;
    state.held = scenario == HOLD_OFF;
    int status = blood_main();
    assert(status == result && !blood_last_trap_code());
    assert(state.terminal == terminal && state.level == level);
    assert(!state.writes && !state.reports);
    if (wait_for_heartbeat() && terminal == -20) assert(state.beats >= 2);
}

int main(void)
{
    run(BUS, -2, 0, 0);
    assert(state.bus_resets == 1);
    run(BUS_RECOVERED, -1, -20, 50);
    assert(state.bus_resets == 1);
    run(RAW_FAILED, -37, 0, 0);
    assert(state.raw_reads == 1 && !state.commands && !state.plays && !state.mapped);
    run(INIT, -1, -11, 0);
    assert(state.commands == 3);
    run(FRAME, -1, -14, 0);
    run(ICON_FAILED, -1, -17, 0);
    run(ICON_REDRAW, -1, -17, 50);
    assert(state.hold_calls == 1);
    run(PWM, -1, -26, 50);
    run(REDRAW, -1, -27, 51);
    run(NONE, -1, -20, 50);
    assert(state.sample == COUNT - 1 && state.edges == 4 && state.recoveries == 2);
    check_level(50);
    assert(state.mapped && state.ram_reads == 128 && state.ram_writes == 128);
    assert(state.plays == 1 && !state.hold_calls);
    run(TOUCH_OFFLINE, -1, -20, 50);
    assert(state.touch_init == 1 && !state.touch_reads && state.edges == 4);
    run(TOUCH, -1, -20, 50);
    assert(state.touch_reads >= 18 && state.touch_reports == 2 && pixels[411][411] == 0);
    check_level(50);
    assert(state.plays == 2);
    run(CHIME_FAILED, -1, -20, 50);
    assert(state.audio_failed && state.plays == 1 && state.play_errors == 1);
    run(CONTACT, -1, -20, 50);
    assert(state.plays == 2 && pixels[354][186] == 0x9cd3);
    run(HOLD_ON, -1, -20, 50);
    assert(state.hold_calls == 1 && state.held && pixels[361][214] == 0xffff);
    assert(pixels[354][186] == 0xfde0);
    assert(state.ram_writes == 128 * (1 + state.beats));
    assert(state.ram_reads == 128 * (1 + 2 * state.beats));
    run(HOLD_OFF, -1, -20, 50);
    assert(state.hold_calls == 1 && !state.held && pixels[361][214] == 0);
    assert(pixels[354][186] == 0x07ed);
    run(HOLD_FAILED, -1, -47, 50);
    assert(state.hold_calls == 1 && !state.held && pixels[361][214] == 0);
    run(POWER_LOST, -1, -20, 50);
    assert(pixels[354][186] == 0x9cd3 && state.bus_resets > 0);
    run(RAW_TIMEOUT, -1, -20, 50);
    assert(state.raw_reads == 1);
    run(PROBE_FAILED, -1, -20, 50);
    assert(!state.mapped && !state.ram_reads && !state.ram_writes);
    run(MAP_FAILED, -1, -20, 50);
    assert(!state.mapped && !state.ram_reads && !state.ram_writes);
    run(BAD_RAM, -1, -20, 50);
    assert(state.ram_reads == 1);
    run(RETENTION, -1, -20, 50);
    assert(state.ram_reads == 129);
    run(STACK, -1, -38, 50);
    assert(state.beats == 1);
    puts("Watcher host passed: graphics, controls, power, PSRAM, audio, timer wrap and faults");
    return 0;
}
