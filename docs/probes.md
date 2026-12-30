# Check a saved Watcher RAM probe transcript

Follow the [host setup](../README.md#run-the-demo-tests-without-hardware)
and run the [Blood checker](../tools/uart) from the demos root.
Set each variable to a private, regular file containing one saved
transcript. The checker never opens a device port.

```bash
esp run tools/uart probe psram "$PSRAM_TRACE"
esp run tools/uart probe mic "$MIC_TRACE"
esp run tools/uart probe runtime "$RUNTIME_TRACE"
esp run tools/uart test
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

For the tested unit, see the [RAM loading observations](watcher-validation.md#ram-diagnostics-after-the-tool-migration)
before comparing a ROM download with a flash boot. Preserve the unmodified
serial capture. Start the protocol file at a complete opening marker and
keep the remainder intact. If the marker or any later record is missing,
discard the run and acquire a new capture.
