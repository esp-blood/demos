# SenseCAP Watcher verification

**ESP-IDF comparison builds only.** See the [native bench record](watcher-validation.md)
for hardware results. The board revision is unknown. Follow the
[hardware procedure](hardware.md) before qualifying this demo.

For current comparison commands see [Build and verify](build.md).

## Source preview verification

On 2026-12-30 UTC, the split repositories passed both host policy runs
with 82,820 direct calls per implementation. The ESP-IDF 6.0.2 builds
used Xtensa GCC 15.2.0. Both fresh ELF and BIN pairs passed the verifier
and its fixtures rejected ten modified or mismatched cases. The Blood
control used [esp-hal 697bf53](https://github.com/esp-blood/esp-hal/commit/697bf53a742259561ab062e4d685f9fb460680bb)
and the adapter from [esp-idf a6d65f7](https://github.com/esp-blood/esp-idf/commit/a6d65f7f1b05813b0543a74c73852b70b06e9ac6).
The subsequent documentation update in [esp-idf 2c74f89](https://github.com/esp-blood/esp-idf/commit/2c74f894298e417379c3b199959d5fe4a56e0cc0)
preserved the exact `blood.cmake` bytes. No control firmware was flashed.
The following records predate this repository split.

## Control rebuild for the native Watcher tests

On 2026-12-30 UTC the [native test revision](https://github.com/esp-blood/demos/commit/f217f0c7c91e8fa35e00d805b30bbd948f0f10a2)
and [SDK 02b4f2a](https://github.com/esp-blood/esp-blood/commit/02b4f2a59220a134e028561462a388cb69b817db)
were cloned locally into clean checkouts. The unchanged comparison code
used the toolchain, hardware reference and IDF lock in the historical
record below. Six host tests passed. Each implementation completed 82,820
policy calls. The image verifier accepted both builds and rejected ten
invalid variants. Both bootloaders had valid ESP32-S3 checksums and
hashes. The partition tables were byte-identical.

| Control | Bytes | Application SHA-256 |
| --- | ---: | --- |
| C | 259,616 | `d3689f0faa9da30b4678717dd8ec87614ff18bf59591f3210ea6a33d9ece0822` |
| Blood | 264,576 | `2d81c6b7a4a2c4a34a67d6be501970920047cffc827c8029aaca15e789c1354f` |

The Blood control still produced the libgcc stack note warning described
below. Neither comparison image was installed. The native image uses a
different workload and boot path. These sizes alone cannot quantify a
language cost for the new features.

## Historical source identity

| Input | Verified value |
| --- | --- |
| [Demo](https://github.com/esp-blood/demos/commit/2fb28a817d1f7d9483075206f40ba2e7e3d3093c) | `2fb28a817d1f7d9483075206f40ba2e7e3d3093c` |
| [SDK](https://github.com/esp-blood/esp-blood/commit/ece3566ea3cb1b68927d1d1f44149b4060d59ff8) | `ece3566ea3cb1b68927d1d1f44149b4060d59ff8` |
| [Hardware reference](architecture.md#source-boundaries) | `e9305c779f520c05e86f51ff16dcbaf0073dd83d`, eight files staged from Git |
| Blood | Host 0.0.27 `fcb6d629`, target fork `8521d2dbd97fa33a1e9e7880b8ab32edcc11819b` reporting 0.0.25 |
| ESP-IDF | 6.0.2 `7101770dc6db2667b3c477cc31365dd1acd6db4e` with picolibc |
| Native tools | Espressif Clang `esp-20.1.1_20250829`, GCC `esp-15.2.0_20251204`, GNU assembler 2.45, esptool 5.7.0 |
| Host | Apple Silicon macOS, Apple Clang 17, Python 3.12.11, CMake 4.0.2, Ninja 1.12.1 |
| [IDF lock](../examples/watcher/dependencies.lock) | SPD2010 1.0.2 and cmake_utilities 0.5.3, SHA-256 `f052fc6c22d6d855a41e946fd948b4303e207b67df1723311241b344a409ff2f` |

## Checks

The [three build modes](build.md) ran from a clean export of the staged
demo inputs and a fresh clone of the pinned SDK with a shared toolchain
cache. The export matched the committed sources. The C reference built
with an unavailable SDK path. The Blood build read the SDK pin.

- Check, lint and six Blood tests passed. The same host harness ran against
  the independent C reference and the linked Blood library. The scripted
  services checked initialization, rendering, 40 ms wait requests, press
  edges, missed reads, failed writes, recovery, and a final level of zero.
  Each implementation handled 101 levels × 205 signed counts × two reset
  states × two write outcomes. All 82,820 direct calls made one write each.
- A separate native macOS run with the 0.0.25 compiler fork passed the six
  Blood tests and the same host harness. A disposable 0.0.27 host simulation
  also exercised 60,000 input samples with deterministic seed 42. Neither
  run executes Xtensa instructions.
- Both firmware builds used matching SDK configurations and partition
  tables. Both applications and bootloaders reported ESP32-S3 chip ID 9,
  valid checksums, and valid image hashes. Each application contained its
  actual ELF digest. IDF verified the table for the 32 MB profile. The
  single 1 MiB factory application starts at `0x10000`. The build has no OTA
  slot. Existing device partitions are unknown.
- The [verification suite](../tests/tools/verify-watcher.sh) accepted both
  expected builds and rejected ten invalid inputs. The cases include a
  missing entry symbol, a C reference object in the Blood component,
  mismatched map evidence, and a valid image from the wrong build.
  The two retained copies also passed the individual verifier.

| Measurement | C baseline | Blood demo |
| --- | ---: | ---: |
| Application bytes | 259,616 | 264,576 |
| Aligned static TLS bytes per task | 16 | 4,480 |
| `watcher_run` address | `0x4200ac8c` | `0x42013d14` |
| Entry origin in map | `baseline.c.obj` | `libwatcher.a` |
| Backlight callback | `0x42009818` | `0x42009880` |

The Blood application occupies 4,960 more bytes in this pair. Both builds
use the same board port. The C comparison object is absent from the Blood
component. Neither final ELF retained the host-only `watcher_step` export.
The linker warned that libgcc's `_ashrdi3.o` lacks `.note.GNU-stack` in
the Blood build. Review the actual stack permissions before release.

The [IDF Xtensa port](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/freertos/FreeRTOS-Kernel/portable/xtensa/port.c#L245-L260)
rounds the combined TLS area to 16 bytes per task. The Blood build fits the
5,120-byte reservation. Live stack margins and heap use remain unknown.
The target archive omits the host trap query named in its generated header.
Verify target traps separately on a device.

## Application SHA-256

```text
66a4da13db797d6effe13be90214f3cd144dbe2c565713a56c92ce595a160f1b  baseline/build/watcher.bin
d4e3c519c83e0f125f862414a294c2639bf0ddf652be81c462aecf002c0b2d5e  blood/build/watcher.bin
```

Build timestamps and ELF digests can change on a rebuild. These hashes identify
the retained pair only. They cannot establish display behavior, encoder direction,
task isolation, recovery, soak stability, or support for another board.
