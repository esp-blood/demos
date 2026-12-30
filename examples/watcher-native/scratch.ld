/* SDK esp-rt/esp32s3/ram.ld. Keep the lower stack watermark and
   the internal DMA buffers separate from all linked static data. */
ASSERT(__stack_bottom == 0x3fcc4000 && __stack_top == 0x3fcc8000, "stack profile mismatch")
ASSERT(__bss_end <= 0x3fcb0000 && __stack_bottom >= 0x3fcb600c, "scratch region collision")
