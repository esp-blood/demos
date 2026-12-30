<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood circuit drop">
</p>

<h1 align="center">esp-blood demos</h1>
<p align="center"><strong>Native Blood applications for ESP32-S3 · SenseCAP Watcher</strong></p>
<p align="center">
  <a href="docs/build.md">Build guide</a> ·
  <a href="docs/architecture.md">Architecture</a> ·
  <a href="https://github.com/esp-blood/esp-blood">SDK</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

The [native Watcher demo](docs/native.md) boots from SPI flash without
ESP-IDF. Tap the display to place a cyan marker, drag the brightness bar
or turn the wheel. A short press restores 50% brightness. Tap the red
drop for two notes. Hold the wheel for about four seconds to toggle battery
power retention. A white dot inside the battery means it is on. Clearing
the dot while running on battery can shut down the device.

The image checks 128 pages of octal PSRAM at each heartbeat. The
microphone is available only in a separate RAM diagnostic. The
[Blood application](examples/watcher-native/main.blood) runs on CPU0.

> **Private preview.** See [hardware observations](docs/watcher-validation.md)
> for one unit with an unknown PCB revision. The existing ESP-IDF builds
> remain available for comparison.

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
./tests/watcher-native/run.sh
./tools/watcher.sh host
```

The native harness exercises 24 application scenarios. The IDF comparison
suite starts with six Blood tests. The [host harness](tests/watcher/host.c)
replays identical events against the Blood application and the C reference.
It checks startup failures, rendering, missed reads, and write recovery.
Each implementation also handles 82,820 direct policy calls with one write each.

## Build the standalone Watcher image

[Prepare the standalone toolchain and set `PANEL_SOURCE`](docs/native.md#build).
The local Espressif file supplies initialization data only.

```bash
out=$(mktemp -d)
python3 tools/build-watcher-native.py --panel-source "$PANEL_SOURCE" "$out"
```

The command produces `watcher.elf` and `watcher.bin` offline. The physical
image replaces the bootloader at offset zero. Keep QEMU images off hardware.

## ESP-IDF comparison loop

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

## Build the ESP-IDF comparison firmware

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
| Generated C header and static library | [ESP-IDF integration](https://github.com/esp-blood/esp-blood/blob/02b4f2a59220a134e028561462a388cb69b817db/esp-idf/blood.cmake) |
| Chip and driver coverage beyond ESP32-S3 | [esp-rs capability map](https://github.com/esp-blood/esp-blood/blob/02b4f2a59220a134e028561462a388cb69b817db/docs/parity.md) |
| Reproduce a defect or propose a change | [Contribution guide](CONTRIBUTING.md) |

This independent project takes inspiration from [esp-rs](https://github.com/esp-rs).
[Private terms](LICENSE.md) apply. The proposed public license for eligible
original work is MIT OR Apache-2.0, pending review and owner approval.
