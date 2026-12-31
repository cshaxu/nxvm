# IBM PC Machine

The ibmpc-machine target adapts the composed board to Emulator Machine.
Runtime owns standard and turbo speed, execution and guest memory access
for x86-debug-product-linear. Media owns the floppy and hard disk providers.

A copied profile may consume physical input through handle_input on the
input executor. The profile borrows the event for that call. Unconsumed
events retain standard delivery. Product policy stays outside the runtime.
Standalone builds need IBM PC Hardware with its adapter enabled.

The separate ibmpc-machine-backend target owns the five traditional PC DLLs'
machine settings, factory, lifetime and command extensions. The host runs the interactive session and owns identity and presentation.
The backend supplies machine and control bindings via nxvm_backend_interface.h.
IBM PC Product supplies PC commands, hotkeys and drive A policy. Neither
runtime nor media uses the backend or IBM PC Product. Set
IBMPC_MACHINE_BUILD_BACKEND=OFF to configure the runtime without them.
Standalone backend builds need the root ABI header and IBM PC Product.
