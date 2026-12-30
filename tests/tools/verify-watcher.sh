#!/bin/bash
# Run in the activated ESP-IDF environment. Modify only disposable copies.
set -euo pipefail

[[ $# == 2 ]] || { echo "usage: $0 <baseline-run> <blood-run>" >&2; exit 2; }
verify=$(cd "$(dirname "$0")/../../tools" && pwd)/verify-watcher.sh
tmp=$(mktemp -d "${TMPDIR:-/tmp}/watcher-check.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT

reject() {
    if "$verify" "$1" "$run" > "$tmp/result" 2>&1; then
        echo "Unexpected success, expected $2" >&2
        exit 1
    fi
    grep -F "watcher: $2" "$tmp/result" || { cat "$tmp/result" >&2; exit 1; }
}

for mode in baseline blood; do
    run=$tmp/$mode
    board=reference/devices/sensecap-watcher/targets/examples/display_color_bars
    project=$run/examples/watcher
    mkdir -p "$run/build/esp-idf/main" "$run/$board" "$project"
    cp "$1/build"/watcher.{elf,bin,map} "$run/build/"
    cp "$1/build/esp-idf/main/libmain.a" "$run/build/esp-idf/main/"
    cp "$1/$board/sdkconfig.defaults" "$run/$board/"
    cp "$1/examples/watcher"/{sdkconfig,sdkconfig.defaults,dependencies.lock} "$project/"

    "$verify" "$mode" "$run" > "$tmp/result"
    grep -F "Verified $mode firmware" "$tmp/result"
    if [[ $mode == baseline ]]; then
        reject blood "watcher_run did not come from libwatcher.a"
    else
        reject baseline "watcher_run did not come from baseline.c"
    fi
    shift
done

elf=$run/build/watcher.elf
mv "$elf" "$tmp/linked.elf"
xtensa-esp-elf-objcopy --strip-symbol=watcher_run "$tmp/linked.elf" "$elf"
reject blood "watcher_run is missing from ELF"
mv "$tmp/linked.elf" "$elf"

# A good ELF alone cannot rule out a dead-stripped comparison object.
archive=build/esp-idf/main/libmain.a
mv "$run/$archive" "$tmp/port.a"
cp "$tmp/baseline/$archive" "$run/$archive"
reject blood "C comparison in Blood component"
mv "$tmp/port.a" "$run/$archive"

map=$run/build/watcher.map
mv "$map" "$tmp/map"
grep -v '^watcher_run[[:space:]]' "$tmp/map" > "$map"
reject blood "watcher_run did not come from libwatcher.a"
sed 's/0x[[:xdigit:]]*[[:space:]]*watcher_run$/0x00000000 watcher_run/' "$tmp/map" > "$map"
reject blood "watcher_run address differs from ELF"
mv "$tmp/map" "$map"

cp "$project/dependencies.lock" "$tmp/lock"
echo "# drift" >> "$project/dependencies.lock"
reject blood "IDF changed the dependency lock"
mv "$tmp/lock" "$project/dependencies.lock"

mv "$project/sdkconfig" "$tmp/config"
grep -v '^CONFIG_ESP_MAIN_TASK_STACK_SIZE=' "$tmp/config" > "$project/sdkconfig"
reject blood "SDK ignored CONFIG_ESP_MAIN_TASK_STACK_SIZE="
mv "$tmp/config" "$project/sdkconfig"

# Flip the last bit of the appended digest without touching the image body.
python - "$run/build/watcher.bin" <<'PY'
from pathlib import Path
import sys

image = Path(sys.argv[1])
data = bytearray(image.read_bytes())
data[-1] ^= 1
image.write_bytes(data)
PY
reject blood "bad image hash"

# A valid C application image cannot substitute for the linked Blood ELF.
cp "$tmp/baseline/build/watcher.bin" "$run/build/"
reject blood "image does not match watcher.elf"
