# T594 S140 - Register-derived EGA geometry

[Receipts](t594-s140-geometry.json). Base f5d465878. Shared 7135dea3d.
Only standard speed. Serial hidden processes. No original disk writes.

## Review

The [S139](t594-s139-deadlines.md) patch applies and reverses cleanly.
Git's default alignment counts production +34/-27 rather than the
unified patch generator's +35/-28. Both describe the same +7 lines.
One existing test +11. Manifests +3/-3. No public API changes.
Three private 32-bit quantities describe line length, field period and
blank start in dots. A zero period gates all use after invalidation.
The validity predicate, scaling and overflow bits are unchanged.

Review all writers. Sequencer 0/1 and CRTC horizontal total, vertical
total, overflow, blank start and mode control feed geometry. Each
changed register in either bank rederives it. The character map clear
does not affect timing. The same operation follows sequencer setup,
controller setup, VGA selection and full reset, including retained
CRTC contents. Reads in event selection, status, blank checks, advance
and diagnostics share those values. No cached IRQ, blink, due tick,
capture or clock ratio. No change to CGA or VGA fallback phase logic.
The CECG test changes blank start, stops sequencing, changes geometry
while stopped, resumes and checks the edge at 15, unavailable and 20
ticks without advancing time, before the existing IRQ and status checks.

## Fixed work before feedback

Same S139 boot marker and controls, pinned x86 to logical processor 6
and x64 to 2. Private Release GCC, no LTO or profile feedback, both
profile-sensitive units recompiled. A original, B derived. All eight
runs finished at 41,855,658 refreshes, tick 292,192,777 and sampled
hash 35c50eb4849b55ed. This proves aligned work at the sampled marks,
not equality of every guest byte.

| Separate images | A seconds | B seconds | A worker Gcycles | B worker Gcycles |
| --- | ---: | ---: | ---: | ---: |
| x86 AB | 94.532 | 98.016 | 150.044 | 140.099 |
| x64 BA | 57.703 | 63.203 | 102.456 | 113.425 |

Follow up the conflicting results with one binary per width and the
same private structure layout for both arms. A generator initially
matched the similarly named advance helper, corrected before execution.
Alternate the original and derived reads for deadline and advancement
on consecutive blocks of 65,536 refreshes with deterministic group
offset and invert the selection on pass two. Both arms keep B writes
and other readers. No resets between blocks. Require all 639 endpoint
PCs, refresh counts, ticks, rolling hashes and cumulative call counts
to agree. Both arms see 45,987,724 deadline and 66,639,740 advance
calls. Use worker thread cycle deltas, not instruction throughput
inferred from wall time.

| Matched blocks | A Gcycles | B Gcycles | Total delta | First 320 | Last 319 | Blocks lower |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| x64 | 121.800 | 119.103 | -2.21% | -2.25% | -2.18% | 346 |
| x86 | 142.150 | 140.456 | -1.19% | -1.51% | -0.86% | 345 |

Receipt sums in arm order are cycles, milliseconds, sampled deadline
and advance timestamp counts, deadline and advance calls. Contrasts
are aggregate percent, median block percent and number lower.
Every 251st call is bracketed by RDTSCP. Untrimmed brackets include
interruptions and do not reliably measure short operations. For example
x86 summed deadline brackets rose 192% despite a median drop of 6.85%.
The shared-image control does not reproduce the separate x64 penalty.
It cannot isolate linkage from host scheduling and frequency differences
or establish a specific speedup for either release. Retain the proven
reduction in reconstruction work and the consistent direction in the
matched aggregate. Do not extrapolate it to unrelated screen modes.

## Release comparison

Verified standard before each start, unchanged S120 feedback hashes,
private copies of S106 overlay inputs and Console display for observation.
A is the prior S135 release retained through S139. B is this publication.
Time from sending start to the first Welcome screen that stays unchanged
for a second, excluding the confirmation second. Then send Enter once,
check defaults, pause and exit. Record elapsed time, cycles and process
CPU time at the full Enter instruction separately. No installation.
AB x64 on logical processor 2 and BA x86 on 6. Reverse the order for
both My5170 widths and for DeskPro when the initial difference exceeds
5%. The additional My5170 x64 pair of pairs uses BAAB on processor 6.
Retain all 24 starts, including slow runs. Means below in seconds
except last column (milliseconds from Enter to defaults).

| App / width / CPU | Pairs | A stable | B stable | A / B CPU at prompt | A / B Enter |
| --- | ---: | ---: | ---: | ---: | ---: |
| My5160 x64 2 | 1 | 35.281 | 35.297 | 32.344 / 30.672 | 422 / 438 |
| My5160 x86 6 | 1 | 35.297 | 35.359 | 30.453 / 28.765 | 438 / 453 |
| My5170 x64 2 | 2 | 26.492 | 52.040 | 22.282 / 26.305 | 305 / 289 |
| My5170 x64 6 | 2 | 27.750 | 27.484 | 22.071 / 22.227 | 187 / 219 |
| My5170 x86 6 | 2 | 52.086 | 51.109 | 34.086 / 33.649 | 406 / 407 |
| MyDeskPro386 x64 2 | 2 | 75.391 | 68.407 | 65.039 / 61.070 | 258 / 289 |
| MyDeskPro386 x86 6 | 2 | 134.516 | 111.727 | 98.539 / 95.891 | 765 / 367 |

DeskPro x64 was faster in both orders (7.062 and 6.906 seconds).
x86 went in opposite directions, 51.031 s faster then 5.453 s slower.
My5160 elapsed time stayed close. On My5170 x86 the later image in
each pair took longer regardless of version. On My5170 x64 with mask
4 the delay reproduces in both orders before Setup detection.
Only 4.023 of the 25.548 extra seconds are process CPU time through
the prompt. The same binaries later on mask 64 do not show that
penalty. Placement and time changed together. Neither guest work nor
host scheduling alone has been proved responsible. Keep this as an
explicit follow-up with interleaved placement and matched work.
Do not claim an across-product improvement.

## Qualification

19 video tests per width, then cached release publication, verification
and specialized gates on both widths. All 718 x64 and 717 x86 unit tests,
48 serial integration cases per width, no failures or skips. Checked
161 source and 306 test manifest entries, 497 retained-strict compilation
rows per width. Verified 16 PE widths, identities, versions and hashes
against the deployment log and committed bytes. All 40 non-EXE asset
files preserved. No manual Window, desktop or RDP assessment.
