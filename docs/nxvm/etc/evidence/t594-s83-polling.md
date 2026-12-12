# T594 S83 - Polling and retirement attribution

NXVM M5, baseline fd3a4b1af. [Raw observations and probe sources](t594-s83-polling.json).
Research only. No product changes. [S76](t594-s76-polling.md) identified
the two IN forms before PC110 DOS. These probes isolate a neutral Machine.
They cannot estimate actual PIT or FDC callback time, firmware duration
or published throughput. The S67 controller question remains independent.

## Controls

Run the archived scripts in order in a fresh disposable build/t594-s83
from the repository root with both populated S82 Ninja graphs. Use prep.py,
run.py, repeat.py, branch.py and bus.py. The shared helper is matrix.py.
Recompile the two feedback objects without profiles and link the remaining
release archives. The linker reported serial LTRANS scheduling.

Each invocation executes ten cases in order. AM386SXLV then cache-enabled
486SX each execute MOV DX,03F4h and MOV AL,5Ah then 300,000 instructions.
The loop starts with IN AL,61h, IN AL,DX, MOV AL,5Ah or NOP, followed by
AND AL,7Fh and taken JNZ. The fifth loop is JMP to itself. MOV and NOP
control for length and loop structure, not equal guest clocks. The provider
returns 5Ah and folds tick and port into a 64-bit digest.

Reference columns are profile index, case index, stop reason, executed,
ticks, linear PC, EAX, EDX, read count and digest. All builds and repeats
matched the same reference. This checks selected final registers and a
callback digest, not full CPU state. Both IN loops ended at 1005h after
100,000 reads and 2,300,004 guest ticks on the 386 or 1,800,006 on the SX.

## Host phase observations

Plain, phase and port rows start with thread cycles, refreshes, loop
entries and pending-retirement visits. Three groups follow in instruction
order, each containing sample count, empty timestamp interval, refresh,
post-refresh to retirement, retirement to next refresh and port dispatch
sums. Plain has no counters. Sample every 127 instructions after setup.
Port wraps the width dispatcher including the provider, excluding transaction
setup and completion. Use phase for refresh and boundary costs so that port
timestamps do not inflate them. The branch build separately wraps lexical
preview. Its rows contain calls, samples, total, empty and source copy bytes
per preview. Timing runs use affinity mask 4. Raw thread cycles fluctuate
substantially and some timestamp sums contain large outliers.

Median of five run means in host timestamp units, rounded after subtracting
each run's empty interval per sample. Boundary columns refer to IN only.
Do not sum independent runs or interpret them as guest clocks.

| Host | CPU | IN | IN refresh | AND | JNZ | IN to retirement | To next refresh | Dispatch | Preview per JNZ |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 386 | 61h | 408 | 274 | 584 | 89 | 26 | 32 | 244 |
| x64 | 386 | DX | 322 | 253 | 517 | 70 | 23 | 36 | 237 |
| x64 | 486SX | 61h | 581 | 319 | 306 | 108 | 23 | 29 | none |
| x64 | 486SX | DX | 494 | 296 | 298 | 108 | 22 | 32 | none |
| x86 | 386 | 61h | 490 | 384 | 769 | 94 | 25 | 54 | 353 |
| x86 | 386 | DX | 481 | 415 | 860 | 104 | 26 | 49 | 364 |
| x86 | 486SX | 61h | 766 | 467 | 420 | 169 | 29 | 43 | none |
| x86 | 486SX | DX | 618 | 473 | 388 | 146 | 25 | 46 | none |

The neutral port dispatcher is small compared with IN refresh. Keep real
port reads, order and ticks. The 386 takes one target preview per taken
JNZ and 300,000 per JMP-only case. The SX takes zero in all five cases
with the default Machine diagnostic policy. The 386 control timing needs
the target component count. Its preview copies 1,108 bytes on x64 and
1,020 on x86 by source layout, not measured memory traffic. Investigate
narrowing the first context copy to the fields actually read by preview.
Preserve prefetch, protection, paging, fault isolation and observation
before interrupt entry. Do not cache a target across guest writes.

All cases show 300,002 refreshes. The 386 enters the outer loop 300,002
times and the SX 600,004 with 300,002 pending visits. The extra boundary
precedes retirement even without device waits. Keep its checks for stop,
reset, debug, READY, refresh and DMA. This count alone cannot explain the
time to reach DOS.

## Decision

Bus rows count admitted 486SX advances, zero invalidation arguments,
available bus, available with neither outstanding writes nor service credit,
and available with credit alone. Both widths agree. All 300,002 advances
in each SX case had available bus and zero invalidations. Each IN case had
200,001 empty advances and 100,001 with credit alone. All other SX cases
had 300,000 empty and two with credit alone.

Prioritize CPU bus advancement in S84. Guard invalidation accounting on
nonzero cycles. After that accounting skip service when both count and
credit are zero. Empty queue alone is insufficient. Validate nonzero
invalidation, active writes, partial credit and blocked bus, then check
real pre-DOS incidence and no-feedback throughput. Follow with the 386
preview reduction independently. No timing downgrade, speedup claim,
release refresh or board qualification in this research step.
