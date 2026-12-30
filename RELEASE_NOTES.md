# demos v0.1.0-alpha

**Private draft · Source only · ESP32-S3**

The native SenseCAP Watcher example starts from SPI flash without
ESP-IDF. It draws the interface, handles touch and wheel events, controls
brightness and plays a two-note chime. Separate RAM programs exercise
PSRAM and microphone input. ESP-IDF control builds remain optional.

## Migration and verification

Use the sibling [esp-hal](sdk.rev) and [esp-bsp](bsp.rev) revisions for
the native build. The [esp-idf adapter](idf.rev) is only needed by the
Blood component path. Local changes in those dependency trees are
excluded from pinned builds. Follow the [native guide](docs/native.md)
to build and compare the ELF and ROM image without touching flash.

After the repository split, the [rebuilt ELF and BIN](docs/watcher-validation.md#split-repository-build)
matched the previously tested pair byte for byte. The [device evidence](docs/watcher-validation.md) covers one standard
unit of unknown PCB revision. This preview makes no endurance claim.
No production installer, recovery image or firmware download is included.
Review the [image and recovery limits](docs/native.md#image-and-recovery)
before considering any write.

## Distribution

See [current terms](LICENSE.md) and [third-party notices](THIRD_PARTY.md).
The proposed dual license for original work is `MIT OR Apache-2.0`.
This draft grants no permission to publish.
