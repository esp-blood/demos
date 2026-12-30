#!/bin/bash
# Build only. Each run has its own package store, IDF project and output directory.
set -euo pipefail

fail() { echo "watcher: $*" >&2; exit 1; }
usage() { echo "usage: $0 host|baseline|blood" >&2; exit 2; }
[[ $# == 1 ]] || usage
mode=$1
case "$mode" in
    host) ;;
    baseline|blood) [[ -n ${CODECRAFT_ROOT:-} ]] || fail "set CODECRAFT_ROOT to the hardware reference checkout" ;;
    *) usage ;;
esac

root=$(cd "$(dirname "$0")/.." && pwd)
cache=${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}
[[ $cache == /* ]] || fail "ESP_BLOOD_CACHE must be an absolute path"
if [[ $mode != baseline ]]; then
    sdk=${ESP_BLOOD_ROOT:-$root/../esp-hal}
    [[ -d $sdk ]] || fail "set ESP_BLOOD_ROOT to the esp-hal checkout"
    [[ -r $root/sdk.rev ]] || fail "missing SDK pin in $root/sdk.rev"
    pin=$(<"$root/sdk.rev")
    [[ $pin =~ ^[0-9a-f]{40}$ ]] || fail "expected a full lowercase Git commit in sdk.rev"
    git -C "$sdk" cat-file -e "$pin^{commit}" 2>/dev/null || fail "SDK checkout lacks pinned commit $pin"
fi

mkdir -p "$cache/runs"
run=$(mktemp -d "$cache/runs/$mode.XXXXXXXX")
echo "Workspace: $run"
project=$run/examples/watcher
export COPYFILE_DISABLE=1

if [[ $mode != baseline ]]; then
    mkdir "$run/sdk"
    GIT_ALLOW_PROTOCOL="" GIT_NO_LAZY_FETCH=1 git --no-replace-objects -C "$sdk" archive "$pin" -- \
        tools/bootstrap-compiler.sh tools/build-library.sh | tar -xf - -C "$run/sdk"
    echo "SDK: $pin"
    build="$run/sdk/tools/build-library.sh"
    package="$root/examples/watcher/blood"
    lib="$run/lib"
fi

if [[ $mode == host ]]; then
    "$build" host watcher "$package" "$lib"
    main=$root/examples/watcher/main
    cc_flags=(-std=c11 -Wall -Wextra -Werror -I "$main" "$root/tests/watcher/host.c")
    cc "${cc_flags[@]}" -DWATCHER_BASELINE "$main/baseline.c" -o "$run/baseline"
    "$run/baseline"
    cc "${cc_flags[@]}" -I "$lib" "$lib/libwatcher.a" -o "$run/host"
    "$run/host"
    exit 0
fi

# Read immutable objects, independent of the hardware checkout's working tree.
revision=e9305c779f520c05e86f51ff16dcbaf0073dd83d
target=devices/sensecap-watcher/targets
mkdir -p "$run/reference" "$project/main"
git -C "$CODECRAFT_ROOT" archive "$revision" -- \
    "$target"/bsp/include/bsp_{display,io_expander,knob,pins}.h \
    "$target"/bsp/src/bsp_{display,io_expander,knob}.c \
    "$target/examples/display_color_bars/sdkconfig.defaults" | tar -xf - -C "$run/reference"
export CODECRAFT_ROOT="$run/reference" IDF_TARGET=esp32s3
cp "$root"/examples/watcher/{CMakeLists.txt,sdkconfig.defaults} "$project/"
cp "$root"/examples/watcher/main/{CMakeLists.txt,idf_component.yml,main.c,port.h} "$project/main/"
if [[ $mode == baseline ]]; then
    cp "$root"/examples/watcher/main/{baseline.c,policy.h} "$project/main/"
fi
lock=$root/examples/watcher/dependencies.lock
cp "$lock" "$project/"

cd "$project"
set +u
source "$cache/idf/env.sh"
set -u
version=$(idf.py --version)
[[ $version == "ESP-IDF v6.0.2" ]] || fail "expected ESP-IDF v6.0.2, found $version"
[[ $(xtensa-esp-elf-gcc -dumpfullversion) == 15.2.0 ]] || fail "expected Xtensa GCC 15.2.0"
baseline=ON
if [[ $mode == blood ]]; then
    baseline=OFF
    adapter=${ESP_BLOOD_IDF_ROOT:-$root/../esp-idf}
    idf_pin=$(<"$root/idf.rev")
    [[ $idf_pin =~ ^[0-9a-f]{40}$ ]] || fail "expected a full Git commit in idf.rev"
    mkdir "$run/esp-idf"
    export GIT_NO_LAZY_FETCH=1 GIT_ALLOW_PROTOCOL=""
    [[ $(git --no-replace-objects -C "$adapter" cat-file -t "$idf_pin") == commit ]] ||
        fail "missing esp-idf adapter commit $idf_pin"
    git --no-replace-objects -C "$adapter" cat-file blob "$idf_pin:blood.cmake" > "$run/esp-idf/blood.cmake"
    unset GIT_NO_LAZY_FETCH GIT_ALLOW_PROTOCOL
    echo "IDF adapter: $idf_pin"
    export ESP_BLOOD_LIB_DIR="$lib"
    "$build" esp32s3 watcher "$package" "$lib"
fi

idf.py -B "$run/build" -DIDF_TARGET=esp32s3 -DWATCHER_BASELINE="$baseline" build
exec "$root/tools/verify-watcher.sh" "$mode" "$run"
