#!/usr/bin/env python3
"""Exercise the offline checker with synthetic UART data only."""
import subprocess
import sys
from datetime import datetime, timedelta
from pathlib import Path
from tempfile import TemporaryDirectory

CHECK = Path(__file__).resolve().parents[2] / "tools/check-watcher-soak.py"
START = datetime(2026, 12, 30, 12)


def record(ms, event, *, clock=None):
    utc = START + timedelta(milliseconds=ms if clock is None else clock)
    return f"{utc.isoformat(timespec='microseconds')}Z {ms} WB# {event}\n"


def group(ms, sequence, level=50, duty=8192):
    return "".join(record(ms, event) for event in (
        f"23 {level}", "30 255", "31 253", f"33 {duty}", f"34 {sequence}", "35 5", "36 0", "38 0"
    ))


def main(log):
    def check(text, *options, success=False):
        log.write_text(text, encoding="ascii")
        result = subprocess.run([sys.executable, CHECK, log, *options],
                                capture_output=True, text=True)
        assert result.returncode == (0 if success else 1), result
        assert "Traceback" not in result.stderr, result
        return result.stdout

    short = ("--seconds", "4")
    a, b = group(0, 65535), group(4000, 0)
    events = ("22 1", "22 0", "43 318", "44 320", "21 99", "33 16208", "45 0", "46 0", "47 1", "47 0")
    changed = a + "".join(record(700, e) for e in events) + group(4000, 0, 99, 16208)
    assert "provisional" in check(changed, *short, success=True)
    check(a + b)
    check(a + group(1850, 0) + group(4000, 1), *short, success=True)
    check(a + group(1849, 0) + group(4000, 1), *short)
    check(a + group(6000, 0), *short, success=True)
    check(a + group(6001, 0), *short)
    check(a + b.replace(record(4000, "38 0"), record(5000, "38 0")), *short, success=True)
    check(a + b.replace(record(4000, "38 0"), record(5001, "38 0")), *short)
    check(a + b.replace("2026-12-30", "2026-02-30"), *short)
    check(a + b.replace("Z 4000", "Z 3999"), *short)
    check(a + b.replace("12:00:04.000000", "12:00:03.999999"), *short)
    for malformed in ("", a, b, a + b[:-1], a + b[:40], a + a + b,
                      a + b.replace("30 255", "30 1"), a + b.replace("31 253", "31 256"),
                      a + b.replace("35 5", "35 16"), a + b.replace("35 5", "35 -1"),
                      a + b.replace("36 0", "36 1"), a + b.replace("38 0", "38 1"),
                      a + group(4000, 2),
                      a + group(4000, 65536), a + group(4000, 0, duty=8191),
                      a + group(4000, 0, 51, 8352), a + group(4000, 0, 101),
                      a + b.replace("WB# 34 0", "WB# 35 0"), a + b.replace("Z 4000", "Z 7000"),
                      a + group(7000, 0), a + group(1000, 0) + group(5000, 1),
                      a + record(2, "22 0") + record(1, "22 1") + b,
                      a + record(3, "22 0", clock=5000) + b, a + b + record(4200, "22 1"),
                      a + b.replace("12:00:04.", "12:00:01."), a + "INVALID\n" + b):
        check(malformed, *short)
    for event in ("0 5301", "0 5202", "1 0", "20 1", "99 -45", "99 0", "25 -2",
                  "26 -1", "27 -1", "42 -8", "24 1", "43 50", "44 30", "22 2",
                  "37 0", "46 1", "47 2", "47 -1", "21 101", "21 -1", "33 0", "60 0", "33 8192!"):
        check(a + record(400, event) + b, *short)
    full = "".join(group(4000 * i, i) for i in range(21601))
    result = check(full, success=True)
    assert "21601" in result and "86400" in result and "provisional" not in result
    check(full[:-len(group(86400000, 21600))])
    print("Synthetic Watcher UART checks passed")


if __name__ == "__main__":
    with TemporaryDirectory() as directory:
        main(Path(directory) / "capture.log")
