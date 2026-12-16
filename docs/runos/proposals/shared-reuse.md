# RunOS candidate packages

[Queue](../states/QUEUE.md) controls order. These are proposed task and
stage boundaries. Assign numbers only at admission. Use the [mainline
audit](../etc/components.md), [design](../design/ARCHITECTURE.md) and
[measurement protocol](../design/PERFORMANCE.md). Each stage has its
own regression, evidence and closure. Do not defer failed gates to POST.

## Machine link and lifecycle

Start on Windows x64 with the current root graph and a deterministic
in-memory guest. No external ROM, disk, Setup or host device access.

| Candidate stage | RunOS delivery and proof | Block or handoff |
| --- | --- | --- |
| Composition | App-local CMake target and same-object link probe. Select one provider. Record final link map, capabilities and clean unavailable-host diagnostic. | Stop on private includes, dual CPU/FPU implementations or silent fallback. |
| Reset and execution | Bind 128 MiB, reset alias and synthetic ROM. Check a guest-written RAM signature, HLT, repeated reset, partial creation failure, cleanup retry and re-creation. | No stale mapping, callback or second executor. Hand a tested composition to control work. |
| Full-speed control | Drive busy loop, masked HLT, IRQ, NMI, pause/resume, stop and destroy via Emulator. Measure elapsed active time, deadline density, idle CPU, drift and tail latency. | Require exact event counts, no pause catch-up, no lost wake and bounded control. Set budgets from baseline before optimizing. |

Plan each implementation P around one complete tested delivery with its
evidence. Follow the required review and closure P sequence. For new
Shared work stop at a reproducible caller, declare the affected consumers
and qualify the shared change separately. Preserve the P57 eight-tree
freeze, Soft timing, Machine parity and the 19-artifact release matrix.

## Board and POST

After Machine proof, assemble the PIC cascade, PIT, RTC/CMOS, ISA DMA,
8042, A20 and PS/2 around one address and IRQ plan. Validate timer edges,
DMA and input first. Then qualify approved SeaBIOS and video ROM builds
with reproducible hashes, serial trace, VGA text, graphics and reset.
Require 128 MiB reporting, keyboard response and the expected no-disk
endpoint. No FDC, optical drive or pretend PCI device. Pin the firmware
path and video interface before accepting the equipment profile.

## Disk and first boot

After POST, validate a detached fixed VHD with disposable fixtures.
Test exclusive lease, malformed images, overflow, footer exclusion,
last-sector access and closure errors. Then connect ATA PIO and prove
guest MBR execution, DOS prompt, writes, reset, reopen and offline host
round trip. Keep the lease across reset. Stop on a footer change, media
substitution or disagreement between BIOS and device capacity.

## Windows desktop

After DOS persistence, use a separately identified preinstalled Windows
2000 Professional SP4 x86 fixed image. Verify original boot loader,
driver takeover, keyboard, mouse, desktop pixels, persistence, restart
and clean stop. Capture comparable disk, display, IRQ and idle costs.
A boot logo alone fails. PCI IDE DMA or a production LFB needs measured
demand and an actual driver. Neither is a prerequisite for VGA proof.

## Subsequent guests and devices

After the isolated desktop, qualify optional real host devices, original
Setup inside the VM, read-only projection and the [guest matrix](../etc/hardware.md)
in [roadmap](../design/ROADMAP.md) order. Separate each guest's HAL,
firmware, storage driver and ACPI/APIC evidence. Record unsupported
combinations. No fixed optical slot, raw host writes or bundled installer.

## Consumer regression matrix

| Consumer | Preserve | Focused proof |
| --- | --- | --- |
| Default NXVM | Project BIOS, PC monitor, software speed choices and raw disks | DOS prompt, input and disk write, breakpoint and reset |
| My5160 | XT PPI, keyboard, XT storage and refresh | ROM POST, keyboard, transfer and refresh ordering |
| My5170 | AT wiring and WD1003 timing | Setup input, reset, CHS and command deadlines |
| MyDeskPro386 | Compaq controller and memory decode | Dual-drive routing, alias boundaries, write observers and A20 |
| MyPC110 | DSTN, chipset and cards | Bank transitions, card I/O and stable display checkpoint |
| MyOB300 | Firmware windows, card and display | Same input hashes, Main image and pause/resume on each qualified backend |
| runos | Unthrottled execution and one isolated disk | SeaBIOS POST, boot marker, IRQ wake, disk persistence and clean shutdown |
| MyRaidenII | Existing software Machine consumer | Rebuild and exercise V30 behavior after common Machine changes |
| MyNES | Emulator and Lib only | Verify input, presentation and shutdown if common layers change. Keep its link free of x86 dependencies. |

Use the repository's product gates in addition to these focused checks.
Record unavailable firmware or media as missing evidence. Do not infer
compatibility from another model's boot or a matching screenshot alone.
