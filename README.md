# esp-blood demos · SenseCAP Watcher on ESP32-S3

<a href="README.zh_CN.md">简体中文</a> · [Release notes](RELEASE_NOTES.md) · [Architecture](docs/architecture.md) · [CI](docs/ci.md)

The [native Blood demo](examples/watcher-native/main.blood) boots from SPI
flash on ESP32-S3 CPU0 without ESP-IDF. Turn the wheel or drag the slider
to change the screen brightness. Press the wheel briefly to restore 50%.
Tap the red drop to play a two-note chime.

> **v0.1.0-alpha · Source only.** An [operator confirmed these interactions](docs/watcher-validation.md#operator-check-after-the-tool-migration)
> on one standard Watcher with an unknown PCB revision. Watcher Plus,
> other PCB revisions and full-day stability remain unverified.

## Run the demo tests without hardware

Use Bash, Git and Xcode Command Line Tools on Apple Silicon macOS.
In an empty directory, clone each repository at the alpha tag.
The demo pins the [chip HAL](https://github.com/esp-blood/esp-hal) in [sdk.rev](sdk.rev)
and the [board drivers](https://github.com/esp-blood/esp-bsp) in [bsp.rev](bsp.rev).
The SDK's `tools.rev` selects [esp-tools](https://github.com/esp-blood/esp-tools).

```bash
set -eo pipefail
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-hal.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-bsp.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-tools.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/demos.git
cd demos
git -C ../esp-hal switch --detach "$(cat sdk.rev)"
git -C ../esp-bsp switch --detach "$(cat bsp.rev)"
git -C ../esp-tools switch --detach "$(cat ../esp-hal/tools.rev)"
```

From the SDK root, install [host Blood 0.0.27](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/build.md#prepare-a-clean-cache).
If you installed it outside the SDK cache, set `BLOOD` to its absolute
path. For existing checkouts, use a clean esp-tools tree at the selected
revision. Run the following from the demos root in each shell.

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

The first test checks dependency selection with synthetic Git archives.
The [application tests](tests/watcher-native/run.sh) run 24 scenarios
and compare the digest of 102 RGB565 frames with the saved reference.
Those frames cover the home screen and all brightness levels from 0% to 100%.

## Build the standalone Watcher image

The [native builder](docs/native.md#build) exports the pinned SDK and BSP
commits from your local clones. Both commits must be available, and the
BSP must pin the same SDK. Adjust the exported paths above if needed.

1. [Install the standalone tools](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/standalone.md#prepare-the-tools).
   If the cache already contains host Blood, resume manual setup at
   Espressif LLVM. The automated installer needs a fresh cache.
2. [Set `PANEL_SOURCE`](https://github.com/esp-blood/esp-bsp/blob/v0.1.0-alpha/docs/watcher-panel.md#optional-startup-input-and-host-replay)
   to the absolute path of the pinned Espressif SPD2010 file. The builder
   extracts initialization data without compiling the vendor C driver.
3. Return to the demos root in the same shell. Build in an empty directory.

```bash
out=$(mktemp -d)
esp run tools/native --panel-source "$PANEL_SOURCE" "$out"
```

The builder checks `watcher.elf` and `watcher.bin` together offline and
prints both SHA-256 digests. These commands never access a device.

**Writing at offset zero replaces the bootloader and disables the old OTA
path.** The image targets ESP32-S3 silicon v0.2 with 32 MiB flash. Vendor
recovery is untested. Read the [image and recovery limits](docs/native.md#image-and-recovery)
and confirm the board, port and write authorization first. Never flash a
QEMU image.

## Explore the examples

| Goal | Guide |
| --- | --- |
| Try touch, battery hold, brightness and audio | [Interactions](docs/native.md#what-to-try) |
| Check PSRAM or microphone levels in separate RAM programs | [Diagnostics](docs/native.md#standalone-diagnostics) |
| Run two cooperative tasks on CPU0 | [Runtime and allocator](docs/watcher-runtime.md) |
| Compare Blood and C under ESP-IDF | [Optional builds](docs/build.md) and [historical results](docs/verification.md) |

Only the optional Blood firmware comparison uses the [esp-idf adapter](https://github.com/esp-blood/esp-idf)
at [idf.rev](idf.rev). Set `ESP_BLOOD_IDF_ROOT` if it lives outside `../esp-idf`.

## License

Original source is available under [MIT OR Apache-2.0](LICENSE.md).
Keep firmware, panel data and device logs out of source distributions.
See [third-party notices](THIRD_PARTY.md) and [distribution terms](docs/licensing.md).
