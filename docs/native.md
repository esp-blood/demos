# SenseCAP Watcher without ESP-IDF

The [native application](../examples/watcher-native/main.blood) runs on
ESP32-S3 CPU0. ROM loads esp-rt directly from SPI flash. Blood owns the
UI, inputs, BSP and peripheral drivers. Xtensa assembly supplies startup,
vectors and memory access. There is no IDF second stage, partition lookup,
FreeRTOS task, C application or network service. The current build maps
8 MiB of octal PSRAM for CPU0 on the tested profile. See the
[historical results and limits](watcher-validation.md).

## Build

On Apple Silicon macOS, follow the [host setup](../README.md#run-the-demo-tests-without-hardware)
for Blood 0.0.27 and the esp-tools checkout selected by the pinned SDK.
Keep that `esp` on `PATH` and use the same `ESP_BLOOD_CACHE` for the
[standalone tool setup](https://github.com/esp-blood/esp-hal/blob/main/docs/standalone.md#prepare-the-tools).
If you already installed the host compiler in that cache, resume the
manual setup at the Espressif LLVM step. The installer needs a fresh cache.
The target build uses Espressif Clang 20.1.1, Xtensa GCC 15.2.0 and the
experimental Blood 0.0.25 compiler.

Run from the demos root. The native build reads two Git archives.

| Checkout | Required commit | Override |
| --- | --- | --- |
| [SDK](https://github.com/esp-blood/esp-hal) in `../esp-hal` | [sdk.rev](../sdk.rev) | `ESP_BLOOD_ROOT` |
| [BSP](https://github.com/esp-blood/esp-bsp) in `../esp-bsp` | [bsp.rev](../bsp.rev) | `ESP_BLOOD_BSP_ROOT` |

Each checkout must contain its exact commit. The pinned BSP must also
select the same SDK as the demo. A shallow checkout can lack these objects.
Set overrides to absolute paths when using different directories.

[Prepare the panel source](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-panel.md#optional-startup-input-and-host-replay)
and set `PANEL_SOURCE` to the absolute path of a local copy of the pinned
[Espressif SPD2010 1.0.2 file](https://github.com/espressif/esp-iot-solution/blob/1f855ac00e3fdb33773c8ba5893d4f98f1d9b576/components/display/lcd/esp_lcd_spd2010/esp_lcd_spd2010.c).
The [BSP staging tool](https://github.com/esp-blood/esp-bsp/tree/main/tools/panel)
checks the SHA-256 and initialization stream before staging a temporary
Blood package. The driver C file is never compiled. Keep the table and
firmware outside the repository. See [distribution limits](licensing.md).

```bash
esp deps test
./tests/watcher-native/run.sh
out=$(mktemp -d)
esp run tools/native --panel-source "$PANEL_SOURCE" "$out"
```

The first command tests dependency selection with synthetic Git archives.
The [builder](../tools/native) requires an empty destination. It runs
`esp deps native` to export the pinned SDK and BSP, checks entry points
and native drivers, then uses the archived
[BSP packer and verifier](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-flash.md#build-and-check-the-file)
to produce `watcher.elf` and `watcher.bin`. It checks the embedded panel
stream in both files and prints the two SHA-256 digests. The build and
checks run without esptool or device access.
Run the [BSP checks](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher.md#board-checks)
separately from the esp-bsp root.

The [host tests](../tests/watcher-native/run.sh) include 24 application
scenarios. They also stream 102 RGB565 frames from the real renderer
into a digest check. The comparison covers the home artwork followed by
all brightness values, before overlaying the power icon. The reference
comes from [21a74e2](https://github.com/esp-blood/demos/commit/21a74e2c387b9dd0803c703dd3aa6841a478af39).
Review any intentional pixel changes before replacing that digest.

## What to try

- On stable USB power, wait for the [red drop, white BLOOD lettering and
  three bars](../examples/watcher-native/ui.blood) and battery icon. The
  startup cue plays once. Initial brightness is 50%.
- Tap the drop at X 162–249, Y 60–149. Lift and pause before tapping
  again. An initial contact here triggers a 500 Hz then 1 kHz cue.
  Sliding in from outside the drop leaves the speaker quiet. Playback
  blocks input polling for the duration of the cue and codec setup.
- Turn the wheel in both directions. The loop counts one percentage point
  per valid quadrature edge and clamps to 0–100%. A press restores 50%
  after three matching samples. Zero may darken the display completely.
- Tap the artwork or slide a finger across the letters. A cyan cross shows
  the first active contact on the tile grid. It clears after inactivity.
  Drag the lower bar within X 68–343 and Y 296–350 to request 5–100%.
  Touch setup failure leaves the wheel available.
- Hold the wheel until the white battery dot changes, then release.
  The threshold is 1,000,000 timer ticks, about four seconds in this
  Flash run. The press also resets brightness. With a white dot, try
  disconnecting USB. Expect a grey minus on battery. A second long press
  can turn the device off. Reapply USB for automatic startup.
- Record display and control behavior, including simultaneous inputs and
  missed transitions. Recheck after EN reset and full power removal.
  Disconnecting USB while the battery is supplying power is a continuity
  test. Never count it as a cold start.

The [BSP](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher.md)
uses I2C0 for PCA9535, GPIO41/42 for quadrature, LEDC1 for GPIO8, SPI3
for RGB565 and separate I2C1 for SPD2010 touch. The application preserves
the system hold at startup. It reads charger flags, briefly enables the
battery divider and switches the amplifier for playback. The plug, amber
bolt and green check reflect USB and charger signals. A question mark
indicates an ambiguous state. No percentage or voltage is inferred.

## Standalone diagnostics

Build both RAM probes offline with the same tools and panel input.

```bash
out=$(mktemp -d)
esp run tests/probes --panel-source "$PANEL_SOURCE" "$out"
```

The [probe runner](../tests/probes) exercises simulated PSRAM faults on
the host, then builds `psram.elf` and `mic.elf` in the empty destination.
The [PSRAM probe](../examples/watcher-psram/main.blood) overwrites the whole
mapped range. The [microphone probe](../examples/watcher-mic/main.blood)
captures short blocks, reports levels and checks buffer clearing. Neither
runs as part of the Flash image. Only use RAM probes on an authorized
test unit with no data to preserve. Reset after testing.
See also the [runtime check](watcher-runtime.md), [saved probe checks](probes.md)
and [UART soak](soak.md).

## Image and recovery

This [physical profile](https://github.com/esp-blood/esp-bsp/blob/main/docs/watcher-flash.md)
targets one standard Watcher with ESP32-S3 silicon v0.2, a 40 MHz crystal
and 32 MiB flash. PCB revision is unknown. The header requests DIO at
40 MHz. Check model, wiring, flash, security state, authorization and
serial identity on every device. Keep the 4 MiB QEMU files off hardware.

For authorized device work, install esptool 5.7.0 separately.
You can inspect a physical Watcher image offline with
`esptool --chip esp32s3 image-info "$out/watcher.bin"`, where `out`
points to the display build. This inspection reads only the file.

Writing offset zero replaces the bootloader and disables the old OTA
path. Never use this image as an application partition. Verify the image,
sector range and ROM recovery path first. Keep the exact ELF, compare
readback, then check boot without a host loader. To restore a previous
native demo, use the matching verified image for this same device. Returning
to a vendor stack requires a compatible bootloader, partition table and
application set. Vendor restoration was not tested.

## Bench record

These historical observations predate the separate BSP repository.
The [power, memory, graphics and audio tests](watcher-validation.md)
cover a later image. Keep both records distinct from a new build.

On 2026-12-30 UTC one standard USB-powered Watcher was tested with the
standalone tools of that revision. Both builds were loaded into RAM first and
then installed separately at offset zero. Each image matched its Flash
readback byte for byte and was reproduced from the pinned SDK in a
separate compiler cache without an IDF installation.

| Build | Sources | Image SHA-256 |
| --- | --- | --- |
| Display and wheel, 14,896 bytes | [Demo fdbb5d0](https://github.com/esp-blood/demos/commit/fdbb5d0dd4bab8b4c83744e511fc68265784f649), SDK `564aff2` | `ad3bbe5aa20ac770878ed3471246102c7e820bac108f0bd52bdeefe2b27fa322` |
| Touch, 17,456 bytes | [Demo 1cf6b9d](https://github.com/esp-blood/demos/commit/1cf6b9d16e1bd023345c0445b30757c7b4659174), SDK `224de9d` | `5c226c2a4971d22ab6ac35dcd49a72bfad557bbf1a9e0e031b977b17fdb5b7a9` |

- The first image covered four sectors. UART recorded 408 completed panel
  steps, a full frame, wheel motion in both directions, press and release,
  and LEDC duty readback. The operator saw the expected artwork and dimming.
  An initial USB disconnect preserved 42% on battery. A one-time RAM
  operation released the inherited system hold with USB present, following
  [Seeed shutdown](https://github.com/Seeed-Studio/SenseCAP-Watcher-Firmware/blob/8e37f7ccd3d836bb99f483e0f6e74e8252406644/components/sensecap-watcher/sensecap-watcher.c#L350-L353).
  A later USB disconnect darkened the display. A passive monitor saw a
  fresh startup, both initial P1 registers at `0xff`, and 50 → 55 → 46 → 50%
  after power returned. The operator confirmed automatic startup.
- The touch image covered five sectors. Reset boots completed display
  initialization, touch setup and the wake read. Two further EN resets
  passed, with 11 and 40 seconds of monitoring. The operator reported
  automatic startup after unplugging, a moving cyan marker, slider control
  and functioning wheel and button. The host missed the USB transition and
  coordinate stream for this build. Its cold boot and touch motion have
  operator evidence only. Do not reuse the earlier trace for this build.

UART0 uses 115200 8N1. Each `WB#` record contains two decimal fields.
Codes 13–16 report panel completion, drawing and PWM setup. Codes 21–23
report brightness updates, button edges and heartbeat. Codes 30–31 repeat
the initial expander latch and direction. Code 33 reports raw LEDC Q4 duty.
Codes 40–42 report touch setup, wake and status changes, 43–44 give X and
Y, and 45 indicates marker expiry. Code 99 marks a stopped loop or failed
display startup. A missing event alone cannot establish a hardware failure.

The current application adds startup marker 5301, heartbeat sequence
34, power flags 35, page check 36, raw ADC 37, stack guard 38 and bus
recovery 39. Code 46 reports chime status and 47 reports a hold change.
Codes 50 and 51 show the detected memory size and mapped address. See the
[heartbeat rules](soak.md#interpret-the-result) for required values.

The two historical builds covered one device. They did not qualify
electrical timing, absolute touch accuracy, multitouch, detent calibration,
stuck-bus recovery, battery operation or audio. Wi-Fi, camera and storage
remain outside this demo.
