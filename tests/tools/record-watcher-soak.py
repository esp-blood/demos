#!/usr/bin/env python3
"""Test the live recorder with a synthetic POSIX pipe and simulated clocks."""
import contextlib
import hashlib
import io
import runpy
import select
import subprocess
import sys
import time
from datetime import UTC, datetime, timedelta
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[2] / "tools"
RECORD = TOOLS / "record-watcher-soak.py"
CHECK = TOOLS / "check-watcher-soak.py"


def group(sequence):
    return b"".join(f"WB# {event}\r\n".encode() for event in (
        "23 50", "30 255", "31 253", "33 8192", f"34 {sequence}", "35 5", "36 0", "38 0"
    ))


def main(folder):
    log = folder / "run.log"
    args = [sys.executable, RECORD, log, "--seconds", "1"]
    with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE) as proc:
        try:
            proc.stdin.write(b"WB# 38 0\r\n" + group(65535))
            proc.stdin.flush()
            assert select.select([proc.stdout], [], [], 5)[0]
            assert b"heartbeats 1" in proc.stdout.readline()
            time.sleep(2)
            out, err = proc.communicate(group(0), timeout=4)
        finally:
            if proc.poll() is None:
                proc.kill()
    assert proc.returncode == 0 and not err and b"provisional" in out, (out, err)
    assert log.stat().st_mode & 0o777 == 0o600
    data = log.read_bytes()
    assert hashlib.sha256(data).hexdigest().encode() in out
    assert len(data.splitlines()) == 16 and b"\r" not in data
    subprocess.run([sys.executable, CHECK, log, "--seconds", "1"], check=True)
    assert subprocess.run(args, input=b"", capture_output=True).returncode
    assert log.read_bytes() == data

    early = folder / "early.log"
    for seconds in ("0", "86401"):
        bad = [sys.executable, RECORD, early, "--seconds", seconds]
        assert subprocess.run(bad, input=b"", capture_output=True).returncode
        assert not early.exists()
    eof = subprocess.run([sys.executable, RECORD, early], input=b"", capture_output=True)
    assert eof.returncode == 1 and early.read_bytes() == b"INVALID\n"

    recorder = runpy.run_path(str(RECORD))
    a, b = group(1), group(2)

    def simulate(trace, stream):
        tick = 0

        def recv(fd, size):
            nonlocal tick
            assert fd == 0
            tick, data = stream.pop(0)
            assert len(data) <= size
            return data

        def stamp():
            utc = datetime(2026, 12, 30, tzinfo=UTC) + timedelta(milliseconds=tick)
            return recorder["CHECK"]["Stamp"](utc, tick)

        with patch("select.select", side_effect=lambda *args: ([0] if stream else [], [], [])), \
                patch("os.read", side_effect=recv), contextlib.redirect_stdout(io.StringIO()), \
                patch.dict(recorder["record"].__globals__, stamp=stamp):
            recorder["record"](trace, 4)

    split = folder / "split.log"
    simulate(split, [(0, bytes([x])) for x in a] + [(4000, b[:5]), (4000, b[5:])])
    subprocess.run([sys.executable, CHECK, split, "--seconds", "4"], check=True)
    for i, stream in enumerate((
        [], [(0, b"")], [(0, a), (100, b"")], [(0, a)], [(0, a), (4000, a)],
        [(0, a), (4000, b + b"WB# 99 -1\r\n")], [(0, a), (4000, b + b"WB")],
        [(0, a), (1000, b"WB# 0 5301\r\n")], [(0, b"WB# 36 1\r\n")],
        [(0, a.replace(b"\r", b""))], [(0, b"x" * 100)], [(0, b"bad\r\n")],
        [(10001, a)], [(0, a), (6501, b)], [(0, a), (4000, b[:-1]), (5001, b[-1:])],
    )):
        trace = folder / f"bad{i}.log"
        try:
            simulate(trace, stream)
        except ValueError:
            pass
        else:
            raise AssertionError(i)
        assert trace.read_bytes().endswith(b"INVALID\n")
    print("Recorder pipe, digest, permissions, no-clobber and fault checks passed")


if __name__ == "__main__":
    with TemporaryDirectory() as directory:
        main(Path(directory))
