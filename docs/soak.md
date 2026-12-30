# Check a Watcher UART soak

Use the [native application](../examples/watcher-native/main.blood) with its
matching [firmware and board record](native.md). This Python 3.12 check reads
a local file. It never opens a serial port.

## Record one run

1. Confirm the board, power source, firmware digest, source commits, toolchain
   and configuration. Keep these details and the raw log private. Record any
   unknown revision. Verify startup separately before starting the timer.
2. Keep a single monitor connected. Start a new file at the first complete
   `WB# 23` record. For each received line, prepend UTC with six fractional
   digits and the host's `time.monotonic_ns() // 1_000_000` value. Write
   single spaces, ASCII and a final LF. A sample record follows.

   ```text
   2026-12-30T12:00:00.123456Z 123456789 WB# 23 50
   ```

3. Retain every record. On malformed input, a disconnect or a failed monitor,
   append `INVALID` and stop. Do not resume, splice traces or discard errors.
4. Run through a complete heartbeat ending in `WB# 38 0`. The interval
   between the first and last `WB# 23` must reach 86,400 seconds on both
   clocks. Keep the file digest and start and end times with the board record.

## Check the file

Set `TRACE` to the capture path. Run the checker from the demo checkout.

```bash
python3 tools/check-watcher-soak.py "$TRACE"
```

For a short rehearsal, add `--seconds 60`. A duration below one day yields a
provisional result. Run `python3 tests/tools/check-watcher-soak.py` to test
the checker with synthetic traces. Synthetic data provides no board evidence.

## Interpret the result

The checker expects each heartbeat in this order.

| Code | Required value |
| --- | --- |
| 23 | Brightness of 0 to 100 percent, consistent with updates |
| 30, 31 | Unchanged initial expander latch and direction bytes |
| 33 | Raw PWM duty equal to `(percent * 1024 // 100) << 4` |
| 34 | Sequence incremented by one modulo 65,536 |
| 35 | Power flags in the range 0 to 15 |
| 36, 38 | Memory check and stack guard both report zero |

The monitor must receive each group within one second. Consecutive group
starts must be 1.85 to 6 seconds apart on both clocks. This capture budget
allows 150 ms of jitter below a two-second period and covers a four-second
period. It applies only to this demo profile.

Between groups, the checker accepts brightness updates, button edges,
PWM readback, paired touch coordinates, marker expiry, successful chimes
and battery hold events. Startup markers, missed wheel transitions,
unexpected events, failed checks, truncated records and clock reversals
invalidate the run. A broken trace alone cannot identify the cause.

A pass establishes continuity of the recorded UART stream. The sampled
memory checks cannot exclude progressive memory loss elsewhere. Measure
stack margins and memory use separately. Count cold starts independently
with evidence of full power loss. An EN reset, a USB disconnect under
battery power or a repeated startup marker does not establish a cold start.
See the [private release criteria](https://github.com/esp-blood/esp-blood/blob/main/docs/roadmap.md#private-release-criteria).
