# demos v0.1.0-alpha

**Private draft · Source only · ESP32-S3**

The native SenseCAP Watcher example starts from SPI flash without
ESP-IDF. It draws the interface, handles touch and wheel events, controls
brightness and plays a two-note chime. Separate RAM programs exercise
PSRAM and microphone input. ESP-IDF control builds remain optional.

## Migration and verification

Use the [host setup](README.md#run-the-demo-tests-without-hardware)
to select Blood 0.0.27 and the esp-tools revision pinned by the
[SDK](sdk.rev). Native host tests, dependency checks, image builds and
[UART checks](docs/probes.md) now use Blood. The [native builder](docs/native.md#build)
reads the pinned SDK and [BSP](bsp.rev) commits, excluding local edits
in those trees. It produces and verifies the ELF and ROM image offline.
Install esptool 5.7.0 separately for authorized device work.
The [ESP-IDF comparison](docs/build.md) retains its C control and port.
Only its Blood firmware uses the [adapter](idf.rev).

The [Blood toolchain regression](docs/watcher-validation.md#blood-toolchain-regression)
reproduced the earlier ELF and matched all 29,888 bytes read from flash.
A reset reached the native application. The [device evidence](docs/watcher-validation.md) covers one standard
unit of unknown PCB revision. This preview makes no endurance claim.
No production installer, recovery image or firmware download is included.
Review the [image and recovery limits](docs/native.md#image-and-recovery)
before considering any write.

## Distribution

See [current terms](LICENSE.md) and [third-party notices](THIRD_PARTY.md).
The proposed dual license for original work is `MIT OR Apache-2.0`.
This draft grants no permission to publish.
