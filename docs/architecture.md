# SenseCAP Watcher demo architecture

The [SDK](https://github.com/esp-blood/esp-blood) builds the library. This repository owns application behavior and board acceptance.
The first integration unit is a local feedback loop on SenseCAP Watcher.
Turning the wheel changes the backlight. Pressing it restores a known level.
The test needs no network, account, camera, or vendor cloud service.

## The first build

```mermaid
flowchart TD
    A["Watcher app_main · ESP-IDF / FreeRTOS"] --> B["One task samples encoder and button"]
    B --> C["C controller detects a press edge"]
    C --> D["Blood watcher_step · signed 32-bit inputs"]
    D --> E["Backlight service · esp_blood_set_brightness"]
    E --> F["C BSP · display and shared I/O expander"]
    F --> G["Return status to Blood"]
    G --> H["C commits the last successful level"]
    H --> B
```

The application starts the display and encoder from the same task. It draws
three white bands from one immutable DMA row. The initial reset requests 50%.
One signed raw encoder count requests one percentage point. Absolute wheel
direction and counts per detent require measurement on the actual unit.
Polling can miss a short press. The controller detects edges without a debounce guarantee.

[Blood](../examples/watcher/blood/policy.blood) clamps inputs before adding
them, so a malformed count cannot overflow a signed 32-bit sum. Reset wins over
motion. Each call writes exactly once. An I/O failure returns −1. The
[controller](../examples/watcher/main/control.c) keeps the prior level and
tracks the button edge separately. A valid zero turns the backlight off.
The host checks the trap record separately. Test target traps and recovery
on a real board before relying on them.

C owns the ESP-IDF handles, task, clock, and callback. Blood owns the policy.
The compiler emits a static library and header in one operation.
[The CMake adapter](https://github.com/esp-blood/esp-blood/blob/27f21a80fb534d83f58b50a0ecbb6b1a64a0c418/esp-idf/blood.cmake) binds the pair.
The C baseline uses the same controller, board configuration, and rendering,
with a separate arithmetic implementation. This isolates the cost of the
language boundary. [Verification](verification.md) tracks which steps ran.

## Source boundaries

The hardware input is [CodeCraft at e9305c7](https://github.com/Links17/codecraft-ai-hardware/tree/e9305c779f520c05e86f51ff16dcbaf0073dd83d/devices/sensecap-watcher/targets).
The driver stages four headers, three C files, and the display SDK defaults
from Git objects. The application can build with a dirty reference worktree
without using its edits. The reference supplies no application policy.
Before public release, verify independent access to that revision or replace
the dependency with a reviewed board package.

The [Watcher hardware overview](https://wiki.seeedstudio.com/watcher_hardware_overview/)
and [vendor firmware](https://github.com/Seeed-Studio/SenseCAP-Watcher-Firmware)
provide board context. The pinned defaults request ESP32-S3, 32 MB flash,
and 8 MB octal PSRAM with XIP. Verify the connected device before writing.
Record the exact board revision, panel, and memory configuration. A matching
chip alone cannot identify a board.

## Language boundary

The current application uses the [ESP-IDF approach](https://github.com/esp-rs/esp-idf)
to reuse the vendor SDK. In the esp-rs reference, the
[build stub](https://github.com/esp-rs/esp-idf/blob/ad05da4c3ee9526c075ede17337db33d9a516bdc/esp-idf-sys/resources/cmake_project/main/main.c)
is empty, while the [application loop](https://github.com/esp-rs/esp-idf/blob/ad05da4c3ee9526c075ede17337db33d9a516bdc/examples/src/bin/blinky.rs)
is Rust. The independent [esp-hal path](https://github.com/esp-rs/esp-hal)
uses a bare-metal runtime without ESP-IDF.

In this demo, the [C entry point](../examples/watcher/main/main.c) initializes
the display and wheel, draws the pattern, samples inputs, and schedules the
loop. The [controller](../examples/watcher/main/control.c) owns the last
successful level and press edges. Blood calculates the requested level and
calls the backlight service. The [C comparison](../examples/watcher/main/policy.h)
is compiled only with `WATCHER_BASELINE`.

The proposed migration moves press edges and committed state into Blood
first. Then move the event loop and rendering decisions once the SDK exposes
clock, input, and display services. Keep the same host vectors and observe
the same hardware behavior. A stable vendor ABI may remain behind the services.
The C control stays available for independent comparison.
