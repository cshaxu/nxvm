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
