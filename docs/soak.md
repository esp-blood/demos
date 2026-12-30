# Check a Watcher UART soak

Use the [native application](../examples/watcher-native/main.blood) with its
matching [firmware and board record](native.md). Follow the
[host setup](../README.md#run-the-demo-tests-without-hardware) and run the
[Blood UART tool](../tools/uart) from the demos root. The recorder reads
standard input on POSIX hosts. The checker reads a regular file. Neither
opens or resets a serial port.

## Record one run

1. Confirm the board, power source, firmware digest, source commits, toolchain
   and configuration. Keep these details and the raw log private. Record any
   unknown revision. Verify startup separately before starting the timer.
2. Keep a single monitor connected. Start a new file at the first complete
   `WB# 23` record. For each received line, prepend UTC with six fractional
   digits and the host's monotonic clock in whole milliseconds. Write
   single spaces, ASCII and a final LF. A sample record follows.

   ```text
   2026-12-30T12:00:00.123456Z 123456789 WB# 23 50
   ```

3. Retain every record. On malformed input, a disconnect or a failed monitor,
   append `INVALID` and stop. Do not resume, splice traces or discard errors.
4. Run through a complete heartbeat ending in `WB# 38 0`. The interval
   between the first and last `WB# 23` must reach 86,400 seconds on both
   clocks. Keep the file digest and start and end times with the board record.

### Capture a live feed

Before starting the monitor, run the synthetic checks offline. This also
builds and caches the recorder so the feed cannot back up during its
first compilation. Synthetic input provides no board evidence.

```bash
esp run tools/uart test
```

Use an existing trusted passive monitor configured for raw 115200 8N1.
It must forward every byte immediately, preserve CRLF, and close the feed
on disconnect. Disable timestamp prefixes, line editing, buffering and
automatic reconnects. Start after startup at a record boundary. Set
`TRACE` to a new private file path outside the checkout. Pipe the live
monitor's output to this [recorder](../tools/uart/record.blood)
on standard input.

```bash
esp run tools/uart record "$TRACE"
```

The recorder creates a file with mode 0600 and refuses to overwrite it.
It waits up to ten seconds for the first heartbeat. It timestamps each
read on receipt and checks the records as they arrive. A silent source
times out 6.5 seconds after the last group started. The six-second
heartbeat limit below still applies. Early EOF, failed checks or an
interrupted run invalidate the capture. Require successful completion
and keep the printed SHA-256 with the result. A recorded feed can be
replayed at real speed, so the digest and timestamps alone cannot
establish live board behavior.

## Check the file

Set `TRACE` to the capture path. Run the checker from the demo checkout.

```bash
esp run tools/uart soak "$TRACE"
```

For a short rehearsal, add `--seconds 60` to both `record` and `soak`.
A duration below one day yields a provisional result.

## Interpret the result

The checker expects each heartbeat in this order.

| Code | Required value |
| --- | --- |
| 23 | Brightness of 0 to 100 percent, consistent with updates |
| 30, 31 | Unchanged initial expander latch and direction bytes |
| 33 | Raw PWM duty equal to `floor(percent × 1024 / 100) × 16` |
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
This optional procedure supports [future hardware qualification](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#hardware-qualification).
The [source preview](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#source-preview)
requires no long-duration test.
