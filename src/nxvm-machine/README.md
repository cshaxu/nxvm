# NXVM Machine

The nxvm-machine target adapts the composed board to Emulator Machine.
Runtime owns standard and turbo speed, execution and guest memory access
for x86-debug-product-linear. Media owns the floppy and hard disk providers.

A copied profile may consume physical input through handle_input on the
input executor. The profile borrows the event for that call. Unconsumed
events retain standard delivery. Product policy stays outside Machine.
Standalone builds need NXVM Hardware with its adapter enabled.
