# esp-blood demos

<a href="README.zh_CN.md">简体中文</a> · [Release notes](RELEASE_NOTES.md) · [CI](docs/ci.md) · [Architecture](docs/architecture.md)

**Run a native Blood application on the ESP32-S3 SenseCAP Watcher.**
The [application](examples/watcher-native/main.blood) boots directly from
SPI flash on CPU0 without ESP-IDF. Turn the wheel or drag the bar to dim
the screen, press to restore 50% brightness, or tap the red drop for a
two-note chime. The [board drivers](https://github.com/esp-blood/esp-bsp)
and [chip HAL](https://github.com/esp-blood/esp-hal) live in separate repositories.

> **v0.1.0-alpha · Private source preview.** [Hardware tests](docs/watcher-validation.md)
> cover one standard Watcher with an unknown PCB revision. No full-day
> reliability result or Watcher Plus support is claimed.

## Run the demo tests without hardware

On Apple Silicon macOS, use Bash, Git, Xcode Command Line Tools and
[Blood 0.0.27](https://github.com/esp-blood/esp-hal/blob/main/docs/build.md#prepare-a-clean-cache).
For a fresh setup, clone the private repositories side by side. The SDK
revision in [sdk.rev](sdk.rev) selects the [esp-tools](https://github.com/esp-blood/esp-tools)
revision through its `tools.rev` file.

```bash
set -eo pipefail
git clone https://github.com/esp-blood/esp-hal.git
git clone https://github.com/esp-blood/esp-bsp.git
git clone https://github.com/esp-blood/esp-tools.git
git clone https://github.com/esp-blood/demos.git
cd demos
git -C ../esp-hal switch --detach "$(cat sdk.rev)"
git -C ../esp-bsp switch --detach "$(cat bsp.rev)"
git -C ../esp-tools switch --detach "$(cat ../esp-hal/tools.rev)"
```

For existing checkouts, use a clean esp-tools tree at the same revision.
Run the following from the demos root in each shell. If you installed
Blood outside the SDK cache, set `BLOOD` to its absolute path.

```bash
set -eo pipefail
export ESP_BLOOD_CACHE="${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}"
export BLOOD="${BLOOD:-$ESP_BLOOD_CACHE/blood-host/blood}"
export ESP_BLOOD_ROOT="$PWD/../esp-hal"
export ESP_BLOOD_BSP_ROOT="$PWD/../esp-bsp"
tools_rev=$(git -C "$ESP_BLOOD_ROOT" show "$(cat sdk.rev):tools.rev")
test "$(git -C ../esp-tools rev-parse HEAD)" = "$tools_rev"
export ESP="$PWD/../esp-tools/bin/esp"
export PATH="${ESP%/*}:$PATH"
esp deps test
./tests/watcher-native/run.sh
```

The first test checks dependency handling with synthetic Git archives.
The second runs 24 application scenarios in Blood and compares the
digest of 102 RGB565 frames with the saved reference.

## Build the standalone Watcher image

The [native build](docs/native.md#build) reads the Git commits in
[sdk.rev](sdk.rev) and [bsp.rev](bsp.rev). Both repositories must contain
those objects, and the BSP must pin the same SDK. Adjust the exported
paths above for other locations.

[Install the standalone tools](https://github.com/esp-blood/esp-hal/blob/main/docs/standalone.md#prepare-the-tools).
If your cache already contains host Blood, continue the manual setup at
the Espressif LLVM step. The automated installer needs a fresh cache.
[Set `PANEL_SOURCE`](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-panel.md#optional-startup-input-and-host-replay)
to the absolute path of the pinned Espressif SPD2010 file. It supplies
initialization data only. Return to the demos root in the same shell.

```bash
out=$(mktemp -d)
esp run tools/native --panel-source "$PANEL_SOURCE" "$out"
```

The builder produces and verifies `watcher.elf` and `watcher.bin` offline.
These commands leave the device untouched. **Writing the physical image
at offset zero replaces the bootloader.** Read [recovery limits](docs/native.md#image-and-recovery)
first. Never write QEMU images to hardware.

## Explore the examples

| Goal | Guide |
| --- | --- |
| Try touch, battery hold, brightness and audio | [Interactions](docs/native.md#what-to-try) |
| Check PSRAM or microphone levels in separate RAM programs | [Diagnostics](docs/native.md#standalone-diagnostics) |
| Run a two-task CPU0 check | [Runtime and allocator](docs/watcher-runtime.md) |
| Compare Blood and C under ESP-IDF | [Optional builds](docs/build.md) and [historical results](docs/verification.md) |

Only the optional Blood firmware comparison uses the [esp-idf adapter](https://github.com/esp-blood/esp-idf)
at [idf.rev](idf.rev). Set `ESP_BLOOD_IDF_ROOT` if it lives outside `../esp-idf`.

## License

[Private terms](LICENSE.md) apply. The proposed license for eligible original
work is `MIT OR Apache-2.0`, pending owner approval. Keep firmware, panel
data and device logs out of source distributions.
