# T594 S127 - DeskPro deadline providers and x86 variance

Research only on 283a24ef8. [Receipts](t594-s127-deadlines.json).
Only standard speed, queried before starting the machine. Private hashed
overlay inputs as in [S125](t594-s125-attribution.md). GCC Release,
recompile the two feedback-sensitive units without profiles. First CPU
refresh to first linear 7C00h, 41,855,658 refreshes and 292,192,777 ticks
on both widths in every run. This ends before Setup. No guest bypass.

## Attribution

45,987,724 observations per width. Random gaps of 1 to 32 observations,
one of twelve intervals sampled per hit with RDTSCP. Four-count bins
clipped at 4092. Subtract the empty bracket from each p99-capped mean.
Approximate TSC counts, sensitive to scheduling and instrumentation.
Negative results near zero reflect measurement noise. Do not sum them.
Changes count alterations to the accumulated earliest deadline or flags
at this stage, not the number of hardware events or final winners.

| Stage | x64 net | x86 net | x64 changes | x86 changes |
| --- | ---: | ---: | ---: | ---: |
| Hold | 7.3 | 6.4 | 0 | 0 |
| DMA admission | 24.6 | 33.6 | 0 | 0 |
| Video and conversion | 44.7 | 72.9 | 42151142 | 42149922 |
| Primary PIT | 17.7 | 22.0 | 45971099 | 45971139 |
| Auxiliary PIT | 15.1 | 23.8 | 0 | 0 |
| RTC | 16.8 | 22.4 | 0 | 0 |
| DMA conversion | -0.1 | 0 | 12321 | 12321 |
| FDC | 24 | 22.7 | 21755 | 21755 |
| HDC | 16 | 19.2 | 4 | 4 |
| Profile | 9.8 | 15.2 | 953589 | 953589 |
| Keyboard and PIC including XT guard | 45.4 | 53.9 | 8 | 8 |

A guard can be reached without a call. Do not discard quiet devices.
Keyboard publication depends on keyboard and controller inputs. PIC
can have masked and delayed lines. PIT often supersedes video, but
its positive projection cannot rule out an earlier vertical interrupt
or blink. Video depends on capture as well as CRTC state. Its partial
counts differ slightly across widths. No invariant capture order assumed.

## Matched x86 control

One executable with both implementations, forced out-of-line variants
for status, diagnostic, advance and deadline. A uses the pre-S126 code
from 565619601, B uses S126. Both run concurrently with affinity masks
4 and 64, exchanging placement. Each row gives host elapsed seconds
and worker thread cycles in billions. Retain all four pairs.

| A mask | A seconds | B seconds | A cycles | B cycles |
| --- | ---: | ---: | ---: | ---: |
| 4 | 83.828 | 83.422 | 157.62 | 160.24 |
| 64 | 82.141 | 67.734 | 158.63 | 129.54 |
| 64 | 82.516 | 72.313 | 156.25 | 137.06 |
| 4 | 72.547 | 80.578 | 136.13 | 150.28 |

Elapsed means 80.258 to 76.012 seconds (-5.29%). Worker cycles
152.16 to 144.28 billion (-5.18%). B on mask 4 won both times,
B on mask 64 was nearly even or slower. Even A on mask 4 spanned
11.281 seconds. This control removes relinking between arms but
retains placement, host load and variant code layout effects.
No consistent x86 penalty attributable to the S126 algorithm.
The x86 release Setup mean still rose 1.57% in [S126](t594-s126-ega.md).
Neither workload establishes the cause of that small difference.

## Selection

EGA geometry is bounded by (255 + 2) characters of 9 doubled dots,
(511 + 2) doubled lines, hence 4,746,276 dots. The next armed IRQ
is within one period. The next blink is at most 16 periods away,
75,940,416 dots. Adding seven for ceiling division remains safe in
32 bits. Keep wide phase normalization, elapsed ticks and public
results. Narrow only the private IRQ and blink distances and minimum.
No new state, reordering or device shortcut.

Against the current code, each width matched 1,200,000 deterministic
cases on deadline status and ticks, raster and field phases and IRQ
pending. Include zero, the deadline and neighbors, maximum 64-bit
advance, maximum geometry, changed phase and disabled IRQ. 1,193,772
valid deadlines, 332,295 IRQ assertions, maximum 9,492,552 ticks.
This did not compare dirty generations or qualify a release.
Select the private +5/-4 candidate for S128. No production change,
desktop test or new release in S127.
