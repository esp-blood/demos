#!/bin/bash
# Build in disposable directories. No hardware writes or artifact uploads.
set -euo pipefail
cd "$(dirname "$0")/../.."
unset IDF_PATH IDF_TOOLS_PATH IDF_PYTHON_ENV_PATH
cache=${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}
export ESP=${ESP:-$PWD/../esp-tools/bin/esp}
export BLOOD="$cache/blood-host/blood" BLOOD_OFFLINE=1
export PATH="${ESP%/*}:$cache/blood-host:$cache/standalone/xtensa-esp-elf/bin:$cache/standalone/qemu/bin:$PATH"

: "${PANEL_SOURCE:?set PANEL_SOURCE to the pinned Espressif panel file}"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./tools/watcher.sh host
./tests/watcher-native/run.sh
"$ESP" run tests/watcher-runtime --host
"$ESP" run tests/watcher-runtime "$work/runtime"
"$ESP" run tests/probes --panel-source "$PANEL_SOURCE" "$work/probes"
"$ESP" run tools/native --panel-source "$PANEL_SOURCE" "$work/native"
