# Build and verify the Watcher demo

For the standalone Flash image and touch tests, start with the [native guide](native.md).
The sections below reproduce the ESP-IDF comparison builds.

## Host test

Use Bash on Apple Silicon macOS. Clone the SDK and demos side by side as
shown in the [README](../README.md). The SDK checkout must contain the Git
object listed in [sdk.rev](../sdk.rev). A shallow checkout can lack that object.

Follow the [SDK setup](https://github.com/esp-blood/esp-blood/blob/main/docs/build.md#prepare-a-clean-cache)
to install Blood 0.0.27 and a host C compiler. Run `./tools/watcher.sh host`
from this repository. A successful run includes six Blood tests, scripted
startup, display, input, and recovery checks, and 82,820 policy calls per
implementation. No ESP-IDF installation or board is required.

## Firmware

Use the [SDK instructions](https://github.com/esp-blood/esp-blood/blob/main/docs/build.md)
to prepare ESP-IDF 6.0.2, Xtensa GCC 15.2, Espressif LLVM 20.1.1, and the
experimental Blood compiler. Keep the SDK as `../esp-blood` or set
`ESP_BLOOD_ROOT` to the path of another checkout. Set `CODECRAFT_ROOT` to a
local Git checkout with the [hardware revision](architecture.md#source-boundaries).

```bash
export ESP_BLOOD_ROOT="$PWD/../esp-blood"
export CODECRAFT_ROOT=/absolute/path/to/codecraft-ai-hardware
./tools/watcher.sh baseline
"$ESP_BLOOD_ROOT/tools/bootstrap-compiler.sh"
./tools/watcher.sh blood
```

The C baseline uses the board checkout and IDF alone. The other modes read
three SDK files from the pinned Git commit. Editing a working tree cannot
silently change these files. For an SDK update, review the exact commit and
run all three checks before committing the new pin. Revert the pin to return
to a previous SDK. A different compiler revision can require a separate cache.

Each build prints a workspace. The generated ELF, application, bootloader,
partition table, and `flasher_args.json` belong to one run. The driver checks
the hardware defaults, stack budgets, dependency lock, target, linked
symbols, and image integrity. The linker map and `libmain.a` identify the
implementation of `watcher_run`. Keep both with the matching ELF. The driver
compares the embedded ELF digest to the actual ELF. A failed build supplies
no usable image.

## Recheck a pair

In an activated IDF Bash shell, use absolute run directories from the driver.

```bash
source "$HOME/Library/Caches/esp-blood-dev/idf/env.sh"
./tools/verify-watcher.sh blood "$BLOOD_RUN"
./tests/tools/verify-watcher.sh "$BASELINE_RUN" "$BLOOD_RUN"
```

Set `BASELINE_RUN` and `BLOOD_RUN` before running these commands. The verifier
refreshes the two text reports in its workspace. The negative tests use
disposable copies. They cover swapped build modes, a missing entry, a stray C
reference object,
missing or inconsistent map records, lock drift, missing stack settings, a
damaged image, and a valid image paired with the wrong ELF.
No command above opens a serial port. Follow the [hardware procedure](hardware.md)
for any board operation.
