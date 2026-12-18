# M1 T12 PCI IDE and extended addressing

## Admission and sequence

Owner approval follows [display](M1-T11-display.md). Keep one fixed VHD,
PCI 5255:0002, primary legacy ports and IRQ14. No additional disk,
media imports or changes to the frozen eight. Windows only. Retain
[T9 obligations](M1-T9-execution.md#hardware-and-remaining-bottlenecks).

1. S1 private stopped PRD validation and gather/scatter on real guest RAM.
   P1 packet, P2 implementation with WHP test, P3 acceptance. No IDE
   feature bits yet. Preserve PIO boot, VGA and linear desktop.
2. S2 opt-in ATA DMA device sequencing and Board resource binding.
   x86-nxvm owns task file, IDENTIFY, media progression and IRQ14.
   Qualify legacy profiles unchanged before connecting the App.
3. S3 connect PCI BAR4, command, status and PRD pointer, direction and
   W1C, start order, fault, IRQ and reset. Only advertise after proving
   complete operation. Verify actual driver binding and DMA activity.
4. S4 measure equal bytes from PIO and DMA, port exits, CPU and wall,
   control and reset tails. Direct cold persistence and Overlay isolation.
5. S5 qualify EXT task file, IDENTIFY, flush and high address boundaries.
   Independently prove sparse fixed VHD and controller limits. Preserve
   CHS/LBA28. No SP2 large disk claim.
6. S6 final product, seven checks, residual risks and delivery. Reassess
   scope per S. Shared changes expand to actual receivers, never bundle
   unrelated publications with a private change.

## S1 ownership

Existing chips/hdc provides ATA PIO. Its DMA byte calls serve Xebec,
not PCI. board-base/hdc owns IRQ and the media callbacks. The App owns
BAR4 and bus master RAM authorization. Core memory queries require the
stopped boundary. Port callbacks latch requests, never re-enter Core.
Snapshot PRDs before writes, bound the table to its remaining 64 KiB
window, check each range and EOT against the requested byte total.
A zero count encodes 64 KiB. Validate before media effects. Preserve
route errors and reject MMIO, firmware holes and masked addressing.
See [Intel ICH5 IDE PRDs](https://www.intel.de/content/dam/doc/datasheet/82801eb-82801er-io-controller-hub-datasheet.pdf#page=177)
for the descriptor format only. No Intel controller identity.
