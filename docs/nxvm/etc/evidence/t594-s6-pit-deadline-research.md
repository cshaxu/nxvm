# T594 S6 PIT deadline research

The Board currently queries up to three counters before choosing the earliest
PIT output. The candidate keeps the earliest positive input-clock countdown
at the chip. It decrements the aggregate while every pending counter is
strictly before its next edge. Reset, register writes, changed gates and an
advance reaching an edge invalidate the value. Output callbacks can reenter
an observation or change a gate. Their transient observations cannot
survive completion of the outer edge callback. Board still performs the
existing clock conversion using the actual Board clock phase.

The isolated x64/x86 research each compared 260,018 aggregate observations
and 16,758 synchronous edge callbacks against the three live counter queries.
The programmed output mutations cover both PIT personalities. Removing
write invalidation, gate invalidation, post-callback invalidation or countdown
aging causes the fixture to fail. Four chip fixtures and three Board fixtures
passed on both widths, including the second PIT owner and the divider.
The firmware prefix preserved 2,000,000 retirements, 12,429,020 ticks,
PC 000e4fd5 and trace digest 4b81a34b5fd72b2a. Fixed-work x64 wall improved
7.06%. Variance in x86 wall time prompted an independent process CPU
comparison, which improved 3.68%; these results use distinct time metrics.

One stock and one candidate run per width completed the existing hidden
MyOB300 DOS receiver on the same logical P-core with the same read-only
DOS fixture and preserved input hashes. Only the two X86 NXVM archives
containing PIT and Board Base code were substituted. The earlier first
pre-F1 timeout did not recur. Recorded times in seconds:

| Width | Stock boot | Candidate boot | Stock DIR | Candidate DIR | Stock DIR worker CPU | Candidate DIR worker CPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 40.376 | 40.727 | 3.499 | 3.263 | 3.219 | 2.906 |
| x86 | 57.111 | 53.068 | 4.914 | 4.424 | 4.578 | 4.125 |

All four reached the prompt, showed the expected DOS version, completed DIR,
echoed ten keys and paused. DIR retired roughly 3.3 million instructions in
each run with sampling at worker-quantum boundaries. The single paired
run per width supports selection, not a stable speedup estimate or full
release qualification. DIR remains above 1 s. There is no desktop or RDP
latency claim. Source firmware and disk masters were verified after exit
and the temporary protected inputs removed.

The rejected second cache ages the converted countdown at the Board.
Dual-width property tests and firmware shadow comparisons preserved
all deadlines, with about 92.7% reuse. It traded 1.95 million conversions for
2.13 million advance-time maintenance visits and only screened at about
2% x64 CPU savings and zero x86 CPU savings. It adds state in a second layer
without reducing the counter search. S6 keeps only the chip-owned candidate.

## Implementation regression

The existing PIT contract test now exercises the aggregate at startup,
through a programmed load, across both gate transitions, inside an output
callback and after later ticks in the same advance. It also verifies reset
and instance isolation. The focused build passes all nine relevant CTest
cases on each width. Against the implemented source, the differential
probe repeats all 260,018 observations and 16,758 output callbacks per
width with no mismatches. The existing contract test fails at the intended
assertion when write invalidation, gate invalidation, post-callback
invalidation or quiet advance maintenance is individually removed.

The production diff adds 42 lines and removes 14 across the PIT and
Board sources and headers. The existing contract test adds 24 lines.
One 32-bit derived field and one aggregate query replace the Board's
three-counter loop. The per-counter query is retained for the chip's
existing quiet-advance calculation and callers that need an individual
channel. No new Board state, second timer model or duplicated waveform
path is involved.

The final Release libraries reproduce the reference firmware checkpoint on
both architectures with 2,000,000 retirements, 12,429,020 guest ticks,
PC 000e4fd5 and trace digest 4b81a34b5fd72b2a. The probe ran during
the full test build, so its host elapsed time is excluded from performance
comparisons. The copied System Card was removed and its master hash
rechecked after both probes stopped.

The x64 unit aggregate reached its 300-second outer process limit after
713 verified passes and before the remaining four tests reported results.
No individual test failure was reported. Selecting only the four unfinished
tests by name produced four passes with their original per-test limits.
Coverage of the combined runs is exactly 717 of 717 registered unit tests.
The x64 integration suite then passed all 48 registered tests without skips,
including the five desktop-labeled cases and the native-audio case.
The passing test names were matched one by one against the active CTest
graph for each suite, with exactly one pass for each registered name.

## Release receiving

Both architectures finished with 717 unit and 48 integration passes.
The x86 suites completed without an aggregate interruption. All four
result sets were reconciled against their active CTest registrations;
no test was skipped. All sixteen final EXE versions, PE widths and
deployment hashes match their release and integration records.
The forty non-EXE assets match the S5 baseline.

The final DOS probes used the verified Release PIT and Board archives
and ran after all compilation and test activity ended.

| Host | DOS prompt | DIR to prompt | DIR worker CPU | Slowest input echo | Pause |
| --- | ---: | ---: | ---: | ---: | ---: |
| x64 | 37.635 s | 3.506 s | 3.094 s | 36 ms | 15 ms |
| x86 | 51.374 s | 4.312 s | 4.031 s | 51 ms | 15 ms |

Boot, input and pause meet their budgets. Both DIR measurements remain
above 1 s. The previous S5 release measured 3.262 s on x64 and 4.443 s
on x86. In these separate release samples, x64 wall time was higher
while worker CPU time fell from 3.219 s to 3.094 s. On x86 both fell;
worker CPU time went from 4.391 s to 4.031 s. This does not isolate the
gain or prove a stable x64 wall-time improvement. The matched candidate
experiment above remains the controlled selection evidence.

The final read-only DOS and System Card copies were removed after both
workers exited and the source hashes were rechecked. Desktop-labeled
integration cases ran in the full suites; native Window and RDP latency
were not measured by the DOS receiver. The
[release record](t594-s6-receiving-results.json) contains the exact suite
reconciliation, artifact and archive identities, verification diff and
guest measurements.
