# IBM PC Hardware

This package owns PC chips, firmware resources, boards and an optional KVM
adapter. RunOS and IBM PC Machine use the adapter directly. Disable it with
`-DIBMPC_HARDWARE_ADAPTER=OFF` for a standalone hardware build without KVM.
The aggregate target is ibmpc-hardware. Product links select device targets.

Each chip lives under chips/<chip>. KBC consumes Keyboard and CT VGA uses
Video. Chips depend inward on Lib Types. Board Base composes peripheral
routes, media, video and guest clock wiring. Board AT and Board XT own
their electrical adapters. The profile binding receives CPU SMIACT and
the consuming profile owns its active-memory decode. Only the adapter
consumes KVM keyboard, mouse and frame contracts. Tests mirror these owners.
CPU execution remains in X86 Core.
