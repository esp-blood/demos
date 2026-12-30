# SenseCAP Watcher verification

**No board has been written or tested.** This is a host and image record
from 2026-12-30. The board revision is unknown. Follow the
[hardware procedure](hardware.md) before qualifying this demo.

## Source identity

| Input | Verified value |
| --- | --- |
| [Demo](https://github.com/esp-blood/demos/commit/8c720b63ae69f16e405fc098ba909065bd73fee4) | `8c720b63ae69f16e405fc098ba909065bd73fee4` |
| [SDK](../sdk.rev) | `27f21a80fb534d83f58b50a0ecbb6b1a64a0c418` |
| [Hardware reference](architecture.md#source-boundaries) | `e9305c779f520c05e86f51ff16dcbaf0073dd83d`, eight files staged from Git |
| Blood | Host 0.0.27 `fcb6d629`, target fork `8521d2dbd97fa33a1e9e7880b8ab32edcc11819b` reporting 0.0.25 |
| ESP-IDF | 6.0.2 `7101770dc6db2667b3c477cc31365dd1acd6db4e` with picolibc |
| Native tools | Espressif Clang `esp-20.1.1_20250829`, GCC `esp-15.2.0_20251204`, GNU assembler 2.45, esptool 5.7.0 |
| Host | Apple Silicon macOS, Apple Clang 17, Python 3.12.11, CMake 4.0.2, Ninja 1.12.1 |
| [IDF lock](../examples/watcher/dependencies.lock) | SPD2010 1.0.2 and cmake_utilities 0.5.3, SHA-256 `f052fc6c22d6d855a41e946fd948b4303e207b67df1723311241b344a409ff2f` |

## Checks

The [three build modes](build.md) ran from two fresh Git clones with a
shared toolchain cache. The baseline used an unavailable SDK path to check
its independence. The Blood build read the SDK pin. Its static library and
header matched the pre-split build byte for byte.

- Host check and lint passed. Three Blood tests ran successfully. Each
  implementation handled 101 levels × 205 signed counts × two reset states ×
  two write outcomes. All 82,820 calls made the expected single callback.
  Separate state tests passed for startup, release, held presses, and write failures.
- The SDK configurations matched byte for byte. Both images and bootloaders
  reported ESP32-S3 chip ID 9, a valid checksum, and a valid validation hash.
  The application images matched their ELF digests. IDF verified the partition
  table for the 32 MB flash profile. The single 1 MiB factory application starts
  at `0x10000`. There is no OTA slot. Existing device partitions are unknown.
- The standalone [verification tests](../tests/tools/verify-watcher.sh) accepted
  both expected variants and rejected six invalid combinations. The cases
  include replacing only the application image with the valid C image while
  retaining the Blood ELF.

| Measurement | C baseline | Blood demo |
| --- | ---: | ---: |
| Application bytes | 259,536 | 264,416 |
| Aligned static TLS bytes per task | 16 | 4,480 |
| Global `watcher_step` | absent | `0x42013be8` |
| Backlight callback | `0x42009830` | `0x42009870` |

The application size difference is 4,880 bytes. The
[IDF Xtensa port](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/freertos/FreeRTOS-Kernel/portable/xtensa/port.c#L245-L260)
rounds the combined TLS area to 16 bytes per task. The Blood build fits the
5,120-byte reservation. Live stack margins and heap use remain unknown.
The target archive omits the host trap query named in its generated header.
Verify target traps separately on a device.

## Application SHA-256

```text
d62b330881978bf4d380a8a564a57f349b04527e20b4828c67788023cb9641a1  baseline/watcher.bin
df1baa9636342434fb3b25787cdcaff74ee938867c6994f753a2edbe3a4d45f5  blood/watcher.bin
```

Build timestamps and ELF digests can change on a rebuild. These hashes identify
the retained pair only. They cannot establish display behavior, encoder direction,
task isolation, recovery, soak stability, or support for another board.
