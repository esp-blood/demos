# Build and verify the Watcher demo

For the standalone Flash image and touch tests, start with the [native guide](native.md).
The sections below cover the optional ESP-IDF comparison builds.
Run the commands from the demos root.

| Mode | Inputs |
| --- | --- |
| `host` | [SDK](../sdk.rev), host Blood compiler and C compiler |
| `baseline` | ESP-IDF installation and [hardware reference](architecture.md#source-boundaries) |
| `blood` | Baseline inputs, SDK, [ESP-IDF adapter](../idf.rev) and target Blood compiler |

The comparison uses the reference C board support. It has no dependency
on the native BSP or its panel data.

## Host test

Use Bash on Apple Silicon macOS. Clone the SDK and demos side by side as
shown in the [README](../README.md). The SDK checkout must contain the Git
object listed in [sdk.rev](../sdk.rev). A shallow checkout can lack that object.

Follow the [SDK setup](https://github.com/esp-blood/esp-hal/blob/main/docs/build.md#prepare-a-clean-cache)
to install Blood 0.0.27 and a host C compiler. Run `./tools/watcher.sh host`
from this repository. A successful run includes six Blood tests, scripted
startup, display, input, and recovery checks, and 82,820 policy calls per
implementation. No ESP-IDF installation or board is required.

## Firmware

Follow the [adapter setup](https://github.com/esp-blood/esp-idf/blob/main/docs/build.md#install-esp-idf-602-once)
for ESP-IDF 6.0.2 and Xtensa GCC 15.2. For Blood also follow the
[SDK instructions](https://github.com/esp-blood/esp-hal/blob/main/docs/build.md)
for Espressif LLVM 20.1.1 and the experimental compiler. Set `CODECRAFT_ROOT`
to a local Git checkout containing the pinned hardware revision.

The Blood comparison expects the SDK at `../esp-hal` and the
[adapter repository](https://github.com/esp-blood/esp-idf) at `../esp-idf`.
Change the paths below for other locations. `ESP_BLOOD_IDF_ROOT` points
to the adapter checkout. The Espressif SDK has a separate installation.

```bash
export ESP_BLOOD_ROOT="$PWD/../esp-hal"
export ESP_BLOOD_IDF_ROOT="$PWD/../esp-idf"
export CODECRAFT_ROOT=/absolute/path/to/codecraft-ai-hardware
./tools/watcher.sh baseline
"$ESP_BLOOD_ROOT/tools/bootstrap-compiler.sh"
./tools/watcher.sh blood
```

The driver reads dependency files from the pinned Git commits. A shallow
clone may lack a required object. Check all three modes when updating
a pin. A different compiler revision can require a separate cache.

Each build prints a workspace. The generated ELF, application, bootloader,
partition table, and `flasher_args.json` belong to one run. The driver checks
the hardware defaults, stack budgets, dependency lock, target, linked
symbols, and image integrity. The linker map and `libmain.a` identify the
implementation of `watcher_run`. Keep both with the matching ELF. The driver
compares the embedded ELF digest to the actual ELF. A failed build supplies
no usable image.

## Recheck a pair

Use the absolute run directories printed by the driver. To activate IDF in Bash
with a custom cache, follow the [activation guide](https://github.com/esp-blood/esp-idf/blob/main/docs/build.md#activate-and-check-the-environment).
For the [damaged-image fixture](../tests/tools/corrupt), use the
[host setup](../README.md#run-the-demo-tests-without-hardware) to put
`esp` on `PATH` and select host Blood 0.0.27. You can also set `ESP`
to the launcher's absolute path.

```bash
source "${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}/idf/env.sh"
./tools/verify-watcher.sh blood "$BLOOD_RUN"
./tests/tools/verify-watcher.sh "$BASELINE_RUN" "$BLOOD_RUN"
```

Set `BASELINE_RUN` and `BLOOD_RUN` before running these commands. The verifier
refreshes the two text reports in its workspace. The negative tests use
disposable copies. They cover swapped build modes, a missing entry, a stray C
reference object, missing or inconsistent map records, lock drift, missing
stack settings, a damaged image, and a valid image paired with the wrong ELF.
No command above opens a serial port. Follow the [hardware procedure](hardware.md)
for any board operation.
