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
return to 50%. Blood controls startup, rendering, the input loop, and recovery.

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

Expect six passing Blood tests. The [host harness](tests/watcher/host.c)
replays identical events against the Blood application and the C reference.
It checks startup failures, rendering, missed reads, and write recovery.
Each implementation also handles 82,820 direct policy calls with one write each.

## The Watcher application loop

The [Blood entry point](examples/watcher/blood/app.blood) initializes the
display and wheel, draws three white bars, requests 50% brightness, then
waits 40 ms before each sample.

```blood
    loop {
        if Platform.wait(40) != 0 { break state.percent }
        let pressed = Knob.read()
        if pressed < 0 {
            let _ = Platform.report(SKIPPED, 0, 0, state.percent)
            continue
        }
        let counts = Knob.counts()
        let reset = state.press_edge(pressed == 1)
        if reset || counts != 0 { state.apply(counts, reset, APPLIED) }
    }
```

Each signed count requests one percentage point. The [brightness policy](examples/watcher/blood/policy.blood)
clamps the result to 0–100%. A new press wins over simultaneous motion.
Holding the button cannot trigger another reset. A failed read preserves the
button state. A failed write preserves the last successful brightness.

### What C still does

The [hardware port](examples/watcher/main/main.c) enters `watcher_run` from
ESP-IDF and supplies driver calls, DMA storage, delays, and logging.
Blood owns all application decisions. Only the baseline build includes
the [independent C application](examples/watcher/main/baseline.c).
The [link check](tools/verify-watcher.sh) identifies the object that defines
each build's entry point.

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
| Generated C header and static library | [ESP-IDF integration](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/esp-idf/blood.cmake) |
| Chip and driver coverage beyond ESP32-S3 | [esp-rs capability map](https://github.com/esp-blood/esp-blood/blob/ece3566ea3cb1b68927d1d1f44149b4060d59ff8/docs/parity.md) |
| Reproduce a defect or propose a change | [Contribution guide](CONTRIBUTING.md) |

This independent project takes inspiration from [esp-rs](https://github.com/esp-rs).
[Private terms](LICENSE.md) apply. The proposed public license for eligible
original work is MIT OR Apache-2.0, pending review and owner approval.
