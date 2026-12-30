#!/usr/bin/env python3
"""Build a CPU0 RAM probe and check its exact UART transcript in QEMU."""
import argparse
import hashlib
from pathlib import Path
import re
import runpy
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True
export_sdk = runpy.run_path(str(ROOT / "tools/build-watcher-native.py"))["export_sdk"]
EXPECTED = b"WB# 0 6301\r\n" * 6 + (
    b"WB# 1 3952\r\nWB# 2 0\r\nWB# 3 10000\r\nWB# 4 10000\r\n"
    b"WB# 5 20000\r\nWB# 6 3952\r\nWB# 99 0\r\n"
)


def host(work, sdk, probe):
    # Like SDK tests/check-packages.py, keep only public service entries
    # from each archive because each host package includes its own runtime.
    build = sdk / "tools/build-library.sh"
    run = subprocess.check_call
    objects = []
    for name in ("esp-alloc", "esp-rtos", "esp-println"):
        package = name.replace("-", "_")
        out = work / name
        run([build, "host", package, sdk / name, out])
        lib, obj = out / f"lib{package}.a", out / "service.o"
        if sys.platform == "darwin":
            api = out / "exports"
            names = subprocess.check_output(["nm", "-gU", lib], text=True)
            api.write_text("".join(symbol + "\n" for symbol in
                                   re.findall(rf" (_{package}_\w+)$", names, re.M)))
            run(["cc", "-nostdlib", "-r", "-Wl,-all_load", lib, "-o", obj])
            run(["nmedit", "-s", api, obj])
        else:
            run(["cc", "-nostdlib", "-r", "-Wl,--whole-archive", lib,
                 "-Wl,--no-whole-archive", "-o", obj])
            run(["objcopy", "-w", "-G", package + "_*", obj])
        objects.append(obj)
    app = work / "app"
    run([build, "host", "watcher_runtime", probe, app])
    test = work / "host"
    run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
         "-fno-sanitize-recover=undefined", "-I", app, Path(__file__).with_name("host.c"),
         app / "libwatcher_runtime.a", *objects, "-o", test])
    if subprocess.check_output([test]) != EXPECTED:
        raise ValueError("unexpected runtime transcript")
    print("Host passed two-task run, UART failure and eight single-word corruptions")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", action="store_true", help="only run host fault injection")
    parser.add_argument("output", type=Path, nargs="?", help="new or empty directory for ram.elf")
    args = parser.parse_args()
    if args.host == (args.output is not None):
        parser.error("select --host or provide a RAM output directory")
    with TemporaryDirectory() as folder:
        work = Path(folder)
        sdk = work / "sdk"
        export_sdk(sdk)
        probe = ROOT / "examples/watcher-runtime"
        if args.host:
            return host(work, sdk, probe)
        args.output.mkdir(parents=True, exist_ok=True)
        if any(args.output.iterdir()):
            parser.error("expected an empty output directory")
        out = work / "probe"
        subprocess.run([sys.executable, sdk / "tools/build_rt.py", "esp32s3",
                        "watcher_runtime", probe, out, "--with", "esp-alloc",
                        "--with", "esp-rtos", "--with", "esp-println"], check=True)
        # The 4 MiB image is disposable QEMU input. Only the ELF leaves here.
        qemu = runpy.run_path(str(sdk / "tests/rt/qemu.py"))
        elf = out / "image.elf"
        qemu["check"](elf, out / "image.bin", work, EXPECTED)
        data = elf.read_bytes()
        path = args.output / "ram.elf"
        with path.open("xb") as stream:
            stream.write(data)
        print(hashlib.sha256(data).hexdigest(), path)


if __name__ == "__main__":
    main()
