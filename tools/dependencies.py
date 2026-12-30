"""Materialize only the Git commits pinned by the demos checkout, offline."""
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def read_pin(path):
    pin = path.read_text().removesuffix("\n")
    if not re.fullmatch("[0-9a-f]{40}", pin):
        raise ValueError(f"expected a full lowercase Git commit in {path.name}")
    return pin


def _export(checkout, pin, dest):
    git = ["git", "--no-replace-objects", "-C", checkout]
    env = dict(os.environ, GIT_NO_LAZY_FETCH="1", GIT_ALLOW_PROTOCOL="")
    if subprocess.check_output([*git, "cat-file", "-t", pin], env=env) != b"commit\n":
        raise ValueError(f"expected a commit at {pin}")
    archive = subprocess.check_output([*git, "archive", "--format=tar", pin], env=env)
    dest.mkdir()
    with tarfile.open(fileobj=io.BytesIO(archive)) as source:
        source.extractall(dest, filter="data")


def export_sdk(dest):
    checkout = Path(os.environ.get("ESP_BLOOD_ROOT", ROOT.parent / "esp-hal"))
    pin = read_pin(ROOT / "sdk.rev")
    _export(checkout, pin, dest)
    print("SDK", pin, flush=True)
    return pin


def export_bsp(dest, *, sdk_pin=None):
    checkout = Path(os.environ.get("ESP_BLOOD_BSP_ROOT", ROOT.parent / "esp-bsp"))
    pin = read_pin(ROOT / "bsp.rev")
    _export(checkout, pin, dest)
    if sdk_pin is None:
        sdk_pin = read_pin(ROOT / "sdk.rev")
    if read_pin(dest / "sdk.rev") != sdk_pin:
        raise ValueError("the BSP and demos must pin the same SDK commit")
    print("BSP", pin, flush=True)
    return pin


def export_native(work):
    sdk, bsp = work / "sdk", work / "bsp"
    sdk_pin = export_sdk(sdk)
    export_bsp(bsp, sdk_pin=sdk_pin)
    sys.path[:0] = [str(sdk / "tools"), str(bsp / "tools")]
    return sdk
