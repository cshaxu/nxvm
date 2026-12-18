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

### S1 acceptance

P2 e8eed3159. The executor snapshots at most one 64 KiB PRD window
and checks each segment before copying, even when a target covers a
later descriptor. Test runos.bar used WHP, zero count, EOT, two regions,
both directions, crossed data and table boundaries, invalid tail with
unchanged head and table aliasing. No guest DMA announcement. The
caller owns a contiguous buffer and direction. Complete preflight
before storage writes. Stopping or changing routing between spans
is not allowed. Port callbacks cannot call this operation.

Private full run-c42759af-9454-46d2-ba21-6154c0c7fced from 2906f53ae
passed 1 governance, 6 unit and link, 20 integration, 144.161 s.
Frozen eight unchanged at a73dfd127. RunOS only release SHA-256
2ce0d082c59c9f4883680a97f8192b48e9990502dc678eb7ccb44363c42ecc82.
Local build/t12s1/preview with SP2 linear Overlay, final-boot frame 14
matched login after 25.069 s from first sample. No DMA throughput claim.

## S2 admission

P1 plan. Shared P for ATA task file, Board transfer boundary, tests
and manifests. Separate receiver P per actual Windows owner. Close
with verification evidence. Review size before crossing 10 Ps.
Use the existing sector resolver and IRQ path. Only an opted-in ATA
device can enter DMA wait. PCI direction and scatter remain outside
the chip. No callback into a running Core. Hold no buffer after the
synchronous operation. Reset cancels an unserviced request. No pending
deadline while waiting on the bus master. See [ATA command set](https://read.seas.harvard.edu/cs161/2019/pdf/ata-atapi-8.pdf)
for transfer mode selection and IDENTIFY word 63.

### S2 acceptance

P2 Shared 29930f2db adds explicit opt-in to the existing ATA profile.
READ/WRITE DMA wait for stopped service without a timer. IDENTIFY and
SET FEATURES report multiword modes only for this option. Existing
media and IRQ owners remain authoritative. Reset drops a waiting
request. Board and chip checks include slave routing, two-sector
round trip, failed gather with no write, IRQ and cancellation.
No production profile has enabled the switch yet.

Full Windows verification from fa500b346. Six PCs and RunOS use the
Board. The root delivery tool selects all for Shared. MyNES and
MyRaidenII do not link this HDC but their receivers also refreshed
under that complete matrix. No Linux. Initial run-9320ccd3-d01d-472b-806d-f3562c3c50aa
stopped after one failure in 77 default x64 integrations. MyPC110 WHP
desktop POST 102, cycle frame 324, pause/resume/exit still passed.
Retain the failure. No timing edits. Rebuilt run-f4ae284c-f651-466a-8426-531c19ecd861,
published run-498a04ed-d925-4c32-8278-a2e20bcca777 and passed 2734
in run-4ab84aed-ccc1-48f7-b428-82f1db72682a including desktop 145.16 s,
RunOS 20 integrations, both widths and standalone packages.
P3 through P6 8cd9685c8, bf42c2883, 850573494 and ee9224b43.
Frozen eight match a73dfd127. RunOS
89d9c24d4fa1bd18724dddb29d8d21f7e80dd0e66a902328742d27f9d3529224
reached SP2 login via PIO, local build/t12s2/final-boot frame 13.

## S3 admission

P1 packet. P2 enable the primary compatibility controller, BAR4,
stopped service and a checked real guest. P3 record original guest
binding and any driver limitations. Preserve SP2 and DOS, no fake PCI
identity. Only a real start and completed data operation proves DMA.
S4 retains throughput, persistence, tails and guest driver qualification.
