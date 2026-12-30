#ifdef NDEBUG
#error Runtime checks require assertions
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "watcher_runtime.h"

extern int32_t blood_main(void);

// Host array stands in for the SDK esp-alloc/region.S reservation. Its
// synthetic address is in the data window of esp-rt/esp32s3/ram.ld.
enum { BASE = 0x3fca9000, SIZE = 4096, PAYLOAD = BASE + 144, ONE = PAYLOAD + 80, TWO = ONE + 16 };
static uint32_t arena[SIZE / 4];
static uint32_t corrupt;
static char output[256];
static size_t used;
static int fail_uart;

uint32_t esp_alloc_region(void) { return BASE; }

static uint32_t *word(uint32_t ptr)
{
    assert(ptr >= BASE && ptr < BASE + SIZE && (ptr & 3) == 0);
    return &arena[(ptr - BASE) / 4];
}

uint32_t esp_blood_load32(uint32_t ptr) { return *word(ptr); }

void esp_blood_store32(uint32_t ptr, uint32_t value)
{
    *word(ptr) = value;
    // A task-one write damages its own state or the suspended task.
    if (corrupt && ptr == ONE + 8 && value == ~42u) *word(corrupt) ^= 1;
}

int32_t esp32s3_uart_write(int32_t byte, int32_t polls)
{
    assert(byte >= 0 && byte <= 255 && polls > 0 && used + 1 < sizeof output);
    if (fail_uart) return -2;
    output[used++] = (char)byte;
    return 0;
}

int32_t esp32s3_uart_flush(int32_t polls)
{
    assert(polls > 0);
    return 0;
}

static void run(int result)
{
    used = 0;
    memset(output, 0, sizeof output);
    memset(arena, 0xa5, sizeof arena);
    assert(blood_main() == result);
    assert(blood_last_trap_code() == 0);
}

int main(void)
{
    fail_uart = 1;
    run(-16);
    assert(used == 0);
    fail_uart = 0;
    for (corrupt = ONE; corrupt < TWO + 16; corrupt += 4) {
        run(-10);
        assert(strstr(output, "WB# 99 -10\r\n") && !strstr(output, "WB# 99 0\r\n"));
    }
    corrupt = 0;
    run(0);
    assert(fwrite(output, 1, used, stdout) == used);
}
