# Native Watcher hardware record

**Bench record, 2026-12-30 UTC.** One standard SenseCAP Watcher
with unknown PCB revision. The unit identified as ESP32-S3 QFN56 v0.2,
40 MHz crystal, 32 MiB flash and embedded AP_3v3 octal memory.
This record covers the direct ROM boot profile on that unit. Other
revisions and the Watcher Plus remain unverified.

The original tested SDK still contained the BSP. The [current native build](native.md#build)
uses separate SDK and BSP pins. Moving the drivers does not constitute a
new hardware test.

## Reproduce the image

Use [demo f217f0c](https://github.com/esp-blood/demos/commit/f217f0c7c91e8fa35e00d805b30bbd948f0f10a2)
with its [SDK pin](https://github.com/esp-blood/esp-blood/commit/02b4f2a59220a134e028561462a388cb69b817db)
and the [archived build instructions](https://github.com/esp-blood/demos/blob/3d6bbf34eb03aa5d06311b11f387ee7437bec96d/docs/native.md#build).
The tested host was Apple Silicon macOS with Python 3.12.11, Blood 0.0.27
on the host, the experimental 0.0.25 target compiler, Espressif LLVM 20.1.1,
Xtensa GCC 15.2.0 and esptool 5.7.0. A fresh clone of each repository in a
clean environment using a compiler cache without IDF reproduced both files
byte for byte. ROM loads internal RAM directly. The link includes no IDF,
FreeRTOS, C application or microphone entry. The physical Flash header
requests DIO at 40 MHz.

| Input or artifact | SHA-256 |
| --- | --- |
| SPD2010 1.0.2 data source | `96abc66d799b4afc195e375ac3b75b957a24fc16c5e15948c0d1f0c77bdf9536` |
| 408 packed records, 2,856 bytes, one copy per file | `dd5a045bba28dd8ab74ac55b347c68053f0895b0bbe29e3a6362b04b9daa6f47` |
| Native Watcher ELF | `50221462610b8832012342685e48f842397429bb29a140a4aba490189864aff6` |
| Watcher BIN, 29,888 bytes | `48e3b3fa608f47c37d2befa66ce0da3e958c5556148f14d8a7add0eff8d97775` |

The linker reports 25,816 bytes of text, 3,996 data and 4 BSS. Budget
the [internal DMA region and 16 KiB stack](../examples/watcher-native/scratch.ld)
separately. The image bypasses the partition table and replaces the previous
bootloader. See [recovery limits](native.md#image-and-recovery) before use.

## Split repository build

On 2026-12-30 UTC the native build consumed [esp-hal 697bf53](https://github.com/esp-blood/esp-hal/commit/697bf53a742259561ab062e4d685f9fb460680bb)
and [esp-bsp 1cac825](https://github.com/esp-blood/esp-bsp/commit/1cac82501ba712f9bf1bfe497ba075787b2b92e6)
with the unchanged application and the panel source above. The standalone
compiler cache had no ESP-IDF installation. Both the 50,720-byte ELF and
29,888-byte BIN matched the retained device build byte for byte.
The [offline inspection](https://github.com/esp-blood/esp-bsp/blob/main/docs/licensing.md#inspect-the-panel-data-in-a-native-image)
also matched the ROM segments and found the packed stream exactly once
in each file. No device write or new physical observation was involved.

## Blood toolchain regression

On 2026-12-30 UTC the [native build](native.md#build) used
[esp-tools 7bb6dfe](https://github.com/esp-blood/esp-tools/commit/7bb6dfeaebfeb5834b9b21db3dcffcc7ac47825b),
[esp-hal 1b13b20](https://github.com/esp-blood/esp-hal/commit/1b13b20d369b396948d9793f1534878d8561d77a)
and [esp-bsp 6cf6909](https://github.com/esp-blood/esp-bsp/commit/6cf6909a5e2454ff585d4415a3441bd898e5267f).
The Watcher application was unchanged from demos 193379f. The build ran
on Apple Silicon with host Blood 0.0.27, the experimental Xtensa 0.0.25
compiler and GCC 15.2.0. The build environment had no active ESP-IDF
or esptool. The resulting ELF matched the original ELF byte for byte.

Standalone esptool 5.7.0 read 29,888 bytes at offset zero from the same
unit over USB. The readback matched every byte of the new BIN, including
the digest. The Blood checker independently validated it against the ELF.
There was no flash write. At 15:16 UTC a hardware reset produced
`SPI_FAST_FLASH_BOOT`, entry `0x40378ca4`, 8,388,608 mapped bytes,
408 panel steps, playback status 0, touch setup status 0 and PWM duty
8,192 at 50%. The Blood UART recorder also checked a short live capture
of four consecutive heartbeats after the readback. The reset did not
remove power. No new endurance or cold-start result is claimed.

## RAM diagnostics after the tool migration

The display image and all three RAM experiments use the separate HAL and
BSP revisions above. The device remained on USB. Each ELF was rebuilt
from the pinned checkouts and compared with its earlier digest before
use. The host packed it as a two-segment RAM image with the physical
silicon profile and verified the result against the ELF.

On this unit a direct ROM download without flash initialization produced
PSRAM probe status `-5`. A read-only `flash-id` with esptool 5.7.0,
`--no-stub --after no-reset`, followed by `load-ram` with
`--no-stub --before no-reset` in that ROM session allowed the same
probe to complete. The standalone display firmware starts normally
from flash. This observation applies to the RAM loading procedure.

The first nine-second capture ended during the last sweep. A fresh
sixteen-second capture included the terminal record. For each successful
run the serial handoff left a partial opening marker. The raw capture
was retained privately. A second file starts at the first whole marker
and includes every following byte. The [Blood transcript checker](probes.md)
verified the records in order.

| Test | Result on this unit |
| --- | --- |
| PSRAM | Four full 8 MiB passes. Both patterns verified over 2,097,152 words each, totaling 4,194,304 comparisons. |
| Microphone | Twelve windows of 3,584 bytes each. Spans ranged from 2,900 to 13,778. The sample clearing, ADC shutdown and clock release checks passed. Level variation alone does not establish acoustic response. |
| Runtime | Two tasks completed 10,000 steps each. The allocator rejected a request when full, then recovered 3,952 contiguous payload bytes. The terminal status was zero. |

The three diagnostic ELF hashes matched the earlier
[memory, microphone and scheduler record](#memory-microphone-and-scheduler).
The tool migration did not change their device behavior in these runs.

A final read at 460,800 baud reported a serial framing error. The retry
at 115,200 baud returned all 29,888 bytes and matched the original read
and the fresh build. After reset the unit booted from flash again and
reported three consecutive heartbeats at 50% brightness.

## Operator check after the tool migration

On the same standard Watcher the operator confirmed the display was
normal, tapping the drop played two notes, dragging the slider and turning
the wheel each adjusted brightness, and a short press restored 50%.
The reset capture established startup and idle heartbeats. It did not
cover the full interaction sequence. These observations come from the
operator. No power removal or battery shutdown was repeated in this run.

## On the board

| UTC | Stimulus | Observation |
| --- | --- | --- |
| 13:11:31 | ROM loaded the native ELF in RAM | 8,388,608 bytes mapped at `0x3c000000`. Panel, chime, touch, memory samples and guard passed. |
| 13:11:46–13:11:57 | Wrote the verified image at offset zero, then reset | Sectors covering `0x0000–0x7fff` were erased. Image readback matched. The guard range `0x8000–0x10fff` retained its digest. ROM booted the image. All 408 initialization steps completed, PWM read back 8,192 at 50%, and playback returned zero. |
| 13:12:08–13:12:15 | Tapped the red drop | Touch coordinates and five successful replay events were recorded. The operator confirmed the two-note cue and display after the first short version had been inaudible. |
| 13:12:26–13:12:32 | Held the wheel with USB attached | One power-hold event four seconds after the press. The operator saw the white indicator and released the wheel. |
| 13:17:19–13:17:46 | Unplugged USB, ran on battery, requested shutdown with the wheel, then reconnected USB | The operator initially reported difficulty shutting down, then confirmed normal operation. USB was absent for 27.25 s. No UART observation was available while unplugged. |
| 13:17:47–13:18:04 | Passive monitoring after reconnect | Display initialization, chime and touch completed. The initial expander latch and direction both returned to `0xff` from `0xeb` and `0xe9` on the prior reset. Heartbeat sequence restarted at 0, brightness was 50% and four memory and stack checks passed. |

Count **one observed cold start** for this image. The passive monitor joined
during panel setup. The evidence combines the operator's report, the USB
transition, the fresh expander snapshot and a new sequence. The disconnect
duration includes battery operation. Precise rail timing and the first
shutdown attempt remain unmeasured. EN resets, ROM loads and
[earlier images](native.md#bench-record) do not add to this count.

The [power driver at SDK 02b4f2a](https://github.com/esp-blood/esp-blood/blob/02b4f2a59220a134e028561462a388cb69b817db/docs/watcher.md#battery-and-system-power)
reported 13 on USB in the Flash test and an ADC sample of 3,134.
An earlier RAM check reported 11. These are consistent with USB plus
DONE and USB plus CHRG respectively. The high bit is a raw input.
A separate divider check at 13:00:01–02 returned medians of 1,943,
3,053 and 1,943 with the gate off, on and off at attenuation code 3.
The earlier low attenuation setting saturated. A held SDA with SCL high
cleared after one clock pulse and a STOP in that bench check.
Neither cell voltage nor remaining capacity has been calibrated.

## Memory, microphone and scheduler

The [RAM diagnostics](native.md#standalone-diagnostics) are independent
images. Each row identifies an actual board run. The saved UART records
passed the [offline transcript checks](probes.md).

| Probe and UTC | Result | ELF SHA-256 |
| --- | --- | --- |
| PSRAM, 13:02:42–53 | Two complementary address-dependent patterns over 2,097,152 words each, 4,194,304 comparisons, no mismatch | `fa6c37d87221e573fd6227f13b2d12f31232245c44ca132f12e6466644b03d46` |
| ES7243E, 13:02:17–18 | All 12 DMA windows returned 3,584 bytes each. Peak-to-peak spans 2,279–2,579, sample storage cleared, shutdown register 255 | `2dac9dd7b5c189c6623e83308cb7050e456b8813f20e07f1f8f0c95c1a392c6b` |
| CPU0, 13:18:17–18 | Two cooperative tasks completed 10,000 steps each, exhausted the arena and recovered all 3,952 payload bytes. QEMU also passed. | `0f20dd66cf7e33a57c007c30a77fac898b196d83ea1cd13bbe1fca8d33989bba` |

A separate bench experiment at 13:10:02–03 held a 1 kHz output constant
and alternated amplifier power. The right microphone channel correlation
ranged from 5 to 52 with the amplifier off and 595 to 718 with it on.
The left reference stayed between 372 and 393. These values support a
response to the stimulus. They provide no calibrated sound level or
fidelity measurement. Only aggregate values and peripheral status were
retained. The normal application keeps microphone capture out of the link.

The [cue](../examples/watcher-native/chime.blood) plays six blocks of
1,020 stereo frames at 16 kHz with a silent lead-in, two notes and
24 dB of digital attenuation. Playback occupies approximately 383 ms
of samples plus setup and transfer gaps. The shared loop can miss short
inputs during playback. The [runtime check](watcher-runtime.md) uses
one stack and a synthetic tick. It leaves preemption, independent stacks,
TLS isolation and real-time peripheral contention unverified.

## Display benchmark

Two instrumented RAM images drew the same home artwork and 50% slider
three times each. Both used TIMG1 timer 1 at divider 80. The measurement
bracketed each drawing call and excluded the power icon and serial output.

| Operation | Earlier tile draws, ticks | Batched rectangles, ticks | Median ratio |
| --- | --- | --- | ---: |
| Home | 608104, 608104, 608104 | 15464, 15463, 15463 | 39.33× |
| 50% slider | 4357, 4357, 4357 | 958, 959, 959 | 4.54× |

The runs took place at 11:46:23–26 and 12:57:39. The [renderer](../examples/watcher-native/ui.blood)
coalesces adjacent tiles. SPI3 sends repeated RGB565 words from the FIFO.
Home draw calls fell from 5,356 to 102 as pixel writes rose from 169,744
to 186,480 with an initial clear. The [current host regression](../tests/watcher-native/graphics.blood)
checks the earlier RGB565 pixel digest for the home screen and all 101
brightness levels. It also exercises 17 power states, marker restoration
and failed draws. The speed ratios apply to these drawing calls only.
Display refresh rate, end-to-end touch latency and frame tearing remain
unmeasured.

## Source preview assessment

A [continuous UART run](soak.md) started
at 13:19:23 UTC after the independent CPU0 test and a return to Flash.
At 13:29:13 UTC the operator ended the run intentionally. A check just
before the stop covered 148 complete heartbeats spanning 587.986 seconds.
The maximum gap was 4.004 seconds. The recorder marked the interrupted
trace invalid for a full day. No long-duration result is claimed or
required for this source preview.
Each heartbeat verifies one word in each of 128 pages and a sentinel in
the lower 8 KiB of the stack. A successful run alone cannot establish
the exact high-water mark or exclude gradual memory loss elsewhere.

Fresh [comparison builds](verification.md#control-rebuild-for-the-native-watcher-tests)
were verified offline and kept off the board. Host and emulated checks
covered the HAL, register definitions, fault paths, Watcher BSP with and
without the panel, and the runtime. The capture tools also rejected
synthetic gaps, restarts and truncated records. The short run used a
private read-only monitor with the same offline validation rules.

A source-only experimental preview can target ESP32-S3 CPU0 and this
one Watcher configuration. Publish no binaries or vendor initialization
tables in that scope. Label the board revision unknown and the toolchain
experimental. The physical boot profile replaces the bootloader and has
no OTA or vendor rollback test.

Anonymous requests reached the pinned compiler fork, Blood seed and host
releases, LLVM, GCC, QEMU and the comparison board manifest. A fresh
download of the SPD2010 input matched the hash above. The clean local
rebuild reused installed tools. A complete first-time setup on a second
machine remains unverified.

Publication requires explicit owner approval. See the [license review](licensing.md)
and the [source preview scope](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#source-preview).
[Hardware qualification targets](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#hardware-qualification)
are separate. Do not claim revision-specific reliability, 100 cold starts,
24-hour stability, task isolation, matched C latency or verified vendor
recovery on the basis of these tests.
