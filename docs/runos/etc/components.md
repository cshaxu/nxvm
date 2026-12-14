# Component review at NXVM 362777e64

The MyNES App demonstrates an independent Machine driver. Evaluate lib
types, base, storage, console, console-broker and kvm-* with emulator-machine,
emulator-ui and emulator-session. Select emulator-product only if needed.

The x86-nxvm CMake graph exposes separate PIC, PIT, RTC, 8042, keyboard,
PS/2 mouse, video, DMA and HDC chip libraries. Evaluate board-at wiring.
Check ATA geometry and ATAPI support against original media before relying
on HDC. Test interrupt delivery, wake after halt and display mode changes.

board-base links x86-core-machine and therefore software CPU and FPU.
The NXVM Machine, frame conversion and Product paths also reach that board.
Avoid those aggregate targets and x86-debug in the initial runos link graph.
Root configuration still declares shared libraries. This is a source review,
not a verified runtime or binary dependency report.
