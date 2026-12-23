# M1 T29 milestone acceptance

### M1 T29 S1 milestone acceptance

Identifier Mode: New. Owner approved after T28 S2 at 1114b48f67.
Read RunOS guide, Current, Queue, TODO, roadmap, goal, architecture,
UI, coding, performance, source and media policy, shared architecture,
coding, execution and document rules and CONTRIBUTING. Map T6 through
T28 to M1 exits. Reuse accepted evidence and T28 installed checks for
unchanged paths. Preserve limitations. No new hardware, guest edits,
comparison group, independent Setup, Linux or M2 admission.

P1 admission, P2 RunOS preview, P3 review and milestone disposition.
One Windows Large via tools/delivery.cmd app runos with the trusted
T28 baseline. Require x64 preview identity, links, eight units,
governance and all 21 RunOS integrations including real DOS and SP2,
input, graphics, disk bounds, control, reset and failure cleanup.
Compare preview to T28 S2 outside build metadata. If changed beyond
that, verify affected installed paths directly. Check current XP boot,
menu, pause, resume and shutdown by direct observation or unchanged
release proof. Use accepted T28 time and resource bounds for history.
No new speed claim. Rerun only diagnosed failed or invalid evidence.
Use canonical RunOS workspaces, five disks, Overlay and 275 GiB floor.
Reserve 3 GiB for automatic fixtures, 120 s no progress for manual
checks. Verify cleanup, seven gates, scope and remote. Block on
missing functional proof, unexplained regression or unsafe storage.

## S1 disposition

P1 b2a058e826, P2 c4737b8659, P3 this record. Close T29 and M1 for
the x64 Windows WHP engineering preview. No M2 admission or new
hardware profile. [Roadmap](../design/ROADMAP.md), [policy](../etc/operations/policy/source-policy.md)
and [performance gates](../design/PERFORMANCE.md) govern these claims.

### Current executable and gates

The baseline c90b9dde9a was verified by the T28 S2 push. Only RunOS
records changed through P1. tools/delivery.cmd app runos selected
RunOS alone. Cached Windows Large run-ab98079d-076d-40ec-95f6-986d9a5ac5aa,
publication run-21e8116a-60c1-4580-9f80-008ca7bad9f3, review
run-975627c5-e136-4968-9fba-73d341703043, commit
run-5516d8f8-4712-49c1-9a27-1cdd12e15ac7, verified push
run-3fecae32-196d-4203-aae5-ea03bb7cd488. 15 batches, 30 executed,
zero equivalent substitutions, skips or failures. Preparation 5.757 s,
build 7.992, discovery 0.083, publication 0.030, tests 25.248,
wall 46.215. T28 S1 App wall 43.851 s with different inputs.
No repeat, peer App integration, peer publication or Linux run.

