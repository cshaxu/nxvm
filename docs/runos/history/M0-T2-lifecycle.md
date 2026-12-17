# M0 T2 Execution and lifecycle

[Proposal](M0-T2-lifecycle-proposal.md). Baseline 9a8a82da4.

| Stage | Required proof | Status |
| --- | --- | --- |
| S1 | Busy execution, masked HLT, IRQ and NMI | Accepted e53d0c024 |
| S2 | Emulator control, idle wait, elapsed time publication and pause | Accepted b5a1a12a4 |
| S3 | Drift, idle CPU, control tails, reset and stale wake checks | Accepted e12ae115a |

## S1 hardware service

1. Real budget, pre-entry stop latch, masked re-entry and guest effects.
   No assumption of a strict 1 ms timer. First 1 ms request returned
   11.8312 ms service. Concurrent cancellation belongs to later work.
2. A owns wake tests, B busy checks, C independently decoded actual
   guest code. Main combined the runner and profile without private imports.
3. One profile and one mapping implementation. Source, headers, tests
   and build +205/-14 net +191 for two scenarios and shared setup.
4. Manual CC runos_probe 5 to 4, mapping 2. Main unchanged. Test
   runner and helpers straight-line except sample loop and comparisons.
5. Release strict checks with assertions enabled. Exact HLT PCs
   100C/100C/100E/100F, masked retry zero ticks, NMI then IRQ once.
6. One warmup plus seven correct 67108864-add runs. Median wall 71.206 ms
   (68.1937 to 77.8438), CPU 62.5 ms and service 44.3486 ms.
   Timed call includes first VP entry after reset. Gap is not a device
   drift measurement. Raw wall QPC, process CPU and ns service below.

    busy slice ticks=11831200
    busy qpc_hz=10000000 iterations=67108864 warmup_index=0
    busy sample=0 wall_qpc=745418 cpu_100ns=625000 ticks=47495900 value=1C000000
    busy sample=1 wall_qpc=690634 cpu_100ns=625000 ticks=39697300 value=1C000000
    busy sample=2 wall_qpc=692904 cpu_100ns=625000 ticks=44348600 value=1C000000
    busy sample=3 wall_qpc=681937 cpu_100ns=625000 ticks=43221100 value=1C000000
    busy sample=4 wall_qpc=758304 cpu_100ns=625000 ticks=46865500 value=1C000000
    busy sample=5 wall_qpc=712060 cpu_100ns=781250 ticks=44433000 value=1C000000
    busy sample=6 wall_qpc=778438 cpu_100ns=625000 ticks=46282000 value=1C000000
    busy sample=7 wall_qpc=746426 cpu_100ns=781250 ticks=43849400 value=1C000000

7. Large RunOS x64 Release 10/10 in 6.69 s including one serial service
   case in 1.75 s. No conflict, retry or skipped case. App-only graph.
   No x86 target, media, shared code or release change.

## S2 Emulator pilot

1. Only real control, wait and timing outcomes. No fake frames or input
   devices. Test-only headless composition, not a shipping Board.
2. One Emulator executor runs Core. The stop edge and auto-reset event
   cross threads. The core publishes time to a 10 ms test attachment.
   Host QPC spans exclude pause and target absolute guest time. At most
   eight overdue beats per pass. Waits capped at 10 ms for control.
3. A wrote the driver, B heartbeat. C identified a shadow elapsed field
   removed at integration. One CPU sampler and one test registration helper.
   C, headers and build +348/-20 net +328 for control and its test.
4. Driver run CC 9, remaining callbacks 1. Heartbeat sample 3, enable 6,
   settle 8, wait 3, deadline 1, advance 2 and next beat 1. Test control
   uses direct assertions. No added decisions in existing busy probe.
5. Strict GCC Release with test assertions enabled. Initial control pass
   strengthened to require exact beat count and no lead at stop. Fixed
   missing Types include found when sharing the CPU sampler.
6. At 10 MHz QPC, halted guest paused at 720000000 ns and stopped at
   940000000 ns over 9436207 active counts. Busy paused at 716493400 and
   stopped at 923220900 over 9233864 counts. Both unchanged across 100 ms
   pause. CPU over a 500 ms interval after 200 ms settling was below
   accounting resolution for idle vs 484.375 ms busy. Single exploratory
   pair. Repeated controls and tails belong to S3.
7. Large x64 RunOS 11/11 in 7.81 s. Two changed cases 2/2 in 5.53 s
   after sampler and assertion changes. No other inputs changed. No x86
   variant or Shared changes. No conflicting writers.

## S3 control and cumulative T2 review

Cold reset during execution advances the Emulator generation and parks
the new generation paused. Resume, pause and stop complete in order.
After stop the recreated VP reports FFF2 halted or FFF1 in the busy loop.
This allows the first slice before reset pause. A control caller must wait
for reset completion before issuing another command. Concurrent stop
during reset remains unqualified. No frozen component was changed.

1. No speculative guards. Assertions check public outcomes and timing.
2. One executor owns Core, one heartbeat publishes through the attachment
   and one control caller serializes Emulator requests. Driver integration
   remains headless in the test executable. The CLI still checks ROM only.
3. Shared profile, mapping and test registration, no parallel CPU.
   git diff --numstat 9a8a82da4 for app-runos excluding README gives
   +558/-13 net +545 for service and control fixtures and driver.
4. Manual source decisions including short circuits. Main stays 10.
   Probe 5 to 4 plus mapping 2. Driver run 9, other callbacks 1.
   Clock sample 3, set 6, settle 8, wait 3, advance 2, other functions 1.
   Test functions are straight-line except halt counters, clock checks,
   input selection and bounded waits. No production decision added in S3.
5. Strict Release with assertions enabled. Independent review traced reset,
   stop and pause. Final CPU check added after the last measured transition.
6. [Samples](../etc/t2-control.csv) from runos-control-check --qualify.
   One warmup pair, 20 alternating pairs, exclusive on one Windows x64
   host. QPC requests through observed state include polling delay.
   Median/p95/max ms below, nearest-rank p95. CPU uses process time over
   measured windows of at least 300 ms. No comparison to another product.

| Guest | Reset | Pause | Resume | Stop | Final lag |
| --- | --- | --- | --- | --- | --- |
| Halt | 48.03/51.53/61.77 | 16.49/30.92/36.96 | 15.55/16.72/16.88 | 1.55/15.95/15.98 | 5.43/8.72/9.94 |
| Busy | 61.84/68.79/81.98 | 15.20/16.48/16.82 | 3.34/16.38/16.96 | 7.34/15.84/16.15 | 0.38/0.61/1.23 |

   Median CPU below accounting resolution idle vs 96.1% of one CPU busy.
   Idle maximum 5.04% or less. All samples within 1 s pause and stop,
   50 ms final lag and median idle below 10%. Short synthetic scenarios
   do not qualify long-term clock stability or guest OS behavior.
7. Combined S and T Large x64 11/11 in 7.00 s. Only the changed control
   case repeated after adding final EIP and halt assertions, passed.
   Earlier measured code and inputs unchanged. One functional pair and
   one arithmetic recurrence by default. No x86 variant or new release.

S3 and T2 accepted at e12ae115a. Headless controls qualified. Serialize requests through reset completion.
