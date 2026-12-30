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

# Both applications export watcher_run. GNU ld's cross-reference table lists
# the defining object first. Match the map to the linked entry before using it.
entry=$(awk '$2=="T" && $3=="watcher_run" {print $1}' "$run/symbols.txt")
[[ -n $entry ]] || fail "watcher_run is missing from ELF"
address=$(awk '$1~/^0x/ && $2=="watcher_run" {print $1}' watcher.map)
[[ $address == "0x$entry" ]] || fail "watcher_run address differs from ELF"
grep -E ' T esp_blood_set_brightness$' "$run/symbols.txt" || fail "callback is missing"
members=$(xtensa-esp-elf-ar t esp-idf/main/libmain.a)
if [[ $mode == blood ]]; then
    grep -Eq '^watcher_run[[:space:]]+(.*/)?libwatcher\.a\([^)]+\.o\)$' watcher.map ||
        fail "watcher_run did not come from libwatcher.a"
    if grep -Eq '^(baseline|control)\.c\.obj$' <<< "$members"; then
        fail "C comparison in Blood component"
    fi
else
    grep -Eq '^watcher_run[[:space:]]+esp-idf/main/libmain\.a\(baseline\.c\.obj\)$' watcher.map ||
        fail "watcher_run did not come from baseline.c"
    grep -Fxq baseline.c.obj <<< "$members" || fail "baseline.c is missing from component"
    if grep -Fq 'libwatcher.a(' watcher.map || grep -q ' watcher_step$' "$run/symbols.txt"; then
        fail "baseline unexpectedly links Blood"
    fi
fi
echo "Verified $mode watcher_run at 0x$entry"

# IDF v6.0.2 esp_system/ld/esp32s3/sections.ld.in asserts contiguous TLS.
# FreeRTOS-Kernel/portable/xtensa/port.c rounds its stack reservation up to 16.
start=$(awk '$3=="_thread_local_data_start" {print $1}' "$run/symbols.txt")
end=$(awk '$3=="_thread_local_bss_end" {print $1}' "$run/symbols.txt")
[[ $start =~ ^[[:xdigit:]]+$ && $end =~ ^[[:xdigit:]]+$ ]] || fail "missing TLS bounds"
tls=$(( (16#$end - 16#$start + 15) & ~15 ))
echo "Static TLS per task: $tls bytes"
if [[ $mode == blood ]]; then
    (( tls > 0 && tls <= 5120 )) || fail "TLS outside the Watcher task stack budget"
fi
python -m esptool --chip esp32s3 image-info watcher.bin | tee "$run/image-info.txt"
grep -q 'Chip ID: .* (ESP32-S3)' "$run/image-info.txt" || fail "wrong image target"
grep -q 'Checksum: .* (valid)' "$run/image-info.txt" || fail "bad image checksum"
grep -q 'Validation hash: .* (valid)' "$run/image-info.txt" || fail "bad image hash"
elf_sha=$(shasum -a 256 watcher.elf | awk '{print $1}')
grep -Fxq "ELF file SHA256: $elf_sha" "$run/image-info.txt" || fail "image does not match watcher.elf"
echo "Verified $mode firmware: $run/build/watcher.bin"
