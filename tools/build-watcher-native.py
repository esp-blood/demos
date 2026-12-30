#!/usr/bin/env python3
"""Build the standalone Watcher ELF and ROM image offline. No device access."""
import argparse
import hashlib
import io
import os
import re
import subprocess
import sys
import tarfile
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]


def export_sdk(dest):
    checkout = Path(os.environ.get("ESP_BLOOD_ROOT", ROOT.parent / "esp-blood"))
    pin = (ROOT / "sdk.rev").read_text().removesuffix("\n")
    if not re.fullmatch("[0-9a-f]{40}", pin):
        raise ValueError("expected a full lowercase Git commit in sdk.rev")
    git = ["git", "--no-replace-objects", "-C", checkout]
    env = dict(os.environ, GIT_NO_LAZY_FETCH="1", GIT_ALLOW_PROTOCOL="")
    if subprocess.check_output([*git, "cat-file", "-t", pin], env=env) != b"commit\n":
        raise ValueError("sdk.rev must name a commit")
    archive = subprocess.check_output([*git, "archive", "--format=tar", pin], env=env)
    with tarfile.open(fileobj=io.BytesIO(archive)) as source:
        source.extractall(dest, filter="data")
    print("SDK", pin, flush=True)


def check_link(elf):
    symbols = subprocess.check_output(["xtensa-esp-elf-nm", "-g", elf], text=True)
    names = {line.split()[-1] for line in symbols.splitlines() if line.strip()}
    required = {"_start", "blood_main", "watcher_panel_init_step", "watcher_wheel_read",
                "watcher_button", "watcher_backlight_set", "esp32s3_qspi_send",
                "watcher_touch_init", "watcher_touch_read", "esp32s3_i2c_read_raw",
                "watcher_panel_rect", "esp32s3_qspi_repeat16", "watcher_bus_recover",
                "watcher_battery_raw", "watcher_battery_hold", "watcher_battery_status",
                "watcher_speaker_sequence", "esp32s3_i2s_write", "esp32s3_psram_probe",
                "esp32s3_psram_map"}
    if required - names:
        raise ValueError(f"missing native entries {sorted(required - names)}")
    if names & {"watcher_mic_level", "esp32s3_i2s_level"}:
        raise ValueError("unexpected microphone path in the display demo")
    if names & {"app_main", "call_start_cpu0", "xPortStartScheduler", "watcher_run"}:
        raise ValueError("unexpected ESP-IDF or FreeRTOS entry")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--panel-source", type=Path, required=True,
                        help="local esp_lcd_spd2010.c 1.0.2 used as data")
    parser.add_argument("output", type=Path, help="new or empty directory")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if any(args.output.iterdir()):
        parser.error("expected an empty output directory")
    with TemporaryDirectory() as folder:
        work = Path(folder)
        export_sdk(work / "sdk")
        sys.path.insert(0, str(work / "sdk/tools"))
        from build_rt import CC, RT, compile_inputs, run
        from pack_watcher import pack

        inputs = compile_inputs("watcher_native", ROOT / "examples/watcher-native",
                                work, ("esp-println", "watcher"), args.panel_source)
        elf, image = work / "watcher.elf", work / "watcher.bin"
        run(CC, "-nostdlib", "-static", "-Wl,--gc-sections,--fatal-warnings",
            "-T", ROOT / "examples/watcher-native/scratch.ld",
            "-T", RT / "ram.ld", *inputs, "-o", elf)
        run("xtensa-esp-elf-size", elf)
        check_link(elf)
        pack(elf.read_bytes(), image)
        for path in (elf, image):
            output = args.output / path.name
            data = path.read_bytes()
            with output.open("xb") as stream:
                stream.write(data)
            print(hashlib.sha256(data).hexdigest(), output)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, ImportError, tarfile.TarError, subprocess.CalledProcessError) as error:
        sys.exit(f"build-watcher-native: {error}")
