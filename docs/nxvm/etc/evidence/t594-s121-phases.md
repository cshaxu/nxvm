# T594 S121 - DeskPro boot work by phase

[Measurements and candidate](t594-s121-phases.json), base f49090f3e.
Private integration sessions, verified standard speed before start.
Disposable INIs, hashed disk copies and overlays. No changes to firmware,
media, products or shared source. GCC -O3, recompile the two profiled
units without feedback, use the other libraries from both Release trees.

## Original path

Observe text at validated Machine publication and boot entry before the
first CPU refresh at 7C00h. Refresh counts include repeated iterations.
Worker elapsed seconds are relative to the first refresh. Display cadence
makes the text observations approximate. This instrumented path counts
each PC, PIT advance, latch and port lookup and includes histogram output.
Do not scale these times into the [release timings](t594-s120-loop.md).

| Interval | x64 s | x86 s | Refreshes x64 / x86 | PIT latches |
| --- | ---: | ---: | ---: | ---: |
| Start to first KB | 23.797 | 32.641 | 19007010 / 19016478 | 682468 |
| KB to boot sector | 27.781 | 38.000 | 22848648 / 22839180 | 543813 |
| Boot sector to Setup detection | 22.328 | 26.875 | 14285745 / 14287630 | 854755 |
| Detection to Enter instruction | 2.547 | 3.265 | 1855108 / 1850793 | 72206 |

The [S106](t594-s106-setup.md) memory sites F8733h through F876Fh
account for 10.81M of 22.85M steps between first KB and boot on x64.
After boot, 9,419,032 steps at F90E1h through F90FAh account for
65.9% of steps to detection on both widths. These are visit counts
at hot linear addresses modulo 1 MiB, not CPU time shares. The BIOS
timer routine runs on both sides of the boot transition. Port searches
at boot had visited 6,171,959 nodes in 3,696,768 searches including
registration. This does not warrant a 64K pointer table.

## Candidate B

In the existing board advance only, use delivered ticks to decide
whether to call each PIT. The disabled auxiliary already yields zero.
Drop the temporary configuration flag. No change to conversion or
phase, primary before auxiliary, deadline coherence, trace or callbacks.
The chip already returns immediately on zero. Keep that public contract.
Do not skip board service or change RTC, DMA, PIC or keyboard paths.

Across both widths and both arms all 55 checkpoints at intervals of
1048576 refreshes and boot entry agreed on PC, elapsed guest ticks,
PIT writes and latches, nonzero advances, port activity and FDC data
port counts. Boot at 41855658 refreshes and 292192777 ticks. Calls to
the two PITs through boot fall from 133279480 to 62061721. Zero calls
fall from 71217759 to none. Both arms reached the Enter instruction.
The instrumented B took 80.375/111.812 seconds versus 76.453/100.781.
Probe printing and extra counters preclude a speed claim.

## Independent fixed-work check

Removed per-instruction PC lookup, port counters, chip counters and
frame markers. Four checkpoints match through 54,525,952 refreshes,
F90F3h, 376,249,686 ticks. Concurrent pinned widths, x64 ABBA and
x86 BAAB. Followed with PC110 on x86 alone ABBA BAAB to revisit the
[earlier adverse result](t594-candidate-disposition.md). The PC110
probe supplies actual product context and sets and verifies standard
speed before execution. All five PC110 checkpoints agree through
4194304 refreshes, F603Eh, 30498536 ticks. No real media writes.
Excluded a temporary C newline generation error and a PC110 pilot
that failed to compose without its product context before execution.

| Work | Mean thread cycles A / B, billions | Change |
| --- | ---: | ---: |
| DeskPro x64 | 137.78 / 142.19 | +3.20% |
| DeskPro x86 | 186.49 / 184.88 | -0.86% |
| PC110 x86 | 13.11 / 12.68 | -3.30% |

DeskPro x64 adjacent pairs differ by +0.10% and +6.57%. Baseline
varies by over 11 billion cycles. PC110 B was slower in the first pair,
faster in three. Moving the branch also changes linked layout. This
does not isolate a repeatable large regression or demonstrate faster
execution. Select B for fewer operations and simpler board ownership,
then measure release behavior independently. Existing auxiliary PIT
tests cover fractional advance and callback order. Preserve exact
traces and full product qualification. No desktop or RDP claim.
