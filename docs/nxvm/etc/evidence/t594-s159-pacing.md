# T594 S159 - Host scheduling and display checks

[Measurements and selected source](t594-s159-pacing.json). S158 release
at aff3c3343. All times x64 standard, speed set and queried before
start. Hidden native desktop, isolated identical inputs, 640 x 480
Program Manager rows 80 through 439 CRC 302f07c5 stable for at least
one second, then pause and clean exit. No interactive RDP claim.

## Same published OB300 EXE

| Scheduling in trial order | Elapsed seconds | Process CPU seconds |
| --- | ---: | ---: |
| Mask 4 | 103.772 | 73.953 |
| Inherited | 85.467 | 83.828 |
| Inherited | 82.904 | 82.016 |
| Mask 4 | 87.297 | 68.266 |

Pinning changed the relationship between CPU consumption and time
seen by the user. The cause of each individual scheduling delay is
unknown. Use inherited scheduling on all six PCs for release comparisons.
Do not compare pinned and unpinned results across revisions.

## Controlled cost

The runner calls the executor before and after a Core quantum. Frame
copy can reach the display gate through both callbacks, in addition
to the explicit publication check. The original Win64 entry probes
0x603a0 bytes of stack before even reading the clock. A snapshot is
394080 bytes. B keeps the 16 ms and generation checks in the public
entry and reserves the snapshot inside the capture function only.
The entry now subtracts 72 bytes beside saved registers. The stack
probe remains on the capture path. No controls, waits or callbacks
removed. No change in maximum snapshot capacity.

Direct GCC -O3 without profile feedback. Original and B linked in
both orders with simulated clock and provider. Each order matched
4096 combinations (1024 flag combinations times four clock values), comparing
return, counters and whole Machine storage after each call. Covered
force, clock failure, backwards and 15/16 ms boundaries, observation,
capture, cursor, buffer and validation outcomes. Null checked separately.
Twelve samples per arm and mode across the two orders, one million
calls each in ABBA blocks. Median thread cycles per call fell from
4920 to 13 before cadence and 4916 to 24 with clock failure and no
capture required. These synthetic costs exclude actual board work.

## Instrumented OB300

Same release libraries including existing CPU feedback. Private runner
with QPC spans and thread CPU accounting, sampling after Core once
per second. Last cumulative reading at or before the stable timestamp.
Host spans include descheduling and instrumentation. Callback includes
other control work. Guest ticks and instruction counts depend on when
the display was observed. Do not infer exact fixed-work speedup here.

| Scheduling and arm | Elapsed s | Process CPU s | Callback plus publish us/quantum |
| --- | ---: | ---: | ---: |
| Mask 4 A | 129.086 | 75.891 | 9.151 |
| Inherited A | 75.803 | 73.344 | 5.236 |
| Inherited B | 62.037 | 61.047 | 0.601 |
| Mask 4 B | 54.286 | 47.844 | 0.641 |

Both A samples show zero pacing sleeps or yields despite enabled
standard pacing. Inherited B yielded 96500 times but spent just
0.681 seconds in pacing overall. The inherited combined callback and
direct publication spans fell from 18.485 to 2.140 seconds over
3.530 and 3.564 million quanta respectively. Core alone accounted for
57.591 seconds of the latter 62.001 second sample. The Machine source
sweep found no other local full video snapshot declaration.

One A observation lost its helper pipe after 80 seconds, cause unknown.
One B startup received an extra character before the speed command,
so the probe stopped before guest start. Both excluded and repeated
under new identities. No guest workaround. No x86 timing. Select B
(+28/-32) for S160 six-machine qualification. No production or asset
change in S159.
