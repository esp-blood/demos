# SenseCAP Watcher demo architecture

This repository owns application behavior and board acceptance.
The [SDK](https://github.com/esp-blood/esp-hal) supplies the ESP32-S3 runtime
and HAL. The [BSP](https://github.com/esp-blood/esp-bsp) owns the Watcher
drivers, [board checks](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher.md#board-checks)
and [physical ROM image profile](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-flash.md).
The [ESP-IDF integration](https://github.com/esp-blood/esp-idf) is optional.

The first integration unit is a local feedback loop on SenseCAP Watcher.
Turning the wheel changes the backlight. Pressing it restores a known level.
The test needs no network, account, camera, or vendor cloud service.

## Native execution model

The [native demo](native.md) links esp-rt, esp-println, the Watcher BSP and
the ESP32-S3 HAL. The ROM loads two internal RAM segments and transfers control
to `_start`. It calls `blood_main` once. One polling loop owns both I²C buses,
SPI3, GPIO, LEDC, the timer, ADC sampling, I2S playback and PSRAM checks.
The application draws solid rectangles directly to the panel, then updates
the changed regions. No full framebuffer is allocated. The [chime](../examples/watcher-native/chime.blood)
serializes audio and input polling. The [linker checks](../examples/watcher-native/scratch.ld)
separate its DMA buffer and descriptor from application data and the stack.
The [memory check](../examples/watcher-native/memory.blood) owns one word in
each mapped page. Keep this reservation separate from future allocators.
The Flash image links no scheduler, microphone input or C application.
The [CPU0 check](watcher-runtime.md) runs independently.

## ESP-IDF comparison model

```mermaid
flowchart TD
    A["ESP-IDF app_main"] --> B["Blood watcher_run"]
    B --> C["Initialize display and wheel, render bars"]
    C --> D["Request 50% brightness"]
    D --> E["Wait 40 ms and sample"]
    E -->|read failed| E
    E -->|valid| F["Update the press edge"]
    F -->|idle| E
    F -->|reset or motion| G["Clamp and write the level"]
    G -->|success| H["Commit the new level"]
    H --> E
    G -->|failure| E
```

One FreeRTOS task enters the [Blood application](../examples/watcher/blood/app.blood).
Blood requests panel and encoder initialization in sequence. It computes
each pixel in a seven-band row and submits that row for every scanline.
The [port](../examples/watcher/main/main.c) retains the DMA buffer and
rejects writes to it after the first submission. A failed initialization or
draw returns −1 to the entry point and stops startup.

The controller starts with the BSP's successful initialization level of 100%.
It requests 50% once. For subsequent samples, it consumes a new press even
if the write fails. Only a successful write updates the stored percentage.
[Brightness arithmetic](../examples/watcher/blood/policy.blood) clamps
both operands before addition. Zero is a valid level. Reset has priority
over motion. One signed raw count corresponds to one percentage point.
A missed read preserves both fields. Polling can miss a short press and
does not guarantee debounce. Direction and counts per detent need measurement.

The [host harness](../tests/watcher/host.c) supplies scripted services and
stops the loop through the clock service. On a normal device run the loop
continues indefinitely. The host checks the runtime trap status independently
of numeric results. Trap and recovery behavior on Xtensa remain untested.
See [verification](verification.md) for the measured scope.

## Source boundaries

The [native build](native.md#build) uses the [SDK](../sdk.rev) and
[BSP](../bsp.rev) pins plus a local Espressif SPD2010 data source.
The SDK's `tools.rev` selects [esp-tools](https://github.com/esp-blood/esp-tools).
Host Blood runs its commands and the local [image builder](../tools/native),
[RAM probe checks](../tests/probes) and [UART tools](../tools/uart).
The ESP-IDF comparison uses a separate [adapter pin](../idf.rev) for Blood.

The comparison's hardware input is [CodeCraft at e9305c7](https://github.com/Links17/codecraft-ai-hardware/tree/e9305c779f520c05e86f51ff16dcbaf0073dd83d/devices/sensecap-watcher/targets).
The driver stages four headers, three C files, and the display SDK defaults
from Git objects. The application can build with a dirty reference worktree
without using its edits. The reference supplies no application policy.
Before public release, verify independent access to that revision or replace
the dependency with a reviewed board package.

The [Watcher hardware overview](https://wiki.seeedstudio.com/watcher_hardware_overview/)
and [vendor firmware](https://github.com/Seeed-Studio/SenseCAP-Watcher-Firmware)
provide board context. The comparison defaults request ESP32-S3, 32 MB flash,
and 8 MB octal PSRAM with XIP. Verify the connected device before writing.
Record the exact board revision, panel, and memory configuration. A matching
chip alone cannot identify a board.

## Language boundary

The comparison application uses the [ESP-IDF approach](https://github.com/esp-rs/esp-idf)
to reuse the vendor SDK. In the esp-rs reference, the
[build stub](https://github.com/esp-rs/esp-idf/blob/ad05da4c3ee9526c075ede17337db33d9a516bdc/esp-idf-sys/resources/cmake_project/main/main.c)
is empty, while the [application loop](https://github.com/esp-rs/esp-idf/blob/ad05da4c3ee9526c075ede17337db33d9a516bdc/examples/src/bin/blinky.rs)
is Rust. The independent [esp-hal path](https://github.com/esp-rs/esp-hal)
uses a bare-metal runtime without ESP-IDF.

The [service contract](../examples/watcher/main/port.h) uses signed 32-bit
values. Blood chooses sequencing, rendering, polling, button edges, state
transitions, and which events to report. The C port owns the task entry,
BSP handles, active-low decoding, raw input sample, DMA row, and log sink.
The [CMake adapter](https://github.com/esp-blood/esp-idf)
links the Blood static library with its generated header.

The [C reference](../examples/watcher/main/baseline.c) implements the same
contract independently. Both builds share the hardware port. The build
driver stages the reference sources only in baseline mode. The linker map
must attribute `watcher_run` to the selected implementation. The host also
tests the exported `watcher_step` directly. The target linker may discard
that unused export.

Both paths use
an I²C expander for the button. Direct writes to ESP32-S3 GPIO registers
cannot replace that protocol. Keep the board peripherals under BSP control.
