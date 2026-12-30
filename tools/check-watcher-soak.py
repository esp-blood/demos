#!/usr/bin/env python3
"""Check one timestamped Watcher UART capture offline. See docs/soak.md."""
import argparse
import re
from datetime import datetime
from pathlib import Path
from typing import NamedTuple

DAY = 86400
LINE = re.compile(
    rb"(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d{6}Z) (\d{1,19}) "
    rb"WB# (0|[1-9]\d?) (0|-?[1-9]\d{0,9})\n"
)
# examples/watcher-native/main.blood, interact()
MAXIMUM = {
    21: 100, 22: 1, 23: 100, 30: 255, 31: 255, 33: 16384, 34: 65535,
    35: 15, 36: 0, 38: 0, 43: 411, 44: 411, 45: 0, 46: 0, 47: 1,
}


class Stamp(NamedTuple):
    utc: datetime
    ms: int

    def since(self, earlier):
        return (self.utc - earlier.utc).total_seconds(), (self.ms - earlier.ms) / 1000


class Soak:
    def __init__(self):
        self.first = self.last = self.previous = None
        self.expected = (23,)
        self.level = self.sequence = None
        self.expander = {}
        self.last_code = None
        self.count = 0
        self.max_gap = 0

    def accept(self, line):
        match = LINE.fullmatch(line)
        if not match:
            raise ValueError("invalid or truncated UART record")
        now = Stamp(datetime.fromisoformat(match[1].decode()), int(match[2]))
        code, value = int(match[3]), int(match[4])
        if self.previous and min(now.since(self.previous)) < 0:
            raise ValueError("clock moved backwards")
        self.previous = now
        if code == 0:
            raise ValueError("unexpected startup during soak")
        if code not in MAXIMUM or not 0 <= value <= MAXIMUM[code]:
            raise ValueError(f"unexpected event or failure at WB# {code}")
        if self.expected:
            if code != self.expected[0]:
                raise ValueError(f"expected WB# {self.expected[0]}, received {code}")
            self.expected = self.expected[1:]
        elif code not in (21, 22, 23, 33, 43, 45, 46, 47):
            raise ValueError(f"out-of-order WB# {code}")

        if code == 23:
            if self.last:
                gaps = now.since(self.last)
                if min(gaps) < 1.85 or max(gaps) > 6:
                    raise ValueError("heartbeat outside the 1.85 to 6 second window")
                self.max_gap = max(self.max_gap, *gaps)
                if self.level != value:
                    raise ValueError("unreported brightness change")
            self.first = self.first or now
            self.last = now
            self.level = value
            self.expected = (30, 31, 33, 34, 35, 36, 38)
        elif code in (30, 31):
            if self.expander.setdefault(code, value) != value:
                raise ValueError("initial expander snapshot changed")
        elif code == 34:
            if self.sequence is not None and value != (self.sequence + 1) % 65536:
                raise ValueError("heartbeat sequence discontinuity")
            self.sequence = value
        elif code == 38:
            if max(now.since(self.last)) > 1:
                raise ValueError("incomplete heartbeat within one second")
            self.count += 1
        elif code == 21:
            self.level = value
        elif code == 33 and value != (self.level * 1024 // 100) << 4:
            raise ValueError("duty disagrees with the requested brightness")
        elif code == 43:
            self.expected = (44,)
        self.last_code = code

    def result(self, seconds):
        if self.last_code != 38:
            raise ValueError("capture must end at WB# 38")
        elapsed = min(self.last.since(self.first))
        if elapsed < seconds:
            raise ValueError(f"short run, {elapsed:.3f} of {seconds} seconds")
        label = "provisional" if seconds < DAY else "24h"
        return (f"{label} UART continuity passed, {self.count} heartbeats, "
                f"{elapsed:.3f} s, maximum gap {self.max_gap:.3f} s")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--seconds", type=int, default=DAY,
                        help="minimum span, values below 86400 give provisional results")
    args = parser.parse_args()
    if args.seconds <= 0 or not args.capture.is_file():
        parser.error("expected a positive duration and a regular file")
    run = Soak()
    line_number = 0
    try:
        with args.capture.open("rb") as stream:
            for line_number, line in enumerate(stream, 1):
                run.accept(line)
        print(run.result(args.seconds))
    except (OSError, ValueError) as error:
        parser.exit(1, f"line {line_number}, {error}\n")


if __name__ == "__main__":
    main()
