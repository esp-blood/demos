# CI for demos

The [CI workflow](../.github/workflows/ci.yml) runs on pull requests, pushes
to `main` and manual dispatches. After checkout the Ubuntu 24.04 job checks
script syntax, the SDK, BSP and IDF adapter revision formats, dependency
selection, synthetic probe transcripts and the
recorder and verifier with simulated UART data. It uses Bash and Python 3.12
offline, with no sibling repository or custom secret. The simulated traces
provide no evidence of real runtime duration.

```sh
python3 tools/ci/check.py
```

## Native checks

Choose **CI → Run workflow** on `main` and enable **native** to use macOS 15
ARM64 minutes. The job checks out [esp-hal](https://github.com/esp-blood/esp-hal)
at [sdk.rev](../sdk.rev) and [esp-bsp](https://github.com/esp-blood/esp-bsp)
at [bsp.rev](../bsp.rev). While private, these dependencies require an
`ESP_BLOOD_READ` Actions secret with read-only contents access to those
two repositories. For public dependencies the default token suffices.
Checkout does not persist credentials.

To reproduce locally, check out those revisions in `../esp-hal` and
`../esp-bsp`. Start here on Apple Silicon with Xcode command line tools,
CPython 3.12, Homebrew and network access.

```sh
brew install pixman libgcrypt sdl2-compat glib gettext
work=$(mktemp -d)
export ESP_BLOOD_CACHE="$work/toolchain"
export PANEL_SOURCE="$work/esp_lcd_spd2010.c"
bash ../esp-hal/tools/ci/install.sh
bash ../esp-bsp/tools/ci/panel.sh
bash tools/ci/native.sh
```

The job runs host tests and the RGB565 regression, exercises the runtime
and probes, and builds the Watcher image in temporary storage. It never
flashes a device or uploads firmware. Remove the temporary directory when
finished.
