# Single-VP performance gaps by return on effort

In the [M2 queue](../states/QUEUE.md), after the [VM comparison](../history/M2-T47-comparison-proposal.md)
and before [combined acceptance](m2-acceptance.md). Admitted as [T48 S1](../states/CURRENT.md#m2-t48-s1-single-vp-cost-attribution). Keep one VP. Improve useful guest work per host CPU second
and the time from runnable guest work to a visible result.

## T48 comparison contract

Close demonstrated deficits while preserving faster paths. Report
each platform, guest and workload separately. For equivalent work
target throughput at least equal to the reference and latency no
higher. Retain the absolute targets below as independent checks.
Flag single observations for attribution before claiming a sustained
difference. Do not credit unsupported boot paths, differing device
semantics or different rendering modes as wins. Preserve the fastest
verified RunOS results with matched inputs and flag regressions.

## T47 measurement handoff

Use the [comparison ledger](../history/M2-T47-comparison.md)
and released adapter change. Preserve the 100-echo and 4 MiB
tests and inspect receive readiness before changing polling.
Reconcile both lower Vista TCP samples and the Windows 2000 TCP
sample with the release and diagnostic timelines. Keep the four
latency gains and XP receive recovery as regression checks.
After [idle attribution](../history/M2-T48-performance.md#decision), move storage ahead of motion and lifecycle. Priority within S3:

1. NT6 temporary disk writes and reads. Separate command size,
   kick to grant, PRD authorization, backend copies, IRQ and next
   submission. Keep the intervening VP slice required by Setup.
   Match controller and backing before claiming an implementation gap.
2. XP PCscsi optical work. Compare service and interrupt counts per
   MiB with the host device wait. Avoid assuming the NT6 LSI transfer
   model applies. Keep PCscsi boot and hotplug intact.
3. Legacy mode 13h scalar aperture reads and 3DA. Profile WHP callbacks
   and VGA latch/blank behavior. Prove mask, bank, alias, latch and
   transition semantics before considering any direct aperture.
4. Recheck warm-up and long-tail effects separately from bare integer
   throughput. Preserve incomplete reference rows as missing. Neither
   first-boot Plug and Play nor standard VGA performance establishes
   the relative speed of accelerated NT6 desktops.

## Admission and ranking

Import the [T45 ledger](../history/M2-T45-single-vp.md#s1-measurement-ledger),
[nested fault results](m2-whp-nested-faults.md) and comparison by guest,
build, driver, workload and timing boundary. Carry forward matches and
retire solved rows with their evidence. Recheck only missing or changed
inputs. Carry [T45 residual risks](../states/TODO.md#t45-residual-risks)
into the relevant workload and preserve every failure record.

Rank expected user impact by frequency, affected guests, measured delay
or CPU cost and confidence in a fix. Discount engineering cost and risk
to timing or compatibility. The order below is provisional. S1 can promote
a measured common bottleneck ahead of a local fix. Record the evidence
and reason for changes. Avoid counting the same wait in multiple stages.

| Order | Candidate stage | Return and effort | Decision and deliverable |
| --- | --- | --- | --- |
| S1 | Establish comparable costs | High, low effort using prior results | Identify the largest recoverable losses. Fill only missing native WHP ratios. Separate pure VP, exit and re-entry, software continuation, HLT and host scheduling. |
| S2 | Idle, PM timer and wakeups | High, medium effort, continuous cost | Separate guest background CPU, PM reads, deadlines, cancellations and actual wake work. Remove redundant host work without suppressing reads, IRQs or DMA visibility. |
| S3 | Storage and remaining CPU, memory and I/O costs | Conditional, potentially high effort | Act on S1 deficits in paging, PIO, MMIO, DMA or execution decisions. Compare useful work per operation. Keep any prior gains in storage, optical and network workloads. Skip changes without attributable cost. |
| S4 | Runnable threads and long frames | High, medium to high effort, both desktops | Align app readiness, guest dispatch, VP runtime, DWM, first submission, Flip and visible change. Separate Vista stalls from sampling loss. Fix demonstrated scheduling delays and recheck input. |
| S5 | Resize and input | High, medium effort, directly visible | Split host geometry, notification, RunGuest, mode set, DWM and complete redraw. Address the longest stage first. Verify keyboard and pointer separately through visible paint. |
| S6 | Startup, reset and shutdown | Medium to high, guest dependent | Trace Vista shutdown and slow starts to service, device or host waits. Reconcile the T45 intermittent WHP startup, reset and timeout samples. Preserve normal shutdown and check reset and restart on all four systems. |
| S7 | Clock accuracy and recovery | Focused verification, high risk of speculative changes | Establish absolute drift across cold starts, load, idle and pause. Verify RTC, PIT, PM, PIC and APIC delivery. Correct only proven defects. Escalate correctness failures immediately. |
| S8 | Joint qualification | Reuse prior evidence | Reconcile every row, qualify changed paths together and hand results to combined acceptance. |

## Starting evidence and targets

Figures below are historical Win7 SP1 / Vista SP2 pairs in that order.
Separate installed 1.18 visible measurements from instrumented scans.
Refresh the ledger at admission. No historical build reruns.

| Metric and stage | Evidence at planning | Target |
| --- | --- | --- |
| S1, S3 compute and memory | Comparable ratios still missing in T45 | Integer at least 98% of minimal WHP. Sequential, random and paged RAM each at least 95% with equal checked work. QEMU and VirtualBox remain separate references. |
| S2 idle | [S6 P3](../history/M2-T45-single-vp.md#s6-p3-desktop-wake-work-and-disposition) diagnostic 5.76 / 24.84% of one core, 21 / 204814 PM exits in the inner samples | At most 2% per profile at settled login and desktop. Report background activity, CPU per wake and unchanged frame submissions after settling, target zero. |
| S4 motion | [S8 P8](../history/M2-T45-single-vp.md#s8-p8-installed-graphics-pair) 57.40 / 56.47 visible changes per second despite 1:1 DWM cadence | Aim for 60 distinct paints/s. At least 59.5 visible changes/s under overlapping motion at 60 Hz. |
| S4 interval tails | P8 p95 19.165 / 31.693 ms, p99 33.886 / 34.341 ms, worst 65.633 / 216.673 ms | p95 at most 18 ms, p99 at most 22 ms. Below 0.1% above 33.3 ms and zero steady gaps above 50 ms. Report worst burst and sampler gaps. |
| S4 submission | [P24](../history/M2-T45-single-vp.md#s8-p24-long-scans-and-guest-position-delivery) first submit to Flip p50 7.324 / 6.996 ms, p95 9.917 / 9.002 ms | Preserve p50 at most 10 ms and p95 at most 13 ms. Account for waits before submission separately. |
| S4, S5 input and redraw | [P26](../history/M2-T45-single-vp.md#s8-p26-periodic-requests-at-the-display-boundary) key p95 35.473 / 36.425 ms. P8 four-corner redraw p95 275.667 / 939.922 ms | Visible input p95 at most 30 ms per device. Complete redraw p95 at most 200 ms. Preserve every successful maximize and restore and check interior pixels. |
| S7 time and control | Local QPC vs QPF error up to 0.035% in one series. Shared TSC and an older outlier leave absolute accuracy open | Absolute QPC error at most 0.1% against host monotonic elapsed time. Pause and resume p95 each at most 20 ms. Preserve time continuity, interrupt pairing and recovery. |

For S6 use [S8 P3](../history/M2-T45-single-vp.md#s8-p3-published-lifecycle-observations)
as context only. Launch to interactive Start and settled X to exit in
seconds were Windows 2000 SP2 18.001 / 0.501, XP SP3 8.895 / 5.079,
Vista SP2 18.115 / 25.709 and Win7 SP1 14.875 / 3.507. These predate
the installed NT6 driver update. Keep the owner-accepted Windows 2000
early exit out of remediation and speed claims. Use one NAT adapter
without optical media. Preserve the separate T12 login boundaries in the
[performance matrix](../design/PERFORMANCE.md). Report interactive Start
separately from taskbar detection. Require no unexplained regression.

## Verification and handoff

Use the [T45 targets](m2-single-vp-performance.md#targets-and-closure)
and [media policy](../etc/operations/policy/source-policy.md#local-test-disks).
Keep host DPI, real client dimensions, visible area and guest mode in
each record. P8 used 664 by 521 and maximized to 1280 by 649. Use
hardware Glass on the two serviced NT6 systems. Keep M1 compatibility.
No forced native 1080p, guest policy changes, dual VP or frozen direct
presentation work. Preserve real clocks, guest waits and Fence ordering.

For each stage record baseline, hypothesis, affected path, benefit, cost,
uncertainty and retain or reject decision. Keep failed trials including
[P27](../history/M2-T45-single-vp.md#s8-p27-display-first-wake-trial)
out of the retained build. Predeclare sample windows and regression limits.
Separate diagnostic work from release measurements. Run one affected
qualification after code completion. Check sustained memory and handles,
recovery, the eight review gates and deployed identities. Report every
target as met, missed or unmeasured with evidence, cause or remaining
uncertainty and receiving owner. Block unexplained regressions and
missing mandatory proof. Carry the ledger to combined acceptance.
