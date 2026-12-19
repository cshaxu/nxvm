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

### P3 through P8 acceptance

Opt-in DMA reset 066f92faf. Receiver commits f2504e9bc, 3a72473c8, c4a4f6e18, a6e49b774 in
NXVM, MyNES, MyRaidenII, RunOS order. No change to historical task files
or frozen trees (diff against a73dfd127). Windows Shared verification
from 8b97f5293 at 26ca149a7, run-3c668775-6f90-4e10-9464-1fdcb0ecd62c
build 1138.221 s, run-c28b5a3c-df13-41f0-aebc-11c13143deaa publication,
run-5fdd5ed8-9ad9-493c-9cce-1672bf7201f3 full 2734 passed including 20
RunOS integration cases. Root Shared scope includes the two non-HDC
product pairs. Initial review run-155f75bf-664f-4626-b31b-90251dbde639
blocked after three concurrent proposal/queue edits. Preserved the
patch separately and restored the exact checked inputs for review.
No qualification bypass. Deliver 0.1.0017 in build/t12s4/preview,
SHA-256 b1eaa7d5617fa985d2c5496e0e5bfe7bced642c3998e21f5a205bd74abbc9d24.
The optional local INI uses the installed S4 display clone in Overlay.
No media or local driver install checked in.

Serial release.cjs, T11 S5 capture method with S3 PIO vs S4 DMA. All
eight matched. Wall from first frame and corresponding process CPU ms.

| Order | PIO wall / CPU | DMA wall / CPU |
| --- | ---: | ---: |
| Warm AB | 32824 / 28485 | 15551 / 10640 |
| BA | 32735 / 28953 | 15557 / 10187 |
| AB | 32862 / 29219 | 15494 / 10015 |
| BA | 32708 / 28672 | 15538 / 11016 |

Median 32735 to 15538 ms, process CPU 28953 to 10187 ms. Including
initial capture delay, 35060 to 17785 ms to observed login. Sampling
about 1.94 s. No credentials or desktop start in this measurement.
Each B read 32804352 and wrote 322560 DMA bytes with zero faults.
Each A recorded zero. Exit including controller at most 618/604 ms
after warmup. No idle gain claimed. Results depend on this disk and
host. Earlier individual launches had different write counts.

Local measure.cjs, sync.inc and syncperf.log. DOS COM, 64 reads of
64 sectors starting at zero, fill, compare every word to first block
and verify rotating XOR against source. Poll final BSY and DRQ before
reuse. Early short diagnostic failed checksums (exits through exits4).
The first bad word FFF8 in exits10–14 matched the FAT at sector 64.
The probe could issue the next task file before final PIO service could
retire. Short runs with completion polling passed three pairs. Exclude
the premature protocol timings even where the release happened to pass.

Command to checked marker including DOS launch, polling and validation,
ms PIO/DMA warm 908/165 then BA 926/167, AB 838/168, BA 887/167.
Three wins, median 886.59 to 167.44 ms. Separate WHP exit counter over
entire boots in sync.log and sub/cwd/counts.txt, same checked workload.
VP exits 27780/11285, I/O 27194/10720, data 4368/272, task 10382/1827,
bus master 2/4299. The 4096 data exit difference matches the sectors.
No raw media rate or guest instruction equivalence inferred.
Pause response at most 18.14 ms and quit 36.42 ms after warmup.
reset.log on DOS clones, CF9 to date 228/200 ms, host reset ack 59/63
ms, through resumed date 204/219 ms. Direct reopened with the exact
sector pattern, boot and footer intact. Overlay file unchanged in full.
Retain S5 extended addressing and S6 combined review.

## S5 installed Overlay

Owner revision after ff22eee36. P1 admission, P2 test and preview,
P3 proof and retirement. S6 receives all original S5 EXT requirements.
S7 receives the complete original S6 review. Preserve historical results.
Replace preparation with T11 login outside rows 250 through 339, pause
and exit. The two local images differ in 428 blocks of 4096 bytes.
Keep the old reference until the new installed baseline passes.

### S5 P3 acceptance

Owner approved the checkpoint change after the previous 640x480 test
timed out on the driver-equipped disk. P2 bf8d87b8d uses installed.vhd
dc76fd2f82efe94eb0aa2e1ff95e2f3f6ed25cb645eaa5ec5e861315b74f4231.
The 800x600 BGRA reference from T11 S5 excluding rows 250 through 339
has SHA-256 5d97b93dbcfba5ec6bec38c5cd71cd6bcd9ac45c9882d12ade7f4f76045c9b2a
including width and height. Overlay login, pause, exit and both disk
checks passed in 25.58 s. No sign-in or comparison to T8 boot duration.

