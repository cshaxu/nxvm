# T594 S112 Early DeskPro firmware, standard speed

[Checkpoint and cycle data](t594-s112-firmware.json) extend the
[S110 phase audit](t594-s110-phases.md). No change to product code or
release. This experiment covers the first 6,291,456 CPU refresh calls,
not the full interval to the visible memory counter or DOS.

## Method

Use the integration session entry with the DeskPro binding, generated
firmware, identical private INI and hashed disposable media from S106.
Check the active speed through x86_nxvm_machine_get_speed before start.
No UI or frame sink. Standard Machine driver, GCC -O3, no LTO, rebuild
cpu_instructions.c and memory.c without profile feedback. Reuse the
remaining non-profiled libraries from the Release graphs. Run hidden on
logical CPU 6 for x86 and 2 for x64, concurrent widths, serial arms.

Record just before CPU refresh every 262144 calls. Path rows contain
refresh count, linear PC, elapsed guest ticks, PIT register writes,
channel zero latch commands, advance calls and nonzero advances. Count
both timers. Use QueryThreadCycleTime excluding checkpoint printing.
Terminate only the disposable process at the last checkpoint. The
separate 16-interval x86 pilot is excluded from all timing results.

All 30 complete runs agreed at all 25 checkpoints. Final PC C3B64,
42,678,551 ticks, 151,372 writes, 151,331 latches. There were 21,065,760
calls across the two timers, not that many scheduler slices. Firmware
observations are execution locations only. No ROM content is recorded.

## Cycles

Mean change in Machine thread cycles, two runs per arm, opposite
width orders and reverse pairs. Negative means fewer cycles. Quiet
covers intervals 2 through 9 inclusive, after initialization with no
additional PIT writes. Dense covers intervals 12 through 24 in video
firmware. Total includes all intervals.

| Comparison | Width | Quiet | Dense | Total |
| --- | --- | ---: | ---: | ---: |
| Separate PIT objects | x86 | -2.54% | -0.59% | -1.15% |
| Same executable | x86 | -0.03% | -1.78% | -1.45% |
| Wait lookup prototype | x86 | +2.59% | -0.45% | +0.01% |
| Separate PIT objects | x64 | -9.27% | -1.32% | -3.37% |
| Same executable | x64 | +5.01% | +5.18% | +5.52% |
| Wait lookup prototype | x64 | -0.45% | -1.10% | -0.72% |

Real A/B link the PIT from b518a2c46 and 10b31a9f0 respectively.
Control uses C.exe in both arms. A clears the projection and output
deadline on read-back or count latch, B retains them. The x64 control
moves about as much without writes as with them. No reliable isolation
of a latch penalty. The early x86 slowdown observed on the full release
did not reproduce in this prefix. Different host scheduling, code layout,
build flags, presentation and later firmware remain open variables.

## Measured opportunity

Separate counters cover publication origins (0 to 7), ticks by origin
(8 to 15), deadline selections including observations, conservative
splits and shorter deadlines (16 to 18), eight execution publication
sites in source order (19 to 26), memory and port wait lookups, slots
visited, matches and page tags (27 to 31). Direct debug advance sites
were unused. Both widths agree. Of 10,532,880 slices, 3,834,619 were
individual external wait publications and 406,805 extra slices came
from shorter deadlines. No conservative split. Keep READY, refresh,
hold, stop and single-step observability when investigating waits.

4,186,997 memory and 457,906 port lookups visited 32,499,190 slots
for 20,049 matches. A shadow pass checked each lookup against the
inclusive envelope of all enabled windows in its address space.
It excluded 4,170,613 memory and 454,236 port lookups without losing
any match. Only 125,247 slot visits remain (99.61% fewer). The seven
slot limit remains constant. Worst case still scans in original order.
The bounds row records those exclusions, retained visits, matches
and 1,907,285 page classifications.

P and Q both initialize two pairs of private 32-bit endpoints in
Machine construction, adding 16 bytes of data. P uses the old lookup,
Q skips the scan outside these ranges. Empty ranges use UINT32_MAX
and zero. An active window must already pass contract validation.
Q also replaces division by page size with an aligned address tag.
Only equality is consumed, and nonzero validated sizes are powers of
two. The shadow check matched aligned quotient times page size.
No timing grades or hardware waits change. No measurable whole-machine
claim follows from instruction counts.

## Decision

Select both reductions for S113 under the owner's incremental rule.
Fold range construction into the existing provider admission scan.
Test holes, disabled and overlapping windows, space separation, both
inclusive endpoints, page crossings and original configuration order.
Keep the unmodified CPU and scheduler control. Do not skip a single
wait tick merely because most waits appear in pairs. Investigate the
cost inside each slice separately. No claim of fixing S109 screen input.
