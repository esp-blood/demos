#!/usr/bin/env python3
"""Check a single saved Watcher RAM probe transcript. See docs/probes.md."""
import argparse
from pathlib import Path
import re

LINE = re.compile(rb"WB# (0|[1-9][0-9]?) (0|-?[1-9][0-9]{0,9})\r?\n")
MARKER = {"psram": 5390, "runtime": 6301, "mic": 6601}


def sequence(probe):
    # Protocols in examples/watcher-{psram,runtime,mic}/main.blood.
    if probe == "psram":
        yield 90, 8 * 1024 * 1024
        yield 91, 0x3C000000
        for phase in range(92, 96):
            for step in range(1, 9):
                yield phase, step
        yield 97, 2097152
    elif probe == "runtime":
        yield from enumerate((3952, 0, 10000, 10000, 20000, 3952), start=1)
        yield 99, 0
    else:
        for code in (1, 2, 3, 4, 5, 6, 10, 11, 12, 7):
            yield code, 0
        for window in range(12):
            yield 60, window
            yield 61, range(65536)
            yield 62, 1
            # SDK docs/watcher-mic.md specifies 896 stereo frames of 16-bit PCM.
            yield 63, 896 * 4
            yield 64, range(16)
            yield 65, range(1024)
            yield 66, range(256)
            # SDK boards/sensecap-watcher/mic.blood checks register 0x16 on stop.
            yield 67, 0xFF
        yield 68, 0
        yield 99, 6601


def check(probe, stream):
    expected = sequence(probe)
    markers = 0
    levels = []
    for number, raw in enumerate(iter(lambda: stream.readline(32), b""), 1):
        match = LINE.fullmatch(raw)
        if not match:
            raise ValueError(f"line {number}, malformed or truncated record")
        code, value = map(int, match.groups())
        if code == 0 and number == markers + 1 and markers < 6 and value == MARKER[probe]:
            markers += 1
            continue
        if not markers:
            raise ValueError(f"expected opening marker for {probe}")
        item = next(expected, None)
        if item is None:
            raise ValueError(f"line {number}, extra data after completion")
        tag, target = item
        valid = value in target if isinstance(target, range) else value == target
        if code != tag or not valid:
            raise ValueError(f"line {number}, expected WB# {tag} {target}")
        if code == 61:
            levels.append(value)
    if next(expected, None) is not None:
        raise ValueError("incomplete transcript")
    if probe == "mic":
        return f"12 windows, span range {min(levels)} to {max(levels)}, zero spans {levels.count(0)}/12"
    if probe == "psram":
        return "two patterns, 4194304 word comparisons"
    return "20000 cooperative steps, 3952 bytes reclaimed"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", choices=MARKER)
    parser.add_argument("trace", type=Path)
    args = parser.parse_args()
    if not args.trace.is_file():
        parser.error("expected a saved transcript file")
    try:
        with args.trace.open("rb") as stream:
            result = check(args.probe, stream)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")
    print(f"{args.probe} transcript complete, {result}")


if __name__ == "__main__":
    main()
