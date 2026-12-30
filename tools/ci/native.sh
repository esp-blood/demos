#!/bin/bash
# Build in disposable directories. No hardware writes or artifact uploads.
set -euo pipefail
cd "$(dirname "$0")/../.."
unset IDF_PATH IDF_TOOLS_PATH IDF_PYTHON_ENV_PATH
tools=${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}/standalone
export PATH="$tools/xtensa-esp-elf/bin:$tools/qemu/bin:$tools/esptool/bin:$PATH"
: "${PANEL_SOURCE:?set PANEL_SOURCE to the pinned Espressif panel file}"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./tools/watcher.sh host
./tests/watcher-native/run.sh
python3 tests/watcher-runtime/check.py --host
python3 tests/watcher-runtime/check.py "$work/runtime"
python3 tests/watcher-native/check-probes.py --panel-source "$PANEL_SOURCE" "$work/probes"
python3 tools/build-watcher-native.py --panel-source "$PANEL_SOURCE" "$work/native"
