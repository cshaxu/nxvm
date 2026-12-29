# RunOS history

Td S1–S3 introduced and renamed the App and selected firmware boot from
a single fixed VHD. Direct Loader was superseded. The six original
commits through 6d8ec8d37 were replayed on NXVM 21c9cc6b9 as d74012182
through 7771c484a. The integrated tree matched the three-way merge and
both product roots matched runnt exactly before the planning revision.

Td S4 consolidated on master. After remote verification the clean runnt
checkout was retired. Its ignored build outputs were generated Ninja trees.
The local and remote branch tips were retained. See [Current](../states/CURRENT.md)
and the [reconciled evidence](../etc/components.md).

Td S5 separated the M0–M2 gates, brought single-VHD Setup into M2 and
retained optional optical installation in M6. No numeric task was admitted.

Td S6 added seven product review gates, including per-round measurement
and bounded, non-overlapping verification. No numeric task was admitted.

Td S7 defined three verification tiers and required Large coverage and
seven individual self-audit findings at every S exit.

[M0 T1](M0-T1-app-and-machine.md) qualified the synthetic reset path.

[M0 T2](M0-T2-lifecycle.md) — Headless controls qualified. Serialize requests through reset completion.

[M0 T3](M0-T3-hardware-profile.md) — Profile v1 checked. The interactive preview remains diskless.

[M0 T4](M0-T4-pc-board.md) — Diskless AT timer, DMA, keyboard and mouse verified. Firmware qualification next.

[M0 T5](M0-T5-firmware-and-vga.md) — M0 complete. WHP cold and reset POST, VGA text, keyboard, memory and shutdown accepted.

Td S9 after M0 consolidated eight former DOS and Windows candidates into
four pairs. Each M1 proposal references both original contracts. M2 and M3
remain roadmap-only. Checked the firmware handoff, pre-NT comparison,
distinct Windows installation paths and deferred host devices. The
documentation scope does not change or requalify the T5 executable.

[M1 T6](M1-T6-dos-boot.md) — Writable fixed VHD boot accepted. Direct and Overlay, DOS marker, native controls and Windows read-only mount verified.

[M1 T7](M1-T7-interactive-dos.md) — Interactive DOS and the pre-NT performance matrix accepted.

[M1 T8](M1-T8-sp2.md) — SP2 OEM Standard PC desktop, persistence, guest restart and performance baseline accepted.

[M1 T9](M1-T9-execution.md) — WHP execution and device scheduling accepted through S5.

[M1 T10](M1-T10-pci.md) — PCI configuration, resources and transfer foundation.

[M1 T11](M1-T11-display.md) — PCI linear display, SP2 takeover and damage.

[M1 T12](M1-T12-ide.md) — PCI IDE and extended addressing.

[M1 T13](M1-T13-vga.md) — graphical startup and bounded MMIO.

[M1 T14](M1-T14-timing.md) — board timing and idle waits.

[M1 T15](M1-T15-device-access.md) — short device transactions.

[M1 T16](M1-T16-display.md) — display and interaction.

[M1 T17](M1-T17-interrupts.md) — interrupt delivery and [proposal](M1-T17-interrupts-proposal.md).

[M1 T18](M1-T18-acpi.md) — ACPI, power and [proposal](M1-T18-acpi-proposal.md).

[M1 T25](M1-T25-native.md#t25-closure) - VGA, VBE and RunVid. [Display proposal](M1-T25-native-proposal.md).

[M1 T26 device qualification](M1-T26-devices.md) closed.

[M1 T27 interactive console](M1-T27-console.md).

[M1 T28 installed Windows measurements](M1-T28-performance.md).

[M1 T29 milestone acceptance](M1-T29-acceptance.md) closes M1.

[M2 T30 window close](M2-T30-close.md) and [proposal](M2-T30-close-proposal.md).

[M2 T31 optical](M2-T31-optical.md).

[M2 T32 SVGA](M2-T32-svga.md) and [proposal](M2-T32-svga-proposal.md).

[M2 T38 installed guest startup](M2-T38-startup.md).
[M2 T40 Windows 7 performance](M2-T40-performance.md#t40-closure) and [proposal](M2-T40-performance-proposal.md).
[M2 T39 Windows 7 RTM](M2-T39-win7.md).

[M2 T37 Intel Ethernet and outbound NAT](M2-T37-network.md#t37-closure).

[M2 T36 Vista RTM closure](M2-T36-vista.md#t36-closure) and [proposal](M2-T36-vista-proposal.md).

[T41 WDDM](M2-T41-wddm.md).

[T42 Direct3D 9Ex runtime](M2-T42-9ex.md).
[T44 Glass frame attribution](M2-T44-glass.md).

[T43 desktop rendering](M2-T43-composition.md).
