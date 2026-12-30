#!/usr/bin/env python3
"""Record one live Watcher UART stream from POSIX stdin. See docs/soak.md."""
import argparse
import hashlib
import os
import re
import runpy
import select
import sys
import time
from datetime import UTC, datetime
from pathlib import Path

CHECK = runpy.run_path(str(Path(__file__).with_name("check-watcher-soak.py")))
WIRE = re.compile(rb"WB# (0|[1-9]\d?) (0|-?[1-9]\d{0,9})\r")


def stamp():
    return CHECK["Stamp"](datetime.now(UTC), time.monotonic_ns() // 1_000_000)


def capture(log, seconds):
    run = CHECK["Soak"]()
    deadline = stamp().ms + 10_000
    pending = b""
    while True:
        remaining = deadline - stamp().ms
        if remaining <= 0 or not select.select([0], [], [], remaining / 1000)[0]:
            raise ValueError("heartbeat timeout")
        block = os.read(0, 4096)
        now = stamp()
        if now.ms > deadline:
            raise ValueError("heartbeat timeout")
        if not block:
            raise ValueError("UART stream ended early")
        prefix = f"{now.utc:%Y-%m-%dT%H:%M:%S.%fZ} {now.ms} ".encode()
        lines = (pending + block).split(b"\n")
        pending = lines.pop()
        if len(pending) > 64:
            raise ValueError("unterminated UART record")
        for i, line in enumerate(lines):
            match = WIRE.fullmatch(line)
            if not match:
                raise ValueError("malformed UART record")
            code, value = map(int, match.groups())
            if run.first is None and code != 23:
                if not 0 <= value <= CHECK["MAXIMUM"].get(code, -1):
                    raise ValueError(f"unexpected preamble WB# {code}")
                continue
            entry = prefix + line[:-1] + b"\n"
            log.write(entry)
            log.flush()
            run.accept(entry)
            if code == 23:
                deadline = now.ms + 6500
            if code == 38 and (run.count == 1 or run.count % 225 == 0):
                os.fsync(log.fileno())
                print(now.utc, "heartbeats", run.count, flush=True)
            if code == 38 and min(run.last.since(run.first)) >= seconds:
                # Do not ignore a failure or partial record in the final read.
                if pending or i != len(lines) - 1:
                    raise ValueError("trailing UART data after the final heartbeat")
                return run.result(seconds)


def record(path, seconds):
    with path.open("x+b") as log:
        try:
            result = capture(log, seconds)
            os.fsync(log.fileno())
            log.seek(0)
            digest = hashlib.file_digest(log, "sha256").hexdigest()
        except BaseException:
            log.seek(0, os.SEEK_END)
            log.write(b"INVALID\n")
            log.flush()
            os.fsync(log.fileno())
            raise
    print("SHA256", digest)
    print(result)


def main():
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--seconds", type=int, default=CHECK["DAY"])
    args = parser.parse_args()
    if not 1 <= args.seconds <= CHECK["DAY"]:
        parser.error("expected a duration from 1 to 86400 seconds")
    try:
        record(args.output, args.seconds)
    except (KeyboardInterrupt, OSError, ValueError) as error:
        parser.exit(1, f"recording failed: {error or type(error).__name__}\n")


if __name__ == "__main__":
    main()
