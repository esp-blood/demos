<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood circuit drop">
</p>

<h1 align="center">esp-blood demos</h1>
<p align="center"><strong>Build and test Blood applications for ESP32 with ESP-IDF.</strong></p>
<p align="center">
  <a href="docs/build.md">Build guide</a> ·
  <a href="docs/architecture.md">Architecture</a> ·
  <a href="https://github.com/esp-blood/esp-blood">SDK</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

The first [esp-blood](https://github.com/esp-blood/esp-blood) demo uses
[Blood](https://github.com/anomalyco/blood) to control the backlight on the
**ESP32-S3 SenseCAP Watcher**. Turn the wheel to adjust brightness. Press it to
return to 50%. The example pairs a Blood policy with ESP-IDF device drivers.

> **Private preview.** Host tests and both firmware builds pass.
> Boot, display, and input behavior still need [hardware verification](docs/hardware.md).

## Run the first test without a board

Clone the two private repositories into the same directory. The demo reads
its [SDK pin](sdk.rev) from the sibling checkout.

```bash
git clone https://github.com/esp-blood/esp-blood.git
git clone https://github.com/esp-blood/demos.git
cd demos
```

On an Apple Silicon Mac, [prepare Blood 0.0.27 and a C compiler](docs/build.md#host-test).
From the repository root, run the host suite.

```bash
./tools/watcher.sh host
```

Expect three Blood tests and two runs of `Watcher policy passed 82820 direct calls with one callback each`.
The same harness checks the C implementation and the linked Blood library.
It covers both brightness limits, extreme encoder counts, and failed writes.

## How the Watcher example works

A FreeRTOS task samples the wheel and button. Turning the wheel requests
one percentage point per signed encoder count. A press resets brightness
to 50%, even if the wheel moves in the same sample.

```blood
@export("watcher_step")
pub fn step(current: i32, counts: i32, reset: i32) -> i32 needs { Backlight } {
    let next = requested(current, counts, reset != 0)
    if Backlight.write(next) == 0 { next } else { -1 }
}
```

The [Blood policy](examples/watcher/blood/policy.blood) limits the request to
0–100%. The [controller](examples/watcher/main/control.c) remembers the last
successful level. On the host, the [test harness](tests/watcher/host.c)
records each write. On the board, the [same callback](examples/watcher/main/main.c)
calls the display driver.

### Why the demo includes C

Blood decides the brightness. C currently owns `app_main`, the input loop,
button edges, and the call into the board driver. The separate C arithmetic
implementation appears only in the baseline build. Moving the application
loop into Blood is a [planned step](docs/architecture.md#language-boundary).

## Build ESP32-S3 firmware

Follow the [toolchain setup](docs/build.md) for ESP-IDF 6.0.2, Xtensa GCC 15.2,
and Espressif LLVM 20.1.1. The bootstrap builds an experimental Blood 0.0.25
fork for the target. Point `CODECRAFT_ROOT` at a local Git checkout containing
the [pinned board revision](docs/architecture.md#source-boundaries).

```bash
export CODECRAFT_ROOT=/absolute/path/to/codecraft-ai-hardware
./tools/watcher.sh baseline
../esp-blood/tools/bootstrap-compiler.sh
./tools/watcher.sh blood
```

Both builds use the same board configuration. Each prints its workspace and
verifies the firmware image against its ELF. These commands leave the device untouched.

| What to inspect | Where to start |
| --- | --- |
| Image sizes, task memory, and remaining tests | [Build evidence](docs/verification.md) |
| Generated C header and static library | [ESP-IDF integration](https://github.com/esp-blood/esp-blood/blob/27f21a80fb534d83f58b50a0ecbb6b1a64a0c418/esp-idf/blood.cmake) |
| Chip and driver coverage beyond ESP32-S3 | [esp-rs capability map](https://github.com/esp-blood/esp-blood/blob/27f21a80fb534d83f58b50a0ecbb6b1a64a0c418/docs/parity.md) |
| Reproduce a defect or propose a change | [Contribution guide](CONTRIBUTING.md) |

This independent project takes inspiration from [esp-rs](https://github.com/esp-rs).
[Private terms](LICENSE.md) apply. The proposed public license for eligible
original work is MIT OR Apache-2.0, pending review and owner approval.
