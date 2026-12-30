#ifdef NDEBUG
#error Watcher graphics tests need assertions enabled
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "watcher_native.h"

// The 412 x 412 Watcher profile and tile coordinates are defined by ui.blood.
// This software panel accepts both legacy tiles and larger RGB565 windows.
typedef uint16_t frame[412][412];
static frame pixels, saved;
static int calls, fail, writes;

int32_t watcher_panel_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t c, int32_t polls)
{
    assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 412 && y + h <= 412);
    assert(c >= 0 && c <= 65535 && polls == 65535);
    if (++calls == fail) return -3;
    for (int j = y; j < y + h; ++j)
        for (int i = x; i < x + w; ++i)
            pixels[j][i] = c;
    writes += w * h;
    return 0;
}

int32_t watcher_panel_fill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t c, int32_t polls)
{
    assert(w * h <= 32);
    return watcher_panel_rect(x, y, w, h, c, polls);
}

static void check_marker(int x, int y)
{
    int point = 1 + (y << 9) + x;
    assert(!ui_mark(point, 1) && !ui_mark(point, 0) && !blood_last_trap_code());
}

static void power(void)
{
    static frame images[17];
    for (int flag = -1; flag < 16; ++flag) {
        assert(!ui_home() && !ui_level(50));
        memcpy(saved, pixels, sizeof pixels);
        calls = 0;
        assert(!ui_power(flag) && !blood_last_trap_code());
        int windows = calls;
        assert(windows > 0 && windows <= 22);
        for (int y = 0; y < 412; ++y)
            for (int x = 0; x < 412; ++x)
                if (x < 184 || x > 227 || y < 352 || y > 375)
                    assert(pixels[y][x] == saved[y][x]);
        assert(pixels[354][186] != 0);
        memcpy(images[flag + 1], pixels, sizeof pixels);
        for (fail = 1; fail <= windows; ++fail) {
            calls = 0;
            assert(ui_power(flag) == -3 && calls == fail && !blood_last_trap_code());
        }
        fail = 0;
    }
    // Ignore P1.5. With USB absent all four charger combinations look alike.
    for (int i = -1; i < 16; ++i) {
        for (int j = -1; j < 16; ++j) {
            int same = i == j || (i >= 0 && j >= 0 &&
                ((i & 7) == (j & 7) || (!(i & 1) && !(j & 1))));
            assert((memcmp(images[i + 1], images[j + 1], sizeof pixels) == 0) == same);
            memcpy(pixels, images[i + 1], sizeof pixels);
            assert(!ui_power(j) && !memcmp(images[j + 1], pixels, sizeof pixels));
            for (int y = 344; y <= 384; y += 8)
                for (int x = 176; x <= 236; x += 4)
                    check_marker(x, y);
            assert(!memcmp(images[j + 1], pixels, sizeof pixels));
        }
    }
}

static void emit(void)
{
    // Keep the fixture independent of host byte order.
    for (int y = 0; y < 412; ++y) {
        unsigned char row[824];
        for (int x = 0; x < 412; ++x) {
            row[2 * x] = pixels[y][x] & 255;
            row[2 * x + 1] = pixels[y][x] >> 8;
        }
        assert(fwrite(row, 1, sizeof row, stdout) == sizeof row);
    }
}

int main(void)
{
    memset(pixels, 0x47, sizeof pixels);
    assert(ui_level(-1) == -1 && ui_level(101) == -1 && !calls);
    assert(!ui_home() && !blood_last_trap_code());
    int home_calls = calls;
    assert(home_calls <= 102 && writes <= 186480);
    emit();
    int level_calls = 0;
    for (int percent = 0; percent <= 100; ++percent) {
        calls = 0;
        assert(!ui_level(percent) && !blood_last_trap_code() && calls <= 21);
        if (percent == 48) level_calls = calls;
        emit();
        for (int y = 320; y < 326; ++y) {
            for (int x = 68; x < 344; ++x) {
                int col = (x - 68) % 14, segment = (x - 68) / 14;
                int color = segment * 10 + col < 2 * percent ? 0xf92a : 0x3187;
                assert(pixels[y][x] == (col >= 10 ? 0 : color));
            }
        }
    }
    memcpy(saved, pixels, sizeof pixels);
    for (int y = 0; y < 412; y += 8)
        for (int x = 0; x < 412; x += 4)
            check_marker(x, y);
    assert(!memcmp(pixels, saved, sizeof pixels));
    for (fail = 1; fail <= level_calls; ++fail) {
        calls = 0;
        assert(ui_level(48) == -3 && calls == fail && !blood_last_trap_code());
    }
    for (fail = 1; fail <= home_calls; ++fail) {
        calls = 0;
        assert(ui_home() == -3 && calls == fail && !blood_last_trap_code());
    }
    fail = 0;
    power();
    return 0;
}
