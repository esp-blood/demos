#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cache=${ESP_BLOOD_CACHE:-$HOME/Library/Caches/esp-blood-dev}
export BLOOD=${BLOOD:-$(command -v blood || printf '%s' "$cache/blood-host/blood")}
export BLOOD_CACHE_DIR="$work/cache" BLOOD_OFFLINE=1

suite() (
    "${ESP:-esp}" stage "$root/examples/watcher-$1" "$work/$2" \
        --tests "$root/tests/watcher-native/$2.blood"
    cd "$work/$2"
    "$BLOOD" check --db "$work/$2-db"
    "$BLOOD" lint --db "$work/$2-db"
    "$BLOOD" test --db "$work/$2-db" --no-color --release --ubsan
)

if [[ $# == 0 ]]; then
    suite native host
    suite native graphics
elif [[ $# == 1 && $1 == psram ]]; then
    suite psram psram
else
    echo "Usage: $0 [psram]" >&2
    exit 2
fi
