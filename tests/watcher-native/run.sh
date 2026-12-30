#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
sdk=$work/sdk
python3 -I - "$root/tools" "$sdk" <<'PYTHON'
from pathlib import Path
import sys
sys.path.insert(0, sys.argv[1])
from dependencies import export_sdk
export_sdk(Path(sys.argv[2]))
PYTHON
"$sdk/tools/build-library.sh" host watcher_native "$root/examples/watcher-native" "$work/lib"
cc -std=c11 -Wall -Wextra -Werror -I "$work/lib" "$root/tests/watcher-native/host.c" \
    "$work/lib/libwatcher_native.a" -o "$work/host"
"$work/host"

# Exercise the actual renderer without the main loop. Stream home followed by
# levels 0..100 as little-endian RGB565. The reference was captured at 21a74e2.
mkdir "$work/renderer"
cp "$root"/tests/watcher-native/graphics/*.blood "$root/examples/watcher-native/ui.blood" "$work/renderer/"
"$sdk/tools/build-library.sh" host watcher_native "$work/renderer" "$work/ui"
cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined \
    -I "$work/ui" "$root/tests/watcher-native/graphics.c" "$work/ui/libwatcher_native.a" -o "$work/graphics"
"$work/graphics" | python3 -c '
import hashlib, sys
digest = hashlib.file_digest(sys.stdin.buffer, "sha256").hexdigest()
if digest != "a8b47492f2a5e2fe38ca7d95ff6250d78a36a4ebb791ecd76b78889e766e920a":
    sys.exit("Watcher RGB565 regression: " + digest)
print("Watcher home, 101 slider levels, 17 power states and marker restoration passed")
'
