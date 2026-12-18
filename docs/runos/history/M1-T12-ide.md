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

### S3 P2 b04d9799b and P3 acceptance

Enabled the existing PCI function and primary task file. PI 80h,
BAR4 at C000h on SP2, compatibility IRQ14, command 01h after BIOS
and 05h in Windows. A 128 KiB executor scratch area serves a complete
ATA28 command. No pending pointers after return. Status W1C and ATA
interrupt acknowledgement are independent. CAP reports successful
bus bytes and failed commands, not durable media throughput.

Real DOS program on an isolated prepared image performed WRITE DMA
then READ DMA, compared every word, rejected wrong direction, cleared
error/interrupt and left Start armed across CF9 and host resets.
Initial run-8dc54c3d-9b1a-4e0c-94f9-e8bf8fedc4d3 failed runos.lease
in translated.asm because it required the old PCI class dword. A probe
expecting command 05h at BIOS also failed. Preserved exact 01h and
changed only PI. Full run-ad3bd6de-8d4b-4f49-94a6-3c03fa5539dc from
86270af73 selected only RunOS, passed 1 governance, 6 unit/link and
20 integrations in 142.639 s. Frozen eight unchanged. 0.1.0017
8d9333228d6b6b12a842e099e8d0b140e6d7e07cc1f5371a70fd6053eb4a9c8d
in build/t12s3/preview, SP2 login final-boot frame 14.

S4 blocker retained. SP2 inspect frames 88/99/108 showed Standard Dual
Channel PCI IDE Controller, healthy primary channel, DMA if available,
current PIO Mode. Probe bcap with BM status 20h also transferred zero
DMA bytes. Final preview confirms zero reads, writes and faults at login.
No Windows DMA or throughput claim.

## S4 admission

P1 qualification. P2 real guest data path and diagnostic probes. P3
delivery and transfer of any further shared requirements. Test only
on owned copies. No changes to running legacy configurations. Keep
release measurements separate from command tracing. Compare matched
payload and operations, alternate order after a warm pair for at least
three pairs. Require equal data, fewer data exits and a wall median
gain above 5% with at least two wins before claiming acceleration.
Do not infer an SP2 gain from DOS.

### P2 Shared admission after experiment

The owner permits non-frozen Shared repairs. P1 local linker trace on the
S3 release graph counted one SRST, 4361 READ SECTORS, 151 WRITE SECTORS
and zero DMA in bplain. bmode selecting MWDMA2 via the chip task file
at cold boot had the same outcome. bsrst performing that selection
on SRST release led to 1646 C8h and 139 CAh, 32804352 read and 302080
written bus bytes, no fault. All matched SP2 login. These diagnostic
runs are not production timing or a firmware implementation.

P3 make MWDMA2 the real default for the opt-in controller at both reset
boundaries. Preserve PIO and explicit SET FEATURES choices until reset.
Test IDENTIFY after mode change and SRST. No injected guest command,
PCI impersonation, firmware change or edits to the eight. Separate
receiver Ps and an App test P, then acceptance. Keep LBA48 in its own S.
