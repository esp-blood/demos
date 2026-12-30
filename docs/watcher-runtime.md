# Watcher CPU0 runtime check

The [standalone probe](../examples/watcher-runtime/main.blood) exercises the
Blood scheduler, allocator and console on ESP32-S3. It runs independently
of the display application. It uses internal SRAM and the ROM console.
It never writes flash or enables the panel.

## Reproduce the check

Follow the [host setup](../README.md#run-the-demo-tests-without-hardware)
for Blood 0.0.27 and esp-tools. The target check also requires the
[standalone SDK tools](https://github.com/esp-blood/esp-hal/blob/main/docs/standalone.md#prepare-the-tools)
and the SDK's pinned ESP32-S3 QEMU. Run from the demos root with a sibling
SDK checkout containing [the pin](../sdk.rev). The runtime check needs
no BSP checkout or panel input.

```bash
export ESP_BLOOD_ROOT="$PWD/../esp-hal"
esp run tests/watcher-runtime --host
out=$(mktemp -d)
esp run tests/watcher-runtime "$out"
```

Both commands use the pinned SDK archive. The [host test](../tests/watcher-runtime/host.blood)
runs the same service code with simulated RAM and UART. It injects a
serial failure and flips one bit in each task word in separate runs.
The target check compares the QEMU UART stream byte for byte and checks
CPU0's return address. The only retained output is `ram.elf`. Keep
QEMU flash images off hardware.

## Interpret a RAM run

Use a separately authorized RAM loader after the [hardware checks](hardware.md#before-connecting).
Record the ELF digest, SDK pin, device revision and results. The probe
repeats `WB# 0 6301` six times so that a late serial handoff can lose
initial markers. Require a complete marker followed by these fields in
order. A missing field, an unexpected value or a reset invalidates the run.

| UART record | Observation |
| --- | --- |
| `WB# 1 3952` | The 4 KiB arena supplies and reclaims a contiguous 3,952-byte payload. |
| `WB# 2 0` | An additional byte fails after the scheduler, two cells and the reserve consume all payload bytes. |
| `WB# 3 10000` | The first task completed 10,000 steps. |
| `WB# 4 10000` | The second task completed 10,000 steps. |
| `WB# 5 20000` | Both counters sum to 20,000 and neither task remains runnable. |
| `WB# 6 3952` | All allocations can be reclaimed as a single payload. |
| `WB# 99 0` | The probe completed successfully. |

Each step requires a successful `esp_rtos_next` call in alternating task
order. The dispatcher updates one task's counter and its inverse, then
yields or exits. It checks both task records against the dispatch count
and two distinct guard pairs. A negative terminal code identifies the
failed check in the probe. The scheduler uses a synthetic tick and one
CPU0 stack. This checks cooperative state separation. Independent stacks,
preemption, memory protection, TLS isolation and C callback latency
remain outside this test. Reset after the observation to return to flash.
