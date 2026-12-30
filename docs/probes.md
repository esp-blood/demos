# Check a saved Watcher RAM probe transcript

Use Python 3.12 and the [offline checker](../tools/check-watcher-probe.py)
with one private file per run. Set each variable to the corresponding
saved transcript. The checker never opens a device port.

```bash
python3 tools/check-watcher-probe.py psram "$PSRAM_TRACE"
python3 tools/check-watcher-probe.py mic "$MIC_TRACE"
python3 tools/check-watcher-probe.py runtime "$RUNTIME_TRACE"
python3 tests/tools/check-watcher-probe.py
```

Keep original captures private with their board, image digest, source pin,
time interval and test conditions. Use plain ASCII `WB# <code> <value>`
records with decimal fields, one space between fields and LF or CRLF
after every line. Omit timestamps and host metadata. Preserve every probe
record in order. A reset, damaged line or capture gap invalidates the run.
The serial handoff may leave one to six copies of the opening marker.

- [PSRAM](../examples/watcher-psram/main.blood) requires all four 8 MiB
  sweeps and the final word count. Two patterns cover 2,097,152 words each.
- [Microphone](../examples/watcher-mic/main.blood) requires setup, twelve
  ordered windows, 3,584 received bytes per window, cleared sample storage,
  ADC shutdown readback and final clock release. Status fields 64–66 are
  checked only against the masks in the probe. The terminal record can
  follow a failed window. Zero spans are valid constant samples and are
  counted separately. Even nonzero spans alone cannot prove acoustic response.
- [Runtime](watcher-runtime.md) requires two task counts of 10,000,
  allocator exhaustion and recovery, and terminal status zero.

Exit status zero means that the transcript matches the selected protocol.
It cannot authenticate a capture or establish a hardware revision.
The final command tests the checker against synthetic records only.