RunOS only from ff22eee36. Build run-0e00ac2d-0c59-475b-a592-81299d3fa6f3,
publish run-fe7817d1-fa3c-447f-abb2-89871c8f09ae, test
run-6e76ab9d-bb3a-4627-b091-8542aceb7a38. Seven unit and twenty
integration passed. Commit argument quoting failed before mutation.
Same reviewed tree committed and pushed. Frozen trees unchanged.
SP2 work had four files, 843754 bytes and no disk. Removed all seven
guest work directories (53 files, 319787024 bytes) and verified old
t8s19/trial.vhd after acceptance (2111865344 bytes). Avoid another
2111865344 bytes per SP2 run. Three ignored samples remain. Keep
receipts, T11 reference, approved evidence and actual build caches.
Owner backlog sweep removed 3763 spent files (507443521 bytes),
including byte-matched source and firmware copies. Coordinator removes
build/t12s5 after push. S6 and S7 retain original obligations.

## S6 layout

P1 admission. Coordinate root wiring and private tree relocation as one
qualified change with separate Shared and runos commits. Reconcile each
changed receiver by target. Close with scope and link proof. Preserve
original S5 EXT requirements in S7 and S6 final review in S8. The empty
old cmake directory has no module to move. Keep product registration
beside its sources and tools under tools/runos.

## S6 acceptance

Correction of record. P1 967e9943d admitted S6. The delivery script
mistook a rerun suffix for the step number. Titles S6f P2 through P5
belong to S6. Shared P2 2c327a6f3 routes the App through root build,
qualification and ownership checks. RunOS P3 cbb3ab796 moves sources,
tests, tools and guide and delivers the preview. Neither implements EXT.
NXVM P4 cba3584e5 and MyNES P5 9288f9a31 reconcile 15 and two Windows
receivers. Stopped before the last commit. Preserve published history.
MyRaidenII P6 9deeaefcc reconciles the final pair under the corrected title.

Owner narrowed integration to RunOS after P1. Cached Windows build
run-c8909de7-ca55-4367-a0c4-8705a4c75bca (318.404 s), publication
run-2f90abda-051f-4b61-b4a9-01aca96e9619 (35.581 s) and test
run-2f4c74c9-0881-4727-a411-b87ff08fa7ea (641.882 s) cover 19 receivers
and the RunOS preview, 2516 units, 32 checks and 20 RunOS integrations
(63.251 s). No other product integration claim. Installed SP2 Overlay
login and pause/exit passed. No P57 tree changes against a73dfd127.

Earlier test receipts retained by prefix. 8c7ba66a exposed obsolete
Node cache paths, refreshed in nine trees. 1844dc10 discovery cancelled
on scope change. d98d751a exposed missing scanout registration, now
explicit. 80770f56 saw old tracked paths until the move was staged.
2c61a772 hit 300 s at 705/709 x64 default units. Original limits passed.
96488586 and 2c749268 failed only guest-linear after 730.650 and
582.398 s. Three single and four headless runs passed, one of two
group repeats failed. A stale client stayed flat 0x0c0c0c for 154 polls.
An ordinary invalidation recovered exact RGB in 30/30 trials including
six requiring repaint. The test now waits for 800 by 600 and requests
one synchronous repaint before RGB, Space and CF9 checks. Ten isolated
runs and the group passed within unchanged limits. This does not prove
automatic first paint. Track that separately in [TODO](../states/TODO.md).

Keep receipts and persistent caches. Coordinator removes spent guest
fixtures and retires build/t12s6 after delivery. S7 EXT and S8 combined
review wait for the repository validation efficiency work.

## S7 extended addressing

S6 migration titles did not deliver EXT. After T601, qualify the opted-in Shared controller and RunOS receiver with real task-file sequencing, capacity, overflow, reset and persistence evidence. Deliver P1 packet, Shared and each affected product separately, then S7 evidence. Retain S8 final audit. Preserve the roadmap drafts and leave T13 inactive.

## S7 acceptance

P1 9fdead926, Shared P2 8e60fc536, NXVM P3 0f8c814c9 and runos P4 579ce6dcc.
Scope from verified fe5a3182b. Apply the [T12 exception](../states/QUEUE.md)
to the packet's planned Large depth. Windows affected builds and units,
Medium selection of all RunOS integrations only. No other App integration
claim. Exclude MyNES, MyRaidenII and unchanged lower layers.

