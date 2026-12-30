# Watcher hardware test procedure

Use the [native procedure](native.md) for the single-stage ROM image.
This page covers the ESP-IDF comparison builds. Use a new observation record for each
image and board revision. Keep raw serial output and device identifiers private.

## Before connecting

1. Match the unit, revision, panel, power arrangement, and memory to the
   [hardware sources](architecture.md). Resolve unknowns before writing.
2. Identify its serial port by observing the device connect and disconnect.
   Check for an active monitor or other owner of the port.
3. Confirm the user's current write authorization for this board and port.
   Explain which firmware and partition data could be replaced. Do not erase
   the whole chip. Agree on a recovery image and reset procedure.
4. Check the image digest, partition layout, offsets, and flash settings of
   the selected run. This example uses a single factory application.
   If the device uses different partitions, stop and plan the migration before
   risking stored data or OTA recovery. Keep the matching ELF and tool versions.

## Observe each authorized image

Use the C control first when both images are authorized. Repeat the same
stimuli on the Blood image and record differences.

| Step | Expected observation |
| --- | --- |
| Cold boot | The intended application reports boot brightness 50%. Three white bars appear on the panel. No watchdog reset or repeated boot. |
| Rotate slowly in both directions | Encoder deltas have opposite signs. The logged percentages follow the signed raw counts. Record direction and counts per detent. |
| Reach each bound | Additional motion at a bound holds the level at 0% or 100%. At zero the screen may appear off. |
| Press | A new press returns to 50%. Rotate while held. Continued pressure alone triggers no additional reset. Release and press again. |
| Share the expander | Check for unexpected display resets, unreadable samples, missed presses or I²C errors during repeated rotation and presses. |
| Restart | Repeat after reset and a power cycle. Record any startup or recovery failure with the matching backtrace. |

## Record the result

Record UTC time, source commit, dependency lock digest, tool versions, image
hashes, revision, power source, stimulus, expected behavior, actual behavior,
result, and recovery. Mark missing checks as unperformed. Document the private
location of sanitized traces. Never infer a physical pass from a build.

Measure stack headroom on the main task and other live tasks, including
during panel transfers. The [build record](verification.md) reports static
thread-local storage. It cannot predict free stack during the Blood loop.
Log the minimum free heap and check for a downward trend under repeated
input and recoverable bus failures.

The [future hardware qualification targets](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#hardware-qualification)
include extended runs and timing measurements. The [source preview](https://github.com/esp-blood/esp-bsp/blob/main/docs/qualification.md#source-preview)
makes no long-duration reliability claim.
