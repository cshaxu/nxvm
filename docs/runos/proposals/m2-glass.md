# Aero Glass, GPU performance and recovery

T44 follows [desktop rendering](m2-composition.md) on the [T41 adapter](m2-wddm.md). Require hardware-backed Glass separately on
Windows 7 Ultimate SP1 x86 and Vista Ultimate SP2 x86. RTM results are historical only.
Do not extrapolate across drivers, service packs or editions.

## Execution sequence

1. S1 reuse [T43 evidence](../history/M2-T43-composition.md#s4-disposition)
   where inputs match. Trace frame time across guest submission,
   host shader execution, transfers, synchronization and presentation.
   Report WinSAT separately from distinct desktop paints.
2. S2 optimize measured renderer and transfer costs while preserving
   pixel correctness and the single negotiated WDDM protocol.
3. S3 address resize, input and lifecycle stalls, including the
   [T41 timing debt](#t41-follow-up). Test device loss and recovery.
4. S4 retain GPU contents across draws. Track allocation lifetimes,
   aliases, guest CPU writes and locks, DMA and resource recreation.
   Measure avoided uploads separately from comparisons and view reuse.
5. S5 remove unconditional task readbacks. Synchronize dirty colour
   and depth on actual visibility boundaries. Preserve blending, scanout,
   queries and recovery. Count every remaining readback by cause and size.
6. S6 submit multiple jobs before earlier completion. Require measured
   in-flight depth above one and ordered asynchronous fences. Exercise
   dependencies, preemption, reset, destruction and faults. Never signal
   completion before the relevant work and visibility obligations finish.
   S4 through S6 each require actual Vista SP2 and Windows 7 SP1 Glass
   evidence for residency, transfers, queue depth, waits, distinct visible
   changes, interval tails, interaction, pixel correctness and recovery.
7. S7 suspend guest USB serial enumeration until real host data transfer
   is implemented and verified. Retain OHCI, optical hotplug and native
   COM/LPT. Verify present devices separately from historical bindings.
8. S8 qualify both guests on the host GPU. Use one measurement set
   per guest, host and final driver combination for all gates below.
   Reuse verified results at [combined acceptance](m2-acceptance.md).
   Repeat only invalidated checks. Missing hardware composition on
   either guest blocks closure. Limit claims to tested adapters.
9. S9 correlate missed refreshes with application moves, DWM, DMA,
   GPU completion, Machine collection, IRQ and ACK, flip, retrace,
   scanout and KVM presentation. Distinguish host sampling loss and
   the first missed deadline. Retain one queued flip until deeper
   ownership, ordering, latency and recovery are proven.
10. S10 isolate Vista filter, queue, wake and compositor costs. Keep
    RTM and SP2 separate. Preserve the Windows 7 hardware path.
11. S11 measure native 1920 by 1080 on both guests. Report uploads,
    target seeds, colour and depth readback per visible change, GPU
    duration and concurrent work. Revisit S4-S6 across groups with
    CPU, DMA, alias, lock and reset tests. Evaluate direct presentation
    and shader translation against measured cost.
12. S12 separate idle guest VP runtime and waits from host threads,
    GPU polling, unchanged comparisons, interrupts and device timers.
    Retain real sidebar changes, wakeups and input responsiveness.
13. S13 measure and reduce key and settled resize p95 to 30 and 200 ms
    respectively. Require full repaint, restore and error recovery.
14. S14 align guest QPC and frequency, multimedia and tick clocks,
    DWM retrace, Machine deadlines and partition time to the same host
    QPC endpoints. Identify the HAL source and separate calibration,
    drift, waits and pause/resume. Preserve device frequencies.
15. S15 classify every unchanged interval from real application motion
    through composition, submission, completion, IRQ, flip, scan and
    paint. Separate missing demand, coalescing, deadline misses, clipping
    and sampling alias. Include fully visible native 1080p and p95/p99.
16. S16 classify wake and cancellation sources, HLT, timers, GPU and
    input against VP and thread CPU. Attribute Vista PM reads and cost
    per wake. Preserve CPU and DMA visibility and real idle changes.
    An unreproduced high CPU sample alone cannot establish a fix.
17. S17 integrate the S8 host matrix and all gates below on the release.
    Use one final qualification per combination. Keep absent hardware
    and missing guest evidence open. Do not count repeats as motion.
18. S18 align VP scheduling and boot calibration with the host clock.
    Separate the delay before a move from work inside it. Verify QPC
    rate error within 0.1 percent without changing clock frequencies.
19. S19 trace real content through DWM, ordered GPU work, flip, retrace,
    scanout and presentation. Distinguish coalescing and sample aliasing.
20. S20 measure input through visible response, p95/p99 at most 30/50 ms.
    Keep the 200 ms full redraw target and separate cold transitions.
21. S21 remove redundant idle work. Attribute VP runtime, cancellations,
    host threads, timers and PM reads. Target at most 2 percent of a core.
22. S22 trace allocation identity and lifetime through command, pass,
    DMA, fence and flip. Distinguish authoritative guest or GPU content
    from synchronized copies. Prove invalidation for aliases, CPU/DMA
    access, locks, eviction, paging, reset, destruction and reuse.
23. S23 bind retained GPU outputs as later inputs where ownership permits.
    Count upload, seed and comparison bytes per resource generation.
24. S24 synchronize at visibility boundaries. Record reason and region
    for every readback. Preserve required visibility before completion.
25. S25 submit ordered GPU dependencies without redundant CPU waits.
    Demonstrate multiple outstanding submissions, ordered fences, bounded
    age, preemption, cancellation, fault handling and recovery.
26. S26 present eligible textures directly on the host GPU. Preserve
    VGA, RunVBE, direct stores, capture, resize, fullscreen and fallback.
    Owner deferred the frozen interface change during S21. Keep direct
    presentation open. No private window, alternate presenter or bypass.
    Require explicit authorization before changing frozen components.
    Target zero avoidable uploads, intermediate readbacks, CPU copies,
    waits and repeated static image transfers. Disclose exceptions.
27. S27 measure GPU execution, staging and scheduling for both native
    1080p overlapping desktops. Use delayed timestamp and disjoint
    results without extra flushes or blocking. Separate GPU intervals,
    host thread cost and actual engine activity. Reduce proven redundant
    transfers and synchronization without weakening resource visibility.
28. S28 isolate entry, persistence and exit of half-rate composition.
    Join application and DWM timing with driver, VP, DMA, completion,
    IRQ, flip, scan and visible changes. Test both guests and preserve
    real refresh, ordering, clocks and workload. For each overlapping
    desktop target 8 to 10 ms or less at the median and at most 13 ms
    at p95 from first board submission to flip request. Check actual
    latch deadlines separately, including intervals with one and two
    refresh acknowledgements. These limits supplement the visible
    cadence and latency gates.
29. S29 one joint release after implementation. Test fully visible native
    1920 by 1080 Glass at 60 Hz on both guests. Include dragging, scrolling,
    Start, maximize and restore, Flip 3D, single and overlapping windows,
    multi-window animation and idle. Report actual bytes, reuse, outstanding
    work and waiting per flip. During sustained motion
    target at least 59.5 distinct updates/s, p95/p99 at most 18/22 ms,
    fewer than 0.1 percent over 33.3 ms and none over 50 ms in steady
    state. Report bursts, worst gaps, queue age and measurement limits.
    Verify recovery on Vista SP2 and Windows 7 SP1.

## Delivery boundary

The owner approved separating [single-VP work](m2-single-vp-performance.md)
after S28. T44 requires completed graphics architecture, verified pixels,
hardware coverage, recovery and release measurements. Record every miss
with attribution and an owner. General single-VP timing misses alone
can pass to T45 for correction and then to [combined acceptance](m2-acceptance.md).
Never count those misses as passes. Keep graphics defects in T44.
Direct presentation through frozen components remains deferred.

## Desktop and timing gates

1. Record edition, desktop theme, DWM and actual GPU identity, DDI,
   format, shader caps, memory residency and assessment result.
   No score override or policy edits to force effects.
2. Exercise composition transitions, transparent overlapping windows,
   live thumbnails, task switching, resize and fullscreen return.
   Require composition query, transition messages when changed,
   real GPU activity and visible effects together. Basic and Classic
   are separate outcomes. Preserve screenshots with timings.
3. Repeat recovery through mode changes, device loss, rollback, login
   and shutdown. Verify cursor, no stale frames and bounded resources.
4. On each guest use host QPC at 60 Hz for 60 seconds of moving windows
   and 60 seconds idle. Target 60 distinct frames/s during motion and
   zero unchanged idle submissions. Measure 20 input events and 20
   settled resizes, targeting p95 at most 30 and 200 ms respectively
   under the [performance rules](../design/PERFORMANCE.md).
   Measure actual distinct paints, idle submissions, CPU/GPU, tails,
   input, boot and exit. Explain all regressions. Keep failed samples.

## Renderer and host coverage

Use the first real render trace and the same adapter and command
queue throughout. Preserve Basic, Classic and NT5 fallback.
Keep guest isolation, negative tests and the portable backend.
Do not infer game compatibility from one scene.

1. Freeze a reviewed protocol revision. Specify supported formats,
   operation bounds, resource budgets, queue ordering and reset.
2. Recheck the [runtime](m2-9ex.md) and [composition](m2-composition.md) implementations of the measured D3D9/9Ex state and shader subset, textures,
   vertex/index buffers, depth, blending, copies, locks and readback.
   Declare unsupported features accurately. Test against known pixels.
3. Optimize GPU-resident work, batching, dirty transfer, synchronization
   and device loss. Keep host API types behind the Windows renderer.
4. Verify actual hardware on the available host GPU. Identify adapter and
   feature level, measure GPU and CPU, bandwidth, submission sizes,
   stalls, p50/p95/p99 frame time and input. Reject WARP and reference
   paths as accelerated results. Record cross-adapter compatibility as unverified until measured.

## T41 follow-up

Use the [accepted first WDDM results](../history/M2-T41-wddm.md#s9-integrated-results).
Distinguish Vista early X, taskbar plus 20 seconds and long-settled
exit. Correlate service and device activity with pre-submit waits,
IRQ delivery and S5. Preserve the slow samples. Identify the extra
cold boot work independently of the USB wizard. For the resize samples above, measure from settled viewport request
to complete repaint.
Record stale frames, GPU activity, CPU, exits, interrupts, bytes and
distinct 60 Hz output. A Start icon alone cannot qualify repaint.