- Build run-cf48d3d9-df4d-41d8-b921-d9b2f31ab8b5 took 1171.319 s,
  including 1158.223 s build. 1501 compile actions and 941 executable
  links including tests. Ninja dependency records show all 554 x64 PC
  compile actions included changed HDC or Board headers. RunOS had
  35 such actions plus two compilations of changed vhd.c.
- Publish run-cfc98715-da2d-443f-afc7-a46606b2583b took 8.407 s.
  Fifteen PC receivers and preview 0.1.0018. Binary comparison matched
  886b25d9ec9c12e369479232f7096f54f9ccb5c0fc29d2f3d7c4797ad5af941e.
- Test run-cea3b5b8-6bb3-46a1-99aa-2d82a692cb71 took 318.416 s.
  Discovery x64-default took 154.85 s. All 60 batches passed,
  1086 unit, 3 checks, 20 RunOS integrations including installed
  SP2 Overlay login and pause/exit (26.27 s test) and lease (4.19 s).
  1091 executed and 18 covered by equivalence. Preserve the receipts.

[ATA register order](https://documents.westerndigital.com/content/dam/doc-library/en_us/assets/public/western-digital/product/internal-drives/eol/cinemastar-series/product-manual-cinemastar-5k500.pdf#page=82)
uses high bytes first. Both ABIs tested HOB, DMA EXT write and read
across 0x1234ffffffff, invalid span before write, 65536 count and SRST.
The guest boot sector checked EDD capacity, reads at 0x0fffffff and
0x10000000, IDENTIFY, WRITE EXT, FLUSH EXT and READ EXT at 0x10000001.
Direct host reads confirmed the last sector, boot, sector one, extent
and footer. Supplemental edge.asm used the same published EXE with
24h reads at both boundary addresses before the final write and checked
A5A5 and 5A5A. Passed. NTFS sparse fixture payload 128 GiB + 1024 B.
This tests a native guest port driver, not Windows SP2 large-disk support.
Keep the three local assets, their Overlay policy and persistent caches.
Coordinator retires scratch after S8. No frozen change against 79366d73e.

## S8 combined review

P1 admission after S7 P5 5c71e3141. Review S1 through S7 and reconcile active guidance, then close T12 by documentation only. No new T admission.

## S8 acceptance

P1 9ae7a5897. Review d733356b1 parent through 579ce6dcc by T12
ownership, including S6f titles. Documentation only after S7. Verified
the same preview against the delivered image. S14 intervened in MyNES
only (ddb4977e6). Preserve that work and the uncommitted future plans.
All 19 releases and one preview accounted for. No T13 admission.

1. The device validates the full EXT span against capacity before writes.
   The App validates guest PRDs and RAM permissions before copying.
   VHD bounds also protect independent storage callers. These checks
   address different inputs. Real media errors propagate to IRQ/status.
2. App PCI function and RAM authorization feed Board service at a stopped
   boundary. HDC owns registers, IRQ and record progression. Existing
   callbacks reach App storage. No backend dispatch, private imports or
   frozen edits. S6 changed layout and registration, not device behavior.
3. Retain one sector path across CHS, LBA28, EXT and DMA. Replace the
   28-bit file cap and 256-sector staging limit. A single 32 MiB static
   staging area accommodates the largest EXT request per process.
   Changed code files total 8581 to 9526 lines including tests and build
   rules, excluding unchanged moves. Distinct probes cover port behavior,
   guest RAM and host persistence.
4. Decisions 814 to 1004 across touched functions and file rows below.
   Highest 190 unchanged in the task-file test. Production dispatch
   38 to 51 from extra command families, HOB read/write selection and
   DMA capability gates. Isolate EXT range and count logic. Other growth
   covers PRD walking, direction, reset, fault, completion and test cases.
   Dispatch remains a maintenance concern. No new backend or profile fork.
5. Review the command, descriptor snapshot, checked transfer, counted
   completion and IRQ paths including reset and cancellation. The App
   retains its 100 us PIO inter-sector delay. Build and link checks passed.
   Serial LTRANS and non-locking cache warnings require separate writer
   ownership. No change to the compiler or cache policy.
6. S4 same-work medians with completion polling show DOS 886.59 to
   167.44 ms and 4096 fewer data exits. SP2 first-frame to login
   32735 to 15538 ms, process CPU 28953 to 10187 ms. Retain the S4
   reset, control and persistence evidence and failed diagnostics above.
   No new capacity speed claim, idle claim or SP2 large-disk guarantee.
7. S7 verified matched HDC, App and storage tests in one selection.
   Independent package contracts remain distinct. No test rerun for
   documentation. The 16 published receivers retain the S7 hashes.
   Keep receipts and caches. Coordinator cleared 57 spent entries
   (319886190 bytes), rescanned zero, retires t12ext after push.

T12 complete. Keep M1 open and stop before the next manual admission.

### Cumulative decisions

T12 technical commits only, R100 ignored. Before first and after last T12 touch per function, mapped through S6. Path totals sum scores minus one per function. JS uses AST decisions, C uses branches, case labels, loops, ternaries and short circuits. File rows include declarations. CMake reports function decisions. Assembly uses conditional branches and loops per file.

| Path | Function | Before | After |
| --- | --- | ---: | ---: |
| src/app-runos/board/pci_interface.h | file | 1 | 1 |
| src/app-runos/board/transfer.c | runos_pci_transfer | 11 | 2 |
| src/app-runos/board/transfer.c | file | 1 | 1 |
| src/app-runos/board/transfer.c | authorize | - | 10 |
| src/app-runos/board/transfer.c | copy_ram | - | 2 |
| src/app-runos/board/transfer.c | describe | - | 13 |
| src/app-runos/board/transfer.c | runos_ide_transfer | - | 4 |
| test/app-runos/integration/machine/bar.c | runos_check_bar | 4 | 4 |
| test/app-runos/integration/machine/bar.c | file | 9 | 9 |
| test/app-runos/integration/machine/bar.c | check_prd | - | 2 |
| src/x86-nxvm/board-base/controller_interface.h | file | 1 | 1 |
| src/x86-nxvm/board-base/hdc.c | x86_nxvm_board_hdc_initialize | 15 | 15 |
| src/x86-nxvm/board-base/hdc.c | file | 1 | 1 |
| src/x86-nxvm/board-base/hdc.c | x86_nxvm_board_hdc_service_ata_dma | - | 4 |
| src/x86-nxvm/board-base/hdc_interface.h | file | 1 | 1 |
| src/x86-nxvm/board-base/machine_board.c | file | 1 | 1 |
| src/x86-nxvm/board-base/machine_board.c | x86_nxvm_board_service_ata_dma | - | 3 |
| src/x86-nxvm/board-base/machine_board_interface.h | file | 1 | 1 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_identify | 9 | 12 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_execute_command | 38 | 51 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_create | 6 | 11 |
| src/x86-nxvm/chips/hdc/hdc.c | file | 3 | 3 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_dma_media | - | 7 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_service_ata_dma | - | 14 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_transfer_mode | - | 8 |
| src/x86-nxvm/chips/hdc/hdc.h | file | 1 | 1 |
| src/x86-nxvm/chips/hdc/hdc_interface.h | file | 1 | 1 |
| test/x86-nxvm/board-base/board_hdc_smoke.c | main | 95 | 102 |
| test/x86-nxvm/board-base/board_hdc_smoke.c | file | 1 | 1 |
| test/x86-nxvm/board-base/board_hdc_smoke.c | dma_sink | - | 3 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | main | 190 | 190 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | file | 1 | 1 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_transfer | - | 3 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_dma | - | 9 |
| app-runos/CMakeLists.txt | file | 4 | 4 |
| src/app-runos/board/ata.c | runos_ata_attach | 2 | 2 |
| src/app-runos/board/ide.c | read_register | - | 3 |
| src/app-runos/board/ide.c | set_command | - | 5 |
| src/app-runos/board/ide.c | write_register | - | 6 |
| src/app-runos/board/ide.c | runos_ide_attach | - | 1 |
| src/app-runos/board/ide.c | runos_ide_reset | - | 1 |
| src/app-runos/board/ide.c | transfer | - | 7 |
| src/app-runos/board/ide.c | runos_ide_service | - | 5 |
| src/app-runos/board/ide.c | file | - | 1 |
| src/app-runos/board/ide_interface.h | file | - | 1 |
| src/app-runos/board/pci.c | write_data | 11 | 12 |
| src/app-runos/board/pci.c | runos_pci_install | 7 | 8 |
| src/app-runos/machine/driver.c | reset | 3 | 3 |
| src/app-runos/machine/driver.c | run | 14 | 15 |
| src/app-runos/machine/driver_interface.h | file | 1 | 1 |
| src/app-runos/machine/session.c | runos_speed | 8 | 8 |
| src/app-runos/machine/session.c | runos_session | 14 | 14 |
| src/app-runos/product/main.c | interactive | 2 | 2 |
| src/app-runos/product/main.c | start | 21 | 21 |
| test/app-runos/CMakeLists.txt | file | 18 | 19 |
| test/app-runos/integration/firmware/translated.asm | file | 15 | 15 |
| test/app-runos/integration/product/pci.asm | file | 5 | 13 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_reset_controller | 4 | 5 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_dma_identify | - | 4 |
| test/app-runos/integration/product/pci.cjs | file 1 | 1 | 1 |
| test/app-runos/integration/product/pci.cjs | file 1 callback 1 | 4 | 1 |
| test/app-runos/integration/product/pci.cjs | file 1 callback 2 | 1 | - |
| test/app-runos/integration/product/pci.cjs | scenario 1 | - | 4 |
| test/app-runos/integration/product/pci.cjs | verify 1 | - | 4 |
| test/app-runos/integration/product/native.c | prepared | 15 | - |
| test/app-runos/integration/product/native.c | boot_sp2 | 11 | 11 |
| test/app-runos/integration/product/native.c | wmain | 22 | 22 |
| test/app-runos/integration/product/native.c | file | 5 | 5 |
| test/app-runos/integration/product/native.c | login_visible | - | 18 |
| test/app-runos/integration/product/windows.cjs | file 1 | 1 | 1 |
| test/app-runos/integration/product/windows.cjs | main 1 | 11 | 7 |
| test/app-runos/integration/product/windows.cjs | verifyDisk 1 | - | 2 |
| CMakeLists.txt | file | 34 | 35 |
| cmake/QualificationTargets.cmake | file | 9 | 9 |
| test/tools/component_headers.js | file 1 | 5 | 5 |
| test/tools/component_headers.js | owner 1 | 17 | 17 |
| test/tools/component_headers.js | resolve 1 | 4 | 3 |
| test/tools/component_headers.js | isTest 1 | 2 | 1 |
| test/tools/component_headers.js | verify 1 | 29 | 27 |
| test/tools/component_headers.js | check 1 | 17 | 17 |
| test/tools/impact.js | file 1 | 2 | 3 |
| tools/shared/candidates.js | file 1 | 1 | 1 |
| tools/shared/candidates.js | identity 1 | 4 | 4 |
| tools/shared/impact.js | file 1 | 1 | 1 |
| tools/shared/impact.js | impact 1 | 10 | 10 |
| tools/shared/impact.js | impact 1 callback 2 | 1 | 1 |
| tools/shared/impact.js | impact 1 callback 3 | 1 | 2 |
| src/app-runos/CMakeLists.txt | file | 4 | 3 |
| test/app-runos/guest/package.cmake | file | 2 | 2 |
| test/app-runos/integration/firmware/serial.c | file | 1 | 1 |
| test/app-runos/integration/product/native.c | graphics_test | 23 | 28 |
| tools/runos/check.cmake | file | 3 | 3 |
| tools/runos/firmware.cmake | file | 9 | 9 |
| tools/runos/runvid.cmake | file | 1 | 1 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_lba | 1 | 2 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_resolve_sector | 24 | 24 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_advance_lba | 5 | 8 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_complete_data_sector | 3 | 4 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_begin_read | 3 | 2 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_begin_write | 3 | 2 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_verify_sectors | 6 | 5 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_read | 21 | 27 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_write | 27 | 34 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_count | - | 4 |
| src/x86-nxvm/chips/hdc/hdc.c | x86_hdc_extended_command | - | 13 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_query | 5 | 5 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_read_record | 7 | 7 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_write_record | 8 | 8 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_ext_task | - | 2 |
| test/x86-nxvm/chips/hdc/hdc_taskfile_smoke.c | fixture_ext | - | 11 |
| src/app-runos/storage/vhd.c | inspect_disk | 6 | 6 |
| src/app-runos/storage/vhd.c | file | 1 | 1 |
| test/app-runos/integration/firmware/extended.asm | file | - | 17 |
| test/app-runos/integration/product/lease.cjs | file 1 | 2 | 2 |
| test/app-runos/integration/product/lease.cjs | exercise 1 | 4 | 4 |
| test/app-runos/integration/product/lease.cjs | extended 1 | - | 3 |
