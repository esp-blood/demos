#!/usr/bin/env python3
"""Run the same offline checks as the pull request job."""
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
for folder in ("tools", "tests"):
    for path in sorted((ROOT / folder).rglob("*.py")):
        compile(path.read_bytes(), str(path), "exec")
    for path in sorted((ROOT / folder).rglob("*.sh")):
        subprocess.run(["bash", "-n", path], check=True)

for pin in ("sdk.rev", "bsp.rev", "idf.rev"):
    if not (ROOT / pin).is_file() or not re.fullmatch(rb"[a-f0-9]{40}\n?", (ROOT / pin).read_bytes()):
        sys.exit(f"{pin} must contain one lowercase commit hash")

for name in ("check-dependencies", "check-watcher-probe", "record-watcher-soak",
             "check-watcher-soak"):
    subprocess.run([sys.executable, ROOT / "tests/tools" / f"{name}.py"], check=True)
