#!/usr/bin/env python3
"""Rebuild RAM diagnostics for one Watcher. Never open a serial port."""
import argparse
import hashlib
from pathlib import Path
import runpy
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True
export_sdk = runpy.run_path(str(ROOT / "tools/build-watcher-native.py"))["export_sdk"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--panel-source", type=Path, required=True)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if any(args.output.iterdir()):
        parser.error("use a new or empty output directory")
    with TemporaryDirectory() as tmp:
        work = Path(tmp)
        sdk = work / "sdk"
        export_sdk(sdk)
        sys.path.insert(0, str(sdk / "tools"))
        from build_rt import CC, RT, run, service_inputs
        from verify_rt import read_elf

        build = sdk / "tools/build-library.sh"
        memory = ROOT / "examples/watcher-psram"
        host = work / "host"
        run(build, "host", "watcher_native", memory, host)
        run("cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
            "-fno-sanitize-recover=undefined", Path(__file__).with_name("psram.c"),
            host / "libwatcher_native.a", "-o", host / "probe")
        run(host / "probe")

        run(sys.executable, sdk / "esp-pac/generate.py", "--check")
        run(CC, "-c", RT / "start.S", "-o", work / "start.o")
        run(sdk / "tools/build-hal.sh", "esp32s3", work / "hal", "--native")
        console, board = service_inputs(("esp-println", "watcher"), work, args.panel_source)
        for name, source, extra, required in (
            ("psram", memory, (), "esp32s3_psram_map"),
            ("mic", ROOT / "examples/watcher-mic", (board,), "watcher_mic_level"),
        ):
            app, elf = work / name, work / f"{name}.elf"
            run(build, "esp32s3", "watcher_native", source, app)
            run(CC, "-nostdlib", "-static", "-Wl,--gc-sections,--fatal-warnings",
                "-T", ROOT / "examples/watcher-native/scratch.ld", "-T", RT / "ram.ld",
                work / "start.o", app / "libwatcher_native.a", console, *extra,
                work / "hal/libesp32s3_hal.a", "-o", elf)
            blob = elf.read_bytes()
            read_elf(blob)
            symbols = subprocess.check_output(["xtensa-esp-elf-nm", "-g", elf], text=True)
            names = {line.split()[-1] for line in symbols.splitlines() if line.strip()}
            if required not in names or names & {"app_main", "watcher_speaker_play"}:
                raise ValueError(f"unexpected entry set for {name}")
            with (args.output / elf.name).open("xb") as out:
                out.write(blob)
            print(hashlib.sha256(blob).hexdigest(), elf.name)


if __name__ == "__main__":
    main()
