# demos v0.1.0-alpha

**Source only · SenseCAP Watcher · ESP32-S3**

The [native Blood application](examples/watcher-native/main.blood) boots
from SPI flash on CPU0 without ESP-IDF. It draws the interface, handles
touch and wheel input, controls brightness and plays a two-note chime.
Playback blocks input polling and can hide short presses. Separate
[RAM programs](docs/native.md#standalone-diagnostics) exercise PSRAM
and microphone input.

## Reproduce the build

Follow the [host setup](README.md#run-the-demo-tests-without-hardware)
for Blood 0.0.27 and the esp-tools revision selected by the [SDK](sdk.rev).
The host suite runs 24 application scenarios and checks 102 RGB565 frames.
Dependency selection, image builds and [UART checks](docs/probes.md)
also run in Blood.

The [native builder](docs/native.md#build) uses the experimental Xtensa
compiler and exports the pinned SDK and [BSP](bsp.rev) commits, excluding
local edits to those dependencies. It verifies the ELF and ROM image
offline. The optional [ESP-IDF comparison](docs/build.md) retains its C
control and port. Only its Blood firmware uses the [adapter](idf.rev).

## What ran on the board

The [recorded rebuild](docs/watcher-validation.md#blood-toolchain-regression)
reproduced the earlier ELF. All 29,888 bytes read from flash matched the
rebuilt BIN. The application booted after a hardware reset. This check
involved no new flash write or power cycle.

The [operator](docs/watcher-validation.md#operator-check-after-the-tool-migration)
confirmed normal display output, brightness changes with both slider and
wheel, a short press restoring 50% and two notes when tapping the red drop.

These observations cover one standard Watcher with an unknown PCB
revision. A [separate UART check](docs/watcher-validation.md#source-preview-assessment)
covered 148 heartbeats over 587.986 seconds. Watcher Plus, other PCB
revisions and full-day reliability remain unverified.

## Before any device write

This release includes no firmware download, installer or recovery image.
For authorized device work, install esptool 5.7.0 separately and review
the [image and recovery limits](docs/native.md#image-and-recovery).
Writing at offset zero replaces the bootloader and disables the old OTA
path. Vendor recovery is untested. Never flash a QEMU image.

## License

Original source is available under [MIT OR Apache-2.0](LICENSE.md).
See [third-party notices](THIRD_PARTY.md) for separate terms.
