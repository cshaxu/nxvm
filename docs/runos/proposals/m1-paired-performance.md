# Paired Windows performance

### M1 T28 S1 paired NT5 performance

Identifier Mode: New. Owner authorized after T27 closed at c060f2178b.
Use the [performance plan](../design/PERFORMANCE.md) and RunOS guide,
current queue, roadmap, goal, architecture, UI, coding, source policy,
performance gates and shared execution, contributing and documentation rules.
One integrated S for the same two installed guests and release, with
evidence review, private Machine changes, tests, release and measurement.
P1 admission, P2 measured path delivery and preview, P3 audit and disposition.
Retain all timing and device contracts. No new driver, HAL, service change,
benchmark control build or guest edits. Stop on corruption, unexplained
regression, missing proof or free space below 275 GiB. RunOS owns
build/current/runos/t28/slot-0, serial Overlay only, 96 MiB scratch cap,
120 s without progress. Retire after child exit. Require scoped Windows
Large, both guest menus and power off, seven checks and actual remote.

## Measurement

Owner directs reuse of T23 through T27 and T612. No control group, warmup
build or old binary rerun. Separate T25 S28 matched dwell, T27 whole
shutdown and T24 responses. Inspect VP, PAE, APIC, interrupt deadlines,
VHD, input and scanout. Prefer actual reductions in calls or bytes.
Do not infer guest speed from host-only work. Report changed conditions.

One installed XP and SP2 release run per 8 and 30 second dwell from
menu dismissal, animation and normal services. QPC wall, process CPU,
visual taskbar and Start, confirmed shutdown to exit, host load and
disk hash. Independent interaction run per guest, aim for 20 menu
open/close and pointer events each, 10 pause/resume cycles and 5
viewport actions, nearest-rank p50/p95/max and limited tails. Measure
idle over at least 10 s. Track handles and resident usage over 60 s,
10 s intervals, flag growth over 8 handles or 16 MiB at equal geometry
and clock drift over 1 percent. Check scanout changes and duplicates.
Flag over 10 percent and 250 ms boot or shutdown regression, load
above 25 percent or lost focus. Keep failures. Retry only an invalid or
failed observation after diagnosis, up to two attempts per issue.
Separate instrumentation, missing reference and challenge misses.
No fresh native WHP or QEMU comparison under the owner constraint.

Closed in [T28](../history/M1-T28-performance.md). After P2 the owner allowed one prior release pass on both current disks to investigate historical differences.
