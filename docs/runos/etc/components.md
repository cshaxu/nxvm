# Mainline dependency review

Baseline 21c9cc6b9 plus product discovery at 7771c484a. The earlier
archive counts and temporary receiver analysis remain in runnt 6d8ec8d37.
Use the [product design](../design/ARCHITECTURE.md) for policy.

## Established paths

| Evidence | Reuse decision | Still to prove |
| --- | --- | --- |
| [T594](../../nxvm/etc/evidence/t594-s173-audit.md) | Default NXVM, MyOB300 and MyPC110 DSTN ship WHP. Eight Soft pairs remain. | Independent RunOS consumer, neutral Board composition, lifecycle and final link. |
| [T595](../../nxvm/etc/evidence/t595-s13.md) | Keep Machine time ownership, measured executor service and synchronized cancellation. | Active-time accounting across external waits, idle CPU and late IRQ handling. |
| [T596](../../nxvm/etc/evidence/t596-s4.md) | Reuse direct eligible pages and tracked mapping revisions. | 128 MiB topology, A20, ROM aliases and affected-page invalidation. |
| [T597](../../nxvm/etc/evidence/t597-s2.md) | Use Base preflight for spans, provider decline, aliases and DMA. | Replay-free transfers at actual Board boundaries, including disk buffers. |
| [T598](../../nxvm/etc/evidence/t598-s2.md) | Keep the real-mode read shortcut in WHP. | Count real firmware polls, HLT occupancy and status transitions separately. |
| [T599](../../nxvm/etc/evidence/t599-s1.md) | Reuse Emulator exchange and the verified linear ownership model. | A real guest driver and production damage acquisition. VGA remains routed. |

## Link and lifecycle checks

[Root provider](../../../cmake/MachineProvider.cmake) defers the Machine
choice to the executable. [Board targets](../../../src/x86-nxvm/CMakeLists.txt)
use x86-core-machine-api. Standalone builds may supply a Soft alias.
The media leaf links types and storage. Conversion links types, kvm-base,
kvm-window and kvm-console. Neither needs the previously proposed Board
link removal. A configured Soft package does not establish final linkage.

Inspect the [PC composition](../../../cmake/nxvm/NxvmProduct.cmake) and
reuse its provider mechanism without its historical equipment request.
Run the [link check](../../../test/verify_machine_links.cmake) on the new
executable. Check both normal and observable configurations. Keep the
same consumer object linkable to either implementation. A different
execution capability can reject a configuration. Do not install a Soft
fallback. A successful archive build cannot prove a usable machine.

The [current WHP Machine](../../../src/x86-core-whp/machine.c) owns
service accounting. Leave service_poll_ticks zero. Test the [executor](../../../src/x86-core-whp/executor.c)
with port effects, cancellation, partial creation, repeated reset and
failed teardown. Retain one guest-time owner. Reuse public attachments,
chip endpoints and Emulator controls. Require a concrete failed consumer
before adding a Shared API.

### Chips, media and display

Reuse AT wiring, PIC, PIT, RTC, 8237, 8042, keyboard, PS/2 and VGA chip
contracts where supported. No evidence calls for replacing them. Separate
an absent device from an empty drive. Keep equipment flags, CMOS, ports
and IRQs consistent when omitting FDC and optical devices.

[HDD capacity](../../../src/x86-nxvm/machine/media/hdd.c) rounds raw file
length up to whole sectors. This is appropriate for its raw input policy.
Feeding it a fixed VHD as raw exposes the footer. Add a bounded logical
extent before the existing [media contract](../../../src/x86-nxvm/board-base/media_interface.h).
The existing HDD read/write range checks already use virtual_byte_count.
Set that extent once when opening the container, derive CHS and LBA from
it, and audit format and fill paths too. Keep raw callers unchanged. [Storage](../../../src/lib/storage/medium_interface.h)
already supplies random access, exclusive direct mode and a volatile overlay.
Its [write path](../../../src/lib/storage/medium.c) flushes the stream per
successful direct write. Measure host call counts before changing buffering.
Never conflate that overlay with a persistent differencing disk.

[HDC](../../../src/x86-nxvm/chips/hdc/hdc_interface.h) has an ATA PIO
personality, LBA28, opt-in LBA48 and 512-byte records. Retain its status, task file and
IRQ state. [PCI bus mastering](../history/M1-T12-ide.md) uses PRD validation and a bounded
Machine memory transaction, separate from ISA 8237 arbitration. ATAPI needs
packet phases, sense data and optical block sizes. Neither follows from
existing ATA support. Do not add optical I/O to the first boot milestone.

Do not relax the controller validation in machine_board.c for every
profile. The Compaq and IBM WD1003 paths explicitly reject LBA28, and the
WD1003 step-rate contract requires a suitable clock. Enable LBA28 only on
the ATA personality. Use the existing command and next-sector timing inputs
for a measured low-latency profile. Test zero-delay progress and status
visibility before choosing values.

The [Emulator driver](../../../src/emulator/machine/machine_interface.h)
already separates input, wake, heartbeat and frame delivery. Keep its
Console and Window exchanges. Reuse keyboard, mouse and frame conversion
without taking the PC product monitor. Check borrowed frame lifetime on
close. Preserve banked VGA, CT display and legacy text behavior while
evaluating a separately proven linear aperture. Do not assume that an
ordinary RAM write observer sees every directly mapped guest write.

See [hardware notes](hardware.md) and [candidate packages](../proposals/shared-reuse.md).
