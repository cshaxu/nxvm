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
