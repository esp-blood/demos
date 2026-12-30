#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
sdk=${ESP_BLOOD_ROOT:-"$root/../esp-blood"}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"$sdk/tools/build-library.sh" host watcher_native "$root/examples/watcher-native" "$work"
cc -std=c11 -Wall -Wextra -Werror -I "$work" "$root/tests/watcher-native/host.c" \
    "$work/libwatcher_native.a" -o "$work/host"
"$work/host"
