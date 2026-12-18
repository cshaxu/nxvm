# M1 T9 WHP execution and device scheduling

[Queue](../states/QUEUE.md) · [T8 controls](M1-T8-sp2.md#s21-preinstalled-acceptance)

Improve the measured Windows 2000 bottleneck under the existing Machine
contract. Keep the same guest, Standard PC, 128 MiB, firmware, PIO, VGA
and boot entry. No PCI expansion, IDE DMA, LBA48, LFB or new edition.
No firmware shortcuts, synthetic polling results or clock acceleration.

| Candidate | Outcome and transfer |
| --- | --- |
| S1 | Cover the missing interval from network preparation to logon. Compare wall, CPU, guest time, exits and capture. Choose the next experiment. |
| S2 | Isolate the dominant cost with a reversible experiment and the same guest-visible checkpoints. Stop on lost time, IRQ or input. |
| S3 | Implement only a demonstrated improvement in its owner. Separate any Shared change, enforce both backend links and verify affected receivers. |
| S4 | Check idle, shutdown, keyboard and stop tails, persistent state, DOS controls and matched Windows performance. Audit the cumulative scope. |

Split by evidence. Do not introduce an optimization if correctness or
improvement is unproven. Keep a short list of remaining measured costs.
Use [performance rules](../design/PERFORMANCE.md#qualification-gates)
and [execution gates](../../rules/EXECUTION.md#task-performance).

## S1 Interval attribution

T8 release controls remain unchanged. S20 recorded 175.320 and 179.877
wall seconds around preparation (Direct, first and restarted boot).
S21 Overlay stopped before this interval. Do not combine those samples
with the diagnostic run below or infer a speed change.

Local build/t9s1/trace, private Overlay clone of S19 cc0036107c38.
Instrumented link against the same App objects. Count successful
WHvRunVirtualProcessor returns, time that call, runos_capture and
runos_settle with QPC, sample Machine elapsed ticks and process CPU once
per second at settlement. Durations include scheduling, not additive CPU
shares. Count VGA by GPA A0000–BFFFF and IDE by ports 1F0–1F7. No guest
patches. No trace code in deployment. External controller frames 3 menu,
14 loader, 25 GUI, 35 preparation, 130 login, 150 shutdown selection,
157 shutdown, 194 safe to power off. Exit 0. Base hash unchanged.
Use sample.csv, metrics.csv, ports.csv and sum.cjs to reproduce.

| Active interval s | Wall s | Machine s | CPU s | VGA exits | Port exits (IDE) | HLT | VP s | Capture s | Produced | Settlement s / calls |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Preparation 70–240 | 170.111 | 140.843 | 172.875 | 5648318 | 519185 (40604) | 867 | 74.162 | 16.693 | 9846 | 0.140 / 145796 |
| Catch-up 250–265 | 15.010 | 51.693 | 13.906 | 10907 | 30319 (13924) | 8497 | 0.845 | 1.850 | 114 | 4.975 / 10009847 |
| Login 267–282 | 15.017 | 15.019 | 4.922 | 728 | 1696 (0) | 1500 | 0.098 | 1.490 | 30 | 1.614 / 2955075 |
| Shutdown 310–365 | 55.049 | 45.461 | 55.422 | 1833689 | 151207 (2975) | 0 | 23.860 | 5.494 | 3196 | 0.042 / 44342 |

All memory exits in these windows were in VGA space. Whole-run port
leaders 3CEh 404155 and 3C5h 339637. Counting exits does not assign all
time to a device. Machine lag peaked at 36.692 s and fell below 9 ms
at 265 s. This is guest time debt, not evidence of permanent lost ticks
or of a guest network timeout. IRQ delivery during catch-up remains to
be checked. No production optimization admitted by these observations.

### Transfer

- Machine driver.c requests 1 ms then heartbeat.c admits one overdue
  deadline before returning to the executor callback. Board deadline
  arbitration includes video, PIT and RTC. Distinguish winning sources,
  IRQ-visible edges and zero-work returns before coalescing anything.
- console.c gates capture at 16.67 ms. Generic video.c computes
  buffer_changed before walking the full planar frame. Measure unchanged
  versus changed snapshots and pixel equality separately from the
  much larger number of trapped accesses. Do not map VGA latches as RAM.
- S2 should measure device dispatch versus VP entry and compare the
  effect of reducing conversion work at unchanged presentation cadence.
  Keep exact operand, interrupt and time accounting. Validate on paired
  release runs through login and shutdown before accepting any change.

App Large Windows x64 17/17 in 16.09 s including both links. Registered
commands identical to T8. Deployed and manual WHP PE 0.1.0012 SHA-256
2ed074f15022675af66a1402c66ff95a09f0f832f89ec549aa2e853d27324cf9.
S10 receiver seal rechecked. No changes to production, tests or assets.

## S2 Operand and deadline attribution

Repeat S1 on a private copy in build/t9s2/trace. Same release objects,
wrap WHvEmulatorTryMmioEmulation with QPC and count first instruction
bytes and direction. For every 256th successful next-output query,
compare all three channel distances (ties count separately). These are
queries, not pin transitions. No extra VP entries. See trace.c one
directory up and calc.cjs, extra.csv and sample.csv together.

At host seconds 70–230, 160.118 wall, 129.954 Machine, 164.859 process
CPU. All 4,990,041 memory exits were VGA. All 4,641,747 writes started
with AA (unprefixed STOSB). Native memory emulation 57.198 s, VP 68.086,
capture 17.217 for 9,195 produced frames, settlement 0.128. Ports 463,125,
IDE 36,289. PIT hits 86/67,306/0. Peak active debt 41.591 s. At 250–265
the guest advanced 42.294 s across 8,312,106 settlements to within
11 ms of the active target. Retain this transient debt in the comparison.
Do not ascribe the whole network interval to networking, IDE or HLT.

Steady 270–285: 15.107 wall and guest, 5.234 CPU, VP 0.091, capture
1.401 for 29 produced frames, settlement 1.718 and 2,975,047 calls.
PIT hits 9/7,824/0. Do not omit channel 1. Board refresh can use
HOLD and complete a row. WHP service_slice checks the bus first,
then executor_run checks management, mappings, NMI and IRQ. A halted
no-wake returns zero service but execute_budget still requests CS, RIP
and flags every time. Planar capture also recalculates blank intervals
for each dot even with unchanged content. Reduce those costs while
retaining every edge and complete frame. Leave paged writes with the
SDK (translation, page-table side effects and exact completion).

Shutdown seconds 305–355: 1,591,685 VGA, 1,480,538 AA, 2,722 IDE,
18.176 s native emulation and 5.485 s capture. Frames 1/8/21/31/123/
127/147/154/191 menu, loader, GUI, preparation, settings, login,
shutdown choice, shutdown and safe. Exit zero. Overlay SHA unchanged.
App Large 17/17, identical case inventory, both links. Reverified
0.1.0012 SHA 2ed074f15022 including hand-test copy and unchanged 19
receiver seals, frozen trees and production inputs since S1. No rebuild
of deployed files required.

## S3 Promotion protocol

One Shared qualification for two private costs with independent checks.
Keep WHP halt state only when supplied by an actual hardware HLT exit,
discard on reset or any VP re-entry including management. Compare with
register reads. Factor independent CRTC axes out of planar pixels,
retain every output pixel, blank, split, pan, latch and dirty contract.
No mapping, timer, retirement, clock or ABI changes. P1 admission, P2
Shared sources and tests, receiver commits by owner for changed files,
RunOS preview, evidence and acceptance. Stage only after verification.

Serial, same host and power plan. Warm each side then alternate order
for three release pairs from the same S19 Overlay image. Match menu,
preparation (exclude animation stripe), logon (either caret phase) and
ten further ~2 s sampling periods after four settling periods. Compare
median wall and process CPU. Require idle CPU down at least 10%, no
median boot regression over 5% or two frames, whichever is larger.
Compare the same animation interval in diagnostic links (at least 20%
less capture time per frame), verify unchanged halted register values
and wake. Check shutdown separately. Five measured DOS pairs after
warmup. Flag median regressions over 10% and 10 ms. Retain failures.
For disputed results or range above 15% of median on a deciding metric
add up to two pairs and withhold disputed claims if still inconclusive.
No claim of general throughput from an idle or capture improvement.

## S3 Implementation

Shared changes are private. The HLT exit already supplies CS selector
and base, RIP and RFLAGS. Save those four fields and halted status.
Invalidate on processor creation and before real re-entry. A management
return to a halted caller uses live registers. No change to halt service
ticks, injection checks, cancellation, DMA, snapshots of a running
processor or either public link. IRQ test observes EIP 6 then 17.
The VGA mode used here has ega_field_dots zero by construction.
The candidate therefore specializes full unblanked groups rather than
building a blanking table. One expansion transposes four plane bytes
into eight indices. Test all 256 byte patterns and mixed stencil colors.
The diagnostic mux shares the expansion. Panned and partial groups
and active EGA blanking retain per-dot selection. No guest memory cache.

Local build/t9s3/trace uses the S2 recipe with a native register
comparison on every hardware HLT. Frames 1, 17, 28, 118, 134 and 142
show menu, GUI, preparation, logon, shutdown choice and shutdown.
During seconds 70–200 of both trials the same animation was visible.
S2/S3 capture 13.969/5.669 s for 7,469/7,480 produced frames (1.870/
0.758 ms each, down 59.5%). Includes all capture calls. Machine time
advanced 105.583/113.555 s in about 130 wall seconds. VGA exits
4,021,135/4,294,938. More work in the same time, no reduction claimed
in exits per store. Peak observed boot debt 41.591/26.193 s, paid
down by logon idle. S3 seconds 245–260: 15.056 wall and Machine,
3.406 CPU. Background IDE activity differed. Judge idle on releases.
Frame 183 safe shutdown. Exit zero. All 57,662 observed HLT comparisons
passed through the last sample. Final sample 381.758 active vs 381.746
Machine. Keep the active graphics lag and keyboard tails open.

### Release comparison

Windows, Balanced, GCC 16.1.0 x64 Release, same host and fixed S19
Overlay, identical firmware, no concurrent builds. A = 0.1.0012,
B = 0.1.0013. Local nt.cjs, warm.log, pairs.log, repeat.log, retry.log,
verify.cjs and metrics.csv. Sample about every two seconds. Warmups A/B
227787/219834 ms to login excluded. Idle is CPU as a percent of one
host core over ten sampling intervals after four additional intervals.
All times below in ms. The first three A idle percentages exceeded the
15% range-to-median criterion. Added BA and AB. Original p5B controller
terminated with C000013A at frame 40 in preparation, before a login
or exit command. No guest failure identified. Preserve this incomplete
trial separately. Identical-input retry completed. Hash checked all
15 VHD files including source, diagnostic, warmups and interrupted run.

| Trial | Menu to prep wall / CPU | Prep to login wall / CPU | Total wall / CPU | Idle wall / CPU | Idle % |
| --- | --- | --- | --- | --- | --- |
| p1A | 49704 / 46641 | 189164 / 190312 | 238868 / 236953 | 20502 / 8766 | 42.76 |
| p1B | 47146 / 43547 | 173066 / 176250 | 220212 / 219797 | 21136 / 4406 | 20.85 |
| p2B | 47210 / 43297 | 175345 / 179313 | 222555 / 222610 | 21198 / 4234 | 19.97 |
| p2A | 48804 / 45390 | 185403 / 189641 | 234207 / 235031 | 21121 / 7640 | 36.17 |
| p3A | 48829 / 45203 | 183979 / 187453 | 232808 / 232656 | 21679 / 7813 | 36.04 |
| p3B | 47751 / 43797 | 172665 / 175609 | 220416 / 219406 | 21256 / 4422 | 20.80 |
| p4B | 47858 / 44173 | 172408 / 175468 | 220266 / 219641 | 20558 / 4296 | 20.90 |
| p4A | 48335 / 44468 | 167215 / 169406 | 215550 / 213874 | 19519 / 6609 | 33.86 |
| p5A | 49003 / 44313 | 73198 / 73375 | 122201 / 117688 | 19966 / 4501 | 22.54 |
| p5retryB | 48576 / 44702 | 175286 / 176328 | 223862 / 221030 | 19487 / 4062 | 20.84 |

Median total wall 232808/220416, process CPU 232656/219797.
Median CPU occupancy 36.04/20.84%, down 42% in this series. Both idle
medians and the first three pairs meet the target. Even the highest
B occupancy is below the lowest A. Magnitude varies. Retain the
unusually short 122201 ms p5A, both reversed wall comparisons, and
the interruption. The 5.3% median wall reduction meets non-regression,
but baseline spread precludes a stable boot speed claim. Boot timer
variability needs separate tracing before attributing that difference.
No general throughput claim.

DOS pair.cjs and result.cjs, warmup plus five alternating pairs for
each of qualify and graphics. All 24 completed. Median / min / max,
times in ms except idlePercent and runningCPU (%) and host/guest (s).
For five trials nearest-rank p95 is the maximum. No median regression
above both limits. Keep both keyboard outliers. No DOS idle claim.

| Metric | A | B | Median delta |
| --- | --- | --- | --- |
| prompt | 1800.43 / 1750.01 / 1961.17 | 1703.99 / 1691.09 / 1774.95 | -96.43 |
| work | 204.85 / 204.12 / 206.61 | 204.80 / 202.61 / 206.58 | -0.06 |
| pauseBusy | 16.29 / 15.90 / 32.06 | 16.29 / 15.89 / 17.21 | -0.00 |
| resume | 15.33 / 14.96 / 15.56 | 15.16 / 14.03 / 15.84 | -0.17 |
| key | 22.51 / 20.60 / 130.33 | 24.26 / 21.83 / 143.76 | 1.75 |
| pauseMasked | 11.15 / 9.11 / 15.57 | 9.62 / 7.29 / 15.00 | -1.52 |
| pauseIdle | 16.20 / 15.92 / 16.49 | 16.03 / 15.88 / 16.40 | -0.17 |
| idlePercent | 19.96 / 16.65 / 28.86 | 13.83 / 0.07 / 23.08 | -6.13 |
| reset | 47.80 / 47.32 / 47.99 | 47.55 / 46.33 / 48.10 | -0.25 |
| reboot | 475.89 / 473.92 / 477.14 | 476.24 / 475.38 / 477.09 | 0.34 |
| readback | 554.55 / 552.39 / 556.70 | 555.26 / 552.86 / 558.06 | 0.70 |
| quit | 55.51 / 53.69 / 59.24 | 56.07 / 54.56 / 56.58 | 0.56 |
| runningCPU | 97.90 / 94.70 / 100.70 | 98.20 / 97.60 / 100.60 | 0.30 |
| host | 1.17 / 1.17 / 1.19 | 1.18 / 1.17 / 1.19 | 0.01 |
| guest | 1.11 / 1.10 / 1.12 | 1.11 / 1.08 / 1.11 | 0.00 |
| paint | 210.26 / 206.10 / 222.78 | 206.35 / 188.54 / 222.02 | -3.91 |
| wall | 2937.00 / 2796.00 / 3047.00 | 2797.00 / 2641.00 / 2891.00 | -140.00 |
| cpu | 1109.38 / 1062.50 / 1187.50 | 1046.88 / 1015.63 / 1187.50 | -62.50 |

### Verification and delivery

P1 195a4a32d. P2 Shared df87cfc43 changes only two implementations,
their mirrored tests and four manifests. No private consumer imports,
public header or settings changes. No timer or guest feature bypass.
Independent NXVM 221 x86 and 221 x64, WHP 10 x64 (include the two
focused cases once each on x64). Cached full builds, specialized
gates, registered/pass inventories 711 x86 unit, 717 x64 unit, 65
x64 integration. App Large both links and 17/17, DOS, graphics,
native controls. P57 successor baseline f0b55ea33 eight trees unchanged.
See local stand.cmake, gates.cmake, inventory.cjs, publish.cmd,
audit.cjs, whp.cjs, seal.cjs and deliver.cjs under build/t9s3.

P3 NXVM 5f20a081b, P4 MyNES 02411fc48, P5 MyRaidenII b59c0a9b7.
Windows full publication with PE, backend, banner, revision and INI
checks. WHP release probes passed first attempt: AT console and pause
1344 ms, MyOB300 lifecycle 108392, MyPC110 fresh 48235 and lifecycle
85568. P6 RunOS 97689359f preview 0.1.0013 SHA-256 b5456c1e67bec3332f18bed1f9132ae306ecf5c438cf8a3b0c1c2f579b1bc2f3.
Double-click build/t9s3/preview/runos.exe for isolated SP2 Overlay.
The tracked executable uses the owner's adjacent configuration.
Each P pushed and verified against origin/master.

| Receiver | Link | Revision | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | da71871530ff59fc9c5d09bb8a49cc8c5b795672deb562be843010b3ccfdd4c5 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | 2e90174e526bff391aae228408df227ca8632c751a6d1c7777b0313a59057cc5 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | 8cdf01567502d7f08e6de7d81c494cc5687a7dd7cb56c31a914649d105f24ff7 |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | 9cb813faf3e50baf93fbae99d2b52d7af2695a9f3a8299aceeb08aa33bac2cd1 |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | a9ec886c3ee92d93090dcdfb2004de6213ec01226bfc05df46c1b8a09379758b |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | c031aa67fdb28d3aecc60227423cdbcce38a3b1ec959d19d58b98d5cbd886c86 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | 81d880e9c4f8a393ee0fa5b66f95be569436e4965a630afd84ba072b4278bacf |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | 4ca4a6bf92daff295f189edd6a51c1144169835d17a767e51c8e6906543443a4 |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | 4fc574ad0946f12afda9e2cda650a1abbb1bec523c090ad3402c4b2fdb0c0780 |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | 0171588031cbd63573eb0eba22bef001e43600dc8f7b13a146d50bf09e6e6672 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | 7c43a40815eb9af0dcc7064f92e5506e71d3136df2235fd93adca324ee5cc452 |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | 8a5b4b97aef1deff7d62da2eb2067cfa0bbc6093bb2f6ec441488b118c52890c |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | e770de322d1b3241a8a1a4fc822e0d63c6c9b9416396dbd4247e1233ba46da43 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | e7b3cb199588491cd729c9679e785ecc083a9d34962d97de55b4183bccb047f3 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | 09b60d1922eeac69091f3430e7e0ddb39a9de913837193aff21c37f4eb7d760b |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | 735ab37aadf605bf5c1f79f68329c9c07c7e76781ade33614b62477c844f0747 |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | fced2a25b7a3b7c484145b26456273807edd264427eebd84e3599683570608e3 |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | 5c713b89142dc9ae5ff30c7f8dfa4aa287b001412d836b89959d35edba3cec28 |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | 2efeab11b5e457859c22514f88ac870c53105e66886ca59aa61ebadf1bc316fe |

## Hardware and remaining bottlenecks

Admission stays with the [queue](../states/QUEUE.md). These are
acceptance inputs, not new capabilities. No new T number here.

| Candidate and sequence | Measured question and go/no-go |
| --- | --- |
| PCI resources and DMA foundation | First inventory fixed bus-zero identifiers and IDE boot binding. Then exercise BAR probe, alignment, decode gating, relocation and resource conflicts. Publish the mapping revision on the owner thread before VP re-entry. Verify reset, alias removal, IRQ assertion and acknowledgement and DMA boundaries across RAM, ROM, MMIO and unmapped regions. Block a changed boot device or stale translation. Repeat S19 startup and DOS. |
| PCI IDE bus master | Keep the existing PIO path. Add PRD walking through checked guest physical access, direction, end marker, 64 KiB count and boundary rules. Serialize completion, status and IRQ on Machine. Quiesce or invalidate in-flight generations before reset, detach or destroy. Test transfer errors, byte identity, flush and cold persistence on disposable Direct and Overlay images. Verify actual driver selection and bus-master activity. Compare equal sectors, wall, CPU, port exits, stop and reset tails. Only 36,289 IDE exits in S2 animation. No prediction of boot speed from disk bandwidth. |
| LBA48 separate from DMA | Preserve CHS and LBA28. Validate high then low task-file writes, count, IDENTIFY and flush, last LBA28 and first extended sector, last valid sector and overrun on owned scratch media. Check firmware, controller, guest driver and image limits independently. Do not claim that this SP2 image supports large disks. |
| Driver-backed linear display | Highest measured exit leverage after the PCI prerequisite. First prove a distributable driver path and the point it takes over with the actual boot switches. Keep SeaVGABIOS, text and routed planar VGA. Map only an owned, aligned, linear BAR. Unmap and invalidate on relocation, mode change and reset. Compare CPU and DMA dirty coverage with a full frame, including stride, palette-only and cursor changes. Retain dirty state until the existing Emulator exchange accepts the frame. Verify full fallback and measure the same animation, paint, input, idle and shutdown before claiming any improvement. Report pre-driver and new-resolution work separately. |
| Timers and power platform | Measure PIT1 output, refresh completion, port 61 observations, clock debt, IRQ0 delivery and HLT wake per installed HAL. Only consider a different refresh model in a new explicit machine profile. Keep existing historical machines intact. Separate APIC and ACPI discovery, HAL binding, reset, suspend and wake tests. Do not delete the service bound or amortize an unacknowledged interrupt. |

If preparation still dominates after driver takeover, collect guest
service checkpoints and timer progress alongside native exits on the
same guest. Distinguish real service timeouts from redraw cost. No
service disabling, guest clock edits or firmware-loop shortcuts.
A bounded due-deadline operation could avoid the second Machine
observation in runos_settle. Require a measured gain over the existing
Board projection, equal public links, single-edge delivery, pending
IRQ and cancellation tests before extending that API.

## S4 Requalification after Shared handoff

Keep 303367481 as the T9 implementation boundary. Check the received
a73dfd127 binary against S3 with the same DOS warmup and five alternating
pairs and thresholds. Run a release SP2 lifecycle on the received build
including keyboard, shutdown and immutable base, plus the existing
clock and disk controls. Require identical checkpoints, no lost input,
no stuck stop and no unexplained regression. A single SP2 run cannot
rank versions. Preserve all earlier trial results. Review T9 by owner
excluding the intervening [S22 import](../../nxvm/history/M5-T600-component-quality.md#s22-softpc-refresh).

### Resumed scope and follow-up

Owner directed Windows Medium only for RunOS from P2, integration
limited to RunOS. Keep native checks, failures, releases and T review.
T601 through 2db7f0c3b changed the firmware toolchain include but no
RunOS runtime inputs or deployed hash. Recheck the App build and tests.
In the first S4 DOS comparison the keyboard and quit medians exceeded
both thresholds. Repeat qualify alone on the same verified A/B releases,
one warmup and five alternating pairs, 90 s per launch, stop on failure.
Separate pause resume and key to VGA observation, and quit to Stopped
and process exit if needed. Keep the same limits and report both blocks.

### S4 observations

Local build/t9s4, original Overlay cc0036107c38, received release
4083cef4f58cea717b3767e05d63c41aaff779168f67f4514d17552e93d665cc.
First run trace reached black 640x480, no visible progress for five
minutes. Monitor pause and quit worked, 345.595 guest vs 345.603 host
seconds. Preserve as unresolved. S3 control old reached preparation.
On a fresh clone the same received executable reached logon and safe
shutdown. retry frames 7–120 (menu to logon observation) 220.561 wall,
217.563 process s, idle frames 124–134 3.594 CPU in 19.386 wall.
Alt O, Alt S, Enter. Frames 146–188 through safe shutdown 81.465 wall,
74.359 CPU. Final active 375.508 vs 375.494 guest seconds. Exit zero.
Three instrumented boots (HLT comparison and VP sample) interleaved
with two deployed boots matched the preparation raster at 44.704–45.169 s.
No evidence to assign the black frame to the new pin or declare a fix.

S3 A vs S22 B. One warmup and five measured alternating pairs per
workload. 24/24 original launches. Graphics wall medians 2844/2844 ms,
CPU 937.50/937.50. Key to observed text 101.49/114.48 ms, quit to exit
37.87/48.54. P2 repeat 12/12, key 102.24/114.76 and quit 35.84/52.45.
Diagnostic split-run 12/12 with additional timestamps: resume to VGA
115.65/112.78, key 101.14/101.30, Stopped 16.34/17.45, remaining cleanup
23.68/24.45. First differences not stable across blocks. The observer
combines input and a 100 ms redirected frame gate. wait_for polls status
with a 1 ms sleep. Isolate both in S5 before T acceptance. No optimization
promoted in S4. See results.md, resume and stages logs under build/t9s4.

App 17/17 in 15.22 s then 17/17 in 11.71 s after toolchain change.
Default 4.3.3 rejected, selected paired CMake/CTest 4.4.1. The old
inventory comparison stopped on tool path differences. Verified identical
inventory after substituting only that executable. Rechecked both links,
pin, 19 S22 hashes and preview, no binary change. No x86 RunOS product.

## S5 Redirected control and closure

P1 admission, P2 measured App changes and preview if qualified, then
task audit and closure. Compare received 4083cef4f58c against the
candidate. Same S4 serial DOS protocol, prewarm, five measured pairs,
same regression rule. Require key to VGA at least 20% faster, no lost
controls, no stuck cleanup or median DOS idle growth above 5 percentage
points. Inspect split timings if disputed. Check native input, graphics
and SP2 Overlay startup against the S4 marker. Stop at 90 s per DOS
trial, 120 s to preparation and one diagnostic repeat per failed group.
Keep release, diagnostics and the earlier black-screen incident distinct.
RunOS Medium only, Windows. No Shared change.

P2 correction. The subject of 8d13bf0d5 mistakenly repeated S4 P1.
Its packet and changes admit S5 P1 after 4f529ae16. Keep history
immutable. Owner clarification supersedes the earlier narrow reading
of Medium. Follow the [RunOS scope](../states/QUEUE.md) for the whole
delivery, including all cached Windows builds, all units and full
release. Only integration is product-specific. S4 local tests are
intermediate evidence. Separate receiver Ps, then App preview and audit.

### S5 release and cumulative T9 audit

Scope 7f02647ab through 3498c11eb, RunOS T9 owner commits only.
S22 replaced the shared pin during handoff. T601 and Td S197 own
interleaved verification changes, including test-only configuration
at 6d2e27a34. No changes to our runtime inputs there. Used the
[ongoing-work transition](../../nxvm/proposals/m5-delivery.md)
and the owner's full Windows scope with RunOS integration only.
P3 1fde3edc6 PC, P4 d912fd3e2 MyNES, P5 47d873f7d MyRaidenII and
P6 3498c11eb RunOS. Verified the parent, reviewed trees, push and
remote per owner. No other writer's paths in these changes.

1. **Preconditions passed.** Executor readiness guards live reads.
   Only a hardware HLT supplies saved fields. Keep SDK faults and
   interrupt eligibility. Planar capture retains validated widths,
   modes and byte bounds. Session creates the transition event only
   for redirected operation. Machine state and first real service
   determine command acceptance even on late or coalesced signals.
   No added rejection tests or speculative validation.
2. **Direction passed.** No new include or link edges. Executor owns
   stopped state. Video owns plane decoding. Session subscribes to
   Emulator state through its public sink and wakes only its own
   waiter. No device logic or backend branch in App. Soft link and
   05ced949 tree IDs verified.
3. **Redundancy passed.** C and header changes +58/-29 production,
   +12 tests excluding manifest digests. One plane expansion serves
   diagnostic and snapshot. One 60 Hz capture gate replaces distinct
   console polling intervals. Transition and executor wake have opposite
   consumers, so sharing an auto-reset event would steal a signal.
4. **Complexity passed.** Lexical C on both Release sources, one plus
   branches, loops, cases, conditional and short-circuit operators.
   Changed production decisions 131 to 134, peak 21 both. Extra
   decisions cover valid halted state, full unblanked groups, event
   allocation and wait fault. Tests add byte and dot coverage plus
   interrupt return assertions. Per-function scores below.
5. **Analysis passed.** See S2–S4 for state invalidation, failed
   observations and native comparisons. Reset clears the saved halt,
   failed service faults normally. Session checks state after a timed
   wait, reports a real wait fault and destroys the event after join.
   Failed join retains process-owned resources. Strict checks x86
   525 and x64 550, zero deferred. Specialized and header gates passed.
6. **Performance passed for measured paths.** S3 reduced capture
   work and login idle CPU. S5 improved redirected key response
   117.87 to 40.15 ms. Median idle increased 1.58 points within
   the five-point limit. No claim for native input, stable NT boot
   speed or eliminated MMIO exits. Keep the S4 black screen open.
7. **Test correspondence passed.** S3 mirrored executor and Mode 12
   checks. Existing RunOS console, lifecycle and qualification cases
   already drive S5 reset, pause, resume, text and cleanup. No duplicate
   registrations. S5 full.cjs used the repository cached build workers,
   both unit suites and one RunOS selection. Plan and results matched
   715/715 x86 and 721/721 x64 (111.01/105.50 s including controller),
   RunOS 17/17 (12.98 s). Slowest V30 block transfer 34.28, Types
   layout 27.30 and console 3.08 s. No skips or failures in this set.
   S4 plan preflight and interrupted and black-screen trials retained.
   No Linux, non-RunOS integrations or x86 RunOS binary.

| Changed function | Before | After |
| --- | ---: | ---: |
| console.c runos_capture | 16 | 15 |
| session.c wait_for | 6 | 7 |
| session.c runos_session | 11 | 12 |
| session.c notify_transition | - | 1 |
| main.c interactive | 2 | 2 |
| main.c start | 21 | 21 |
| executor.c x86_core_executor_reset | 7 | 7 |
| executor.c x86_core_executor_capture_state | 5 | 6 |
| executor.c whp_complete_exit | 14 | 14 |
| executor.c x86_core_executor_run | 21 | 21 |
| video.c x86_video_ega_plane_pixel | 3 | - |
| video.c x86_video_ega_diagnostic | 19 | 18 |
| video.c x86_video_capture_ega_planar_snapshot | 18 | 21 |
| video.c x86_video_ega_plane_pixels | - | 2 |
| executor_smoke.c main | 43 | 46 |
| vga_mode12_smoke.c main | 6 | 10 |

Local build/t9s5. Same host, GCC Release, serial A/B after one warmup
pair per workload. A = S22, B = 146ff47ee8415e56404d5496c54b29592442546dcca17722ef1e01a6ca22870d.
All 24 launches passed. Same units as S3, median / minimum / maximum
(p95). Host and guest fields are elapsed checkpoints, not throughput.
Final re-link changed six bytes (PE stamp, checksum and build time).
Rechecked final 0.1.0014 via DOS storage, native input, graphics and
SP2 Overlay raster, 46.635 wall and 42.390 CPU seconds to preparation
vs 48.351/42.640 for the timing candidate. No speed inference from
these two checks. VHD digest unchanged. Local preview/runos.exe is
ready for manual testing. Firmware, INIs and media remain private.

| Metric | A | B | Median delta |
| --- | --- | --- | --- |
| prompt | 1645.81 / 1554.83 / 1689.13 | 1447.25 / 1403.04 / 1663.53 | -198.56 |
| work | 207.04 / 200.36 / 215.28 | 147.52 / 141.66 / 172.86 | -59.51 |
| pauseBusy | 17.12 / 2.00 / 20.63 | 0.90 / 0.86 / 2.78 | -16.21 |
| resume | 11.58 / 3.88 / 15.01 | 0.58 / 0.40 / 0.69 | -11.01 |
| key | 117.87 / 100.67 / 129.07 | 40.15 / 17.22 / 51.34 | -77.72 |
| pauseMasked | 14.60 / 5.64 / 24.28 | 0.71 / 0.43 / 16.38 | -13.89 |
| pauseIdle | 15.32 / 3.22 / 16.90 | 0.55 / 0.46 / 2.72 | -14.78 |
| idlePercent | 13.91 / 12.31 / 18.38 | 15.50 / 9.35 / 21.74 | 1.58 |
| reset | 42.63 / 37.85 / 50.52 | 33.18 / 31.12 / 34.85 | -9.46 |
| reboot | 470.04 / 451.38 / 478.36 | 250.64 / 233.34 / 270.23 | -219.40 |
| readback | 533.19 / 516.95 / 541.05 | 462.44 / 455.34 / 509.78 | -70.75 |
| quit | 54.61 / 24.44 / 57.09 | 27.00 / 23.84 / 34.37 | -27.60 |
| runningCPU | 99.00 / 98.90 / 101.30 | 97.20 / 91.40 / 99.30 | -1.80 |
| host | 1.17 / 1.15 / 1.18 | 0.92 / 0.90 / 0.95 | -0.25 |
| guest | 1.11 / 1.11 / 1.14 | 0.86 / 0.84 / 0.89 | -0.25 |
| paint | 383.50 / 341.77 / 403.93 | 399.59 / 368.37 / 436.52 | 16.08 |
| wall | 3656.00 / 3438.00 / 4313.00 | 3625.00 / 3266.00 / 4484.00 | -31.00 |
| cpu | 921.88 / 875.00 / 1015.63 | 984.38 / 937.50 / 1046.88 | 62.50 |

| Receiver | Backend | Version | SHA-256 |
| --- | --- | --- | --- |
| assets/my5160/my5160_0_5_0600_x64.exe | software | 0.5.0600 | b1d5e0bc9574c9a0de99ccad8702bb7bc8bdca3e608c99e6cd09416fde069268 |
| assets/my5170/my5170_0_5_0600_x64.exe | software | 0.5.0600 | 4fed39a67a585c1e6a1ce69265758eba6e174f2ccf0653bb1e0711cf3c7ad444 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x64.exe | software | 0.5.0600 | b9f506fdbc2fc9e2f061a6c47a4af906daf618c280c90887311edcf7aaa013b4 |
| assets/nxvm/nxvm_0_5_0600_whp.exe | WHP | 0.5.0600 | 2f57f35cc27b684e121bb6cf393a42cf2e18b97fa35e03ecdfe00775eaa0694f |
| assets/nxvm/nxvm_0_5_0600_x64.exe | software | 0.5.0600 | 4d2e476f7d9cb20a2d4f8a3602049946f6f2235a3afbf98c1fa699a15b14dd17 |
| assets/mypc110/mypc110_whp.exe | WHP | 0.5.0600 | 8c7c3cd6878f7dcbff944ac5c43324cf4ec06afa5fab9631375d5082c43aa466 |
| assets/mypc110/mypc110_x64.exe | software | 0.5.0600 | 4ffd29735ea815a5fb7144ba257e28246d4b87cdd85d7608ec877cdb2aac003f |
| assets/myob300/myob300_0_5_0600_whp.exe | WHP | 0.5.0600 | fa393736b5e3f507edf1f9a847a3023778d514d7a248e73967cb7291be5a8bc6 |
| assets/myob300/myob300_0_5_0600_x64.exe | software | 0.5.0600 | 3e8eabd2947a990e67c4a7b35c0e97b3cd155b3d924498aa4150eccf481ee626 |
| assets/mynes/mynes_0_0_0044_x64.exe | software | 0.0.0044 | 9e6e8d0f14c1c12a5e174f646147a797c38064d773bcf386b271c78b14ecf6e1 |
| assets/myraidenii/myraidenii_0_0_0007_x64.exe | software | 0.0.0007 | d3b9d5118b2d0302702311c2603aadce31335d52ea38489f0bb15f8f976993ce |
| assets/my5160/my5160_0_5_0600_x86.exe | software | 0.5.0600 | cf9a8ee3e88fc5c7aa5ef92deeefcfbbf63363f659048006dd838b7be581a6a1 |
| assets/my5170/my5170_0_5_0600_x86.exe | software | 0.5.0600 | d00cdc16a201b85e79efac8b1bfd27c4645462e735366fd78916c45599ec76a7 |
| assets/mydeskpro386/mydeskpro386_0_5_0600_x86.exe | software | 0.5.0600 | bbb651db7a0923b56e0a3a972d9ff06f2bbbaf5463ccb7e0fbca17816c9ba788 |
| assets/nxvm/nxvm_0_5_0600_x86.exe | software | 0.5.0600 | 2cd8421566ae550b4f8fbe5d86a07ccde9d0bcefd509d6567df61db4f7165f31 |
| assets/mypc110/mypc110_x86.exe | software | 0.5.0600 | 16c983d44e97631f122373db2c58aaae1f0804673204a4e122a2c47a8899d622 |
| assets/myob300/myob300_0_5_0600_x86.exe | software | 0.5.0600 | 146338944c7224c9acc0a036fc92f1535c9f20208003bfcd13d6ac643d5cdcce |
| assets/mynes/mynes_0_0_0044_x86.exe | software | 0.0.0044 | 584f04011b4b6d15a63292df15dc40779e81d7489a2eaf54572a5be561113f8b |
| assets/myraidenii/myraidenii_0_0_0007_x86.exe | software | 0.0.0007 | 492cb4010e60323a7279f7f678f0571444aa837f4d5a534e13bb856851239b78 |
| assets/runos/runos.exe | WHP | 0.1.0014 | 961586436759056919eb7cc180ac3f76d571296822e17f905fe441515e3f5a26 |