RunOS 0.1.0018, AMD64, 780342 bytes, SHA-256
4bfdaec640e3b92acf19dcb9ddf81c7cfb2f2f214754d08e927f06526c9ad76f.
Compared every byte with [T28 S2](M1-T28-performance.md#s2-windows-qualification).
Only offsets 136,137 (COFF time), 216,217 (PE checksum), and
488046,488047,488049,488050 (build clock 11:02:14 to 11:18:48)
differ. Same firmware inputs, installed profile and XP digest
e4105a9d606d4d167a96e6575fc952e4a5c75a953479c6ddfe1c50c2b818d875.
Reuse the deployed XP interaction and shutdown. No timing extrapolation.

### Exit map

Names below omit the runos. prefix. JUnit case time includes setup
and cleanup. It cannot measure desktop readiness.

- [T6](M1-T6-dos-boot.md), [T7](M1-T7-interactive-dos.md).
  Storage and Board own bounds and ATA. vhd, lease, guest-dos
  (7.793 s), guest-native (7.891 s), console and post cover the
  writable path, boot, text, cursor, mouse, hotkeys and cleanup.
  Retain the read-only offline mount, marker and detach evidence.
- [T8](M1-T8-sp2.md), [T9](M1-T9-execution.md).
  Product and Machine own startup, executor and shutdown. guest-sp2
  (20.652 s) verified the installed desktop. machine, service, soft,
  control and cleanup.create/once/always check lifecycle, reset,
  paused time and recovery. No runtime fallback to Soft.
- [T10](M1-T10-pci.md), [T11](M1-T11-display.md),
  [T12](M1-T12-ide.md). resources, bar, memory, guest-pci,
  guest-linear and lease exercise Board decode, mapped graphics,
  CF9 reset and disk transfers. Preserve DMA cancellation and PRD
  bounds evidence. The sparse EXT fixture crosses 0x0fffffff to
  0x10000000. No native large-disk guarantee from a small OS disk.
- [T13](M1-T13-vga.md), [T14](M1-T14-timing.md),
  [T15](M1-T15-device-access.md), [T16](M1-T16-display.md).
  Keep measured WHP completion and wait boundaries. guest-graphics,
  guest-qualify, draw and scanout exercise transitions, complete
  frames, unchanged suppression, packing and sparse writes.
- [T17](M1-T17-interrupts.md), [T18](M1-T18-acpi.md),
  [T22](M1-T22-acpi.md). Use recorded PIC/APIC, IRQ, timer,
  suspend boundary and actual HAL takeover with acpi and control.
  Both installed disks now use ACPI PIC. Preserve S5 and distinguish
  Machine pause and deadline gaps from host sleep or guest S3.
- [T19](M1-T19-inventory.md) transferred inventory to
  [T23](M1-T23-xp.md). The latter proved English XP SP3 VL x86
  guest Setup, startup, application interaction, DMA and persistence.
  [T20](M1-T20-vga-execution.md), [T21](M1-T21-display.md) and
  [T24](M1-T24-execution.md) own instruction, VGA and transfer
  evidence. No QEMU parity or new exit benchmark. Both Core link
  checks passed with the shared contract.
- [T25](M1-T25-native.md), [T26](M1-T26-devices.md).
  rom, ddc and addon complement the real display and hardware
  inventory. Installed Windows 2000 Professional SP2 OEM x86 and
  XP have RunVBE and RunGuest. T26 S6 recorded 57 and 69 present
  nodes respectively without problems. Do not claim the same
  driver state on a clean install. The separate Setup repeat
  remains withdrawn.
- [T27](M1-T27-console.md), [T28](M1-T28-performance.md).
  Current Session delivers hotkeys and Product handles power exit.
  S2 captured menu open and dismissal, CAP, resume and normal exit
  zero for each installed disk. XP Start 7.119 s and confirmation
  to exit 4.220 s, SP2 12.378 and 20.521 s. Host loads 58.41%
  and 45.40% exclude these from performance comparisons.

### Scorecard and seven gates

Use T28 S1 for the matched comparison and T28 S2 for the later
keyboard contract. The stable 30 s dwell SP2 Start changed from
12.913 to 12.295 s and XP from 6.746 to 7.033 s. Exit changed from
9.481 to 9.508 s and 3.730 to 3.807 s respectively. Neither crosses
both 10% and 250 ms. Early shutdown controls were noisy. Retain
the older boot gap and guest service waits without attributing them
to the last keyboard change.

1. Owners of validation remain storage, Board and Session. No new
   guards, polling or compatibility bypass.
2. Reviewed product, Machine, Board, firmware, storage and addon
   boundaries. Core selection remains at link time. Ten frozen tree
   IDs match the b1e72c7b baseline.
3. Reuse the prior installed checks under the byte comparison above.
   No replacement harness, overlapping test or repeated installation.
4. No production or test source edited. Zero changed function paths
   or cyclomatic delta. Preview size delta zero.
5. Current, Queue, roadmap, manual and history distinguish deployed
   behavior, previous profiles and future work.
6. T28 S1 signed-in idle missed 2% (XP 8.54%, SP2 7.68%).
   Seven samples over 60 s showed no sustained growth. Guest and
   active host seconds matched at millisecond resolution on both.
   Pause and resume p95 met 20 ms on both, input open p95 met
   30 ms on XP (15.7 ms), missed on SP2 (65.7 ms). Pointer
   p95 was 28.1 ms XP right press and 22.4 ms SP2 left dismissal,
   different operations. SP2 right-click follow-up unresolved.
   The 8 s login median on the original T12 profile, stable login
   idle, complete 60 Hz paint tails and matched native compute/RAM
   ratios remain unproven. No direct comparison with auto-login.
7. Matching units and scenario owners remain separate. The actual
   registered suite covered all 30 App entries. Other products and
   independent shared rebuilds excluded by unchanged inputs.

[Debt](../states/TODO.md) retains triggers for stale graphics, SP2
black screen, early shutdown, device timing, lease and delivery
recovery, performance tails and additional storage. Keep multi-DPI,
physical pointer boundaries and Setup observations conditional on
the appropriate host or future installation. Automatic fixtures
retired. Only the five named disks remain, free space above 278 GiB
at boundary checks. Keep normal caches, receipts and manual release.
No new external sources, disk maintenance, snapshot branch or M2 task.
