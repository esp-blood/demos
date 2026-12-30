#!/usr/bin/env python3
"""Synthetic Watcher probe transcripts. No hardware access."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

CHECK = Path(__file__).resolve().parents[2] / "tools/check-watcher-probe.py"


def records(*pairs):
    return b"".join(f"WB# {code} {value}\n".encode() for code, value in pairs)


def exercise(path):
    def check(probe, data, expected=None):
        path.write_bytes(data)
        result = subprocess.run([sys.executable, CHECK, probe, path],
                                capture_output=True, text=True, timeout=5)
        assert "Traceback" not in result.stderr, result
        if expected is None:
            assert result.returncode == 1 and not result.stdout, result
        else:
            assert result.returncode == 0 and expected in result.stdout, result

    ps = records((0, 5390), (90, 8388608), (91, 1006632960))
    for phase in (92, 93, 94, 95):
        ps += records(*[(phase, index) for index in range(1, 9)])
    ps += records((97, 2097152))
    rt = records((0, 6301), (1, 3952), (2, 0), (3, 10000), (4, 10000),
                 (5, 20000), (6, 3952), (99, 0))
    start = records((0, 6601), *[(c, 0) for c in (1, 2, 3, 4, 5, 6, 10, 11, 12, 7)])
    windows = [records((60, i), (61, 65535), (62, 1), (63, 3584), (64, i),
                       (65, 1023), (66, 0), (67, 255)) for i in range(12)]
    stop = records((68, 0), (99, 6601))
    mic = start + b"".join(windows) + stop

    for probe, data, expected in (("psram", ps, "4194304"), ("runtime", rt, "20000"),
                                  ("mic", mic, "zero spans 0/12")):
        marker = data.splitlines(keepends=True)[0]
        check(probe, data, expected)
        check(probe, (marker * 5 + data).replace(b"\n", b"\r\n"), expected)
        for invalid in (b"", marker * 6 + data, data[len(marker):], data[:-1], data + data,
                        data + b"\n", b"timestamp " + data, data.replace(b"# ", b"# 0", 1),
                        data.replace(b"\n", b"\r", 1), data + b"INVALID\n"):
            check(probe, invalid)

    check("runtime", ps)
    check("runtime", rt.replace(b"3 10000", b"3 9999"))
    check("runtime", rt.replace(b"99 0", b"99 -15"))
    check("psram", ps.replace(b"94 8", b"94 7"))
    check("psram", ps.replace(b"95 6", b"96 6"))
    check("psram", ps.replace(b"8388608", b"4194304"))
    check("mic", mic.replace(b"65535", b"0"), "zero spans 12/12")
    check("mic", mic.replace(b"65535", b"0", 1), "zero spans 1/12")
    check("mic", start + stop)
    check("mic", mic.replace(windows[5], b""))
    check("mic", mic.replace(windows[5], windows[4]))
    for change in (b"61 -5", b"61 65536", b"62 0", b"63 3583", b"64 16", b"65 1024",
                   b"66 256", b"67 254", b"67 -2", b"68 -1", b"99 0", b"10 -1"):
        tag = change.split()[0]
        match = next(line for line in mic.splitlines() if line.startswith(b"WB# " + tag + b" "))
        check("mic", mic.replace(match, b"WB# " + change, 1))
    print("Synthetic PSRAM, microphone and runtime transcript checks passed")


if __name__ == "__main__":
    with TemporaryDirectory() as tmp:
        exercise(Path(tmp) / "trace")
