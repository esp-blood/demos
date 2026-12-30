#!/bin/bash
# Recheck one isolated build with its ESP-IDF environment active.
set -euo pipefail

fail() { echo "watcher: $*" >&2; exit 1; }
if [[ $# != 2 || ( $1 != baseline && $1 != blood ) || $2 != /* ]]; then
    echo "usage: $0 baseline|blood <absolute-run-directory>" >&2
    exit 2
fi
mode=$1
run=$2
root=$(cd "$(dirname "$0")/.." && pwd)
project=$run/examples/watcher
board=$run/reference/devices/sensecap-watcher/targets/examples/display_color_bars
lock=$root/examples/watcher/dependencies.lock

cmp "$lock" "$project/dependencies.lock" || fail "IDF changed the dependency lock"
cd "$run/build"
for defaults in "$board/sdkconfig.defaults" "$project/sdkconfig.defaults"; do
    while IFS= read -r setting; do
        [[ $setting == CONFIG_*=* ]] || continue
        grep -Fx "$setting" "$project/sdkconfig" || fail "SDK ignored $setting"
    done < "$defaults"
done
xtensa-esp-elf-readelf -h watcher.elf | grep 'Machine:.*Xtensa' || fail "expected Xtensa ELF"
xtensa-esp-elf-nm --defined-only -g watcher.elf > "$run/symbols.txt"

# IDF v6.0.2 esp_system/ld/esp32s3/sections.ld.in asserts contiguous TLS.
# FreeRTOS-Kernel/portable/xtensa/port.c rounds its stack reservation up to 16.
start=$(awk '$3=="_thread_local_data_start" {print $1}' "$run/symbols.txt")
end=$(awk '$3=="_thread_local_bss_end" {print $1}' "$run/symbols.txt")
[[ $start =~ ^[[:xdigit:]]+$ && $end =~ ^[[:xdigit:]]+$ ]] || fail "missing TLS bounds"
tls=$(( (16#$end - 16#$start + 15) & ~15 ))
echo "Static TLS per task: $tls bytes"
if [[ $mode == blood ]]; then
    (( tls > 0 && tls <= 5120 )) || fail "TLS outside the Watcher task stack budget"
    grep -E ' T watcher_step$' "$run/symbols.txt" || fail "Blood entry is missing"
    grep -E ' T esp_blood_set_brightness$' "$run/symbols.txt" || fail "callback is missing"
elif grep -q ' watcher_step$' "$run/symbols.txt"; then
    fail "baseline unexpectedly links Blood"
fi
python -m esptool --chip esp32s3 image-info watcher.bin | tee "$run/image-info.txt"
grep -q 'Chip ID: .* (ESP32-S3)' "$run/image-info.txt" || fail "wrong image target"
grep -q 'Checksum: .* (valid)' "$run/image-info.txt" || fail "bad image checksum"
grep -q 'Validation hash: .* (valid)' "$run/image-info.txt" || fail "bad image hash"
elf_sha=$(shasum -a 256 watcher.elf | awk '{print $1}')
grep -Fxq "ELF file SHA256: $elf_sha" "$run/image-info.txt" || fail "image does not match watcher.elf"
echo "Verified $mode firmware: $run/build/watcher.bin"
