# T594 S81 - Cost of rejecting a cache fill

Baseline 9eff63f2a. [Reproduction and measurements](t594-s81-routes.json).
Extract scripts into disposable scratch and run observe.py then split.py
and report.py from the root using the existing Release graphs. Both
feedback-compiled objects were replaced without PGO. No product changes.

## Actual firmware prefix

Count up to the [S68](t594-s68-post.md) checkpoint 134 (35,127,296
refresh calls) before Starting PC DOS. This excludes the remaining tail.
All 134 records matched across widths, including Machine tick, linear
PC and all counters. Last tick 220580144, PC FC852. Neither host time
nor individual timestamp readings define these intervals.

| Checkpoints | Fill probes | Plain span device visits | Successful byte resolutions | Whole-line confirmations |
| --- | ---: | ---: | ---: | ---: |
| 1-29 | 40 | 126 | 39 | 0 |
| 30-62 | 10,201,953 | 48,537,520 | 10,201,915 | 0 |
| 63-104 | 2,402,673 | 7,245,979 | 2,405,752 | 207 |
| 105-134 | 5,268 | 25,724 | 10,439 | 346 |

Of 52,770,745 cache requests, 12,609,934 reached fill eligibility.
12,609,820 entered the byte loop. Exactly two selected backing on
the first byte, 8,256 lacked a provider cache probe, none stopped on a
read-instruction callback and 12,601,562 reached a live cache probe.
Only 553 passed that callback. 669 requests enabled fills in total.
There were 16,250,905 raw candidates and 3,643,642 decoded candidates.
3,629,424 of 3,632,207 decoded lookups hit the existing page index.
These are operation counts, not percentages of host time.

The expensive pattern is asking whether a line is plain RAM by
scanning registrations before resolving its first byte. The first
byte almost always belongs to a device here. Keep device acceptance
live. Attempting to reuse a successful whole-line decision would target
very little work and could miss a change in shadow or bank selection.
Both private desktop runs reached the original DOS and pen checksums,
passed pause, resume and exit and retained inputs. The x86 observation
overlapped compilation. No speed claim from instrumented wall time,
interactive desktop verification, release refresh or full suite.

## Isolated mapping comparison

Thread cycles inside the setup and run portion of train_mapping, after
Machine creation and before output and destruction. One process per arm
in old, now, inline, inline, now, old order on affinity mask 4 per width.
Use S80 private layout for every arm. Old swaps only memory.c back to
d79aa0595. Now is S80. Inline forces route_candidates into its callers
in a private copy. Each case matched the entire S80 output, including
1,549,105 executed instructions, guest ticks and result 15552. Mapping
0 uses RAM. Mapping 1 overlays a declining partial provider on the ROM
and 2 places that provider elsewhere. Neither ROM scenario uses a raw
provider. Absolute counts can include host noise and code placement.

Mean host thread cycles per guest instruction. Columns group RAM,
overlap and disjoint in that order. Totals are billions of thread
cycles across nine cases, averaged over two processes.

| Width and arm | AM386SXLV | 486SX cache off | 486SX cache on | Total |
| --- | --- | --- | --- | ---: |
| x64 old | 557 / 1358 / 1116 | 546 / 789 / 625 | 540 / 829 / 661 | 10.875 |
| x64 now | 502 / 1237 / 914 | 558 / 807 / 615 | 503 / 842 / 675 | 10.305 |
| x64 inline | 493 / 1269 / 913 | 567 / 804 / 644 | 503 / 861 / 684 | 10.438 |
| x86 old | 714 / 1587 / 1200 | 762 / 1076 / 855 | 707 / 1146 / 981 | 13.984 |
| x86 now | 695 / 1654 / 1237 | 798 / 1130 / 891 | 701 / 1200 / 929 | 14.307 |
| x86 inline | 703 / 1553 / 1210 | 781 / 1054 / 855 | 672 / 1124 / 921 | 13.746 |

Forced inlining moves the total in opposite directions. Do not use a
compiler mandate as a common remedy. Even the RAM controls change.
The S80 x64 regression does not reproduce uniformly. Retain the
x86 inline observation for comparison when changing query structure.

## Decision

S82 should test delaying the ordinary span proof until byte zero
actually falls through to backing. Keep the common RAM path cheap
using existing proof data where appropriate. Preserve alias veto,
reset and decode behavior, speculative failures, non-cacheable memory,
live callback order and narrow device boundaries. Compare pure RAM,
raw and decoded rejection, warm and cold misses and accepted fills.
Measure the change before feedback. No new cache or product dispatch.
