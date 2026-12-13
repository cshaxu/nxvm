# T594 S144 - Live keyboard signals

[Receipts](t594-s144-keyboard.json). Baseline 580878156. Shared abf83247b.
Serial hidden comparisons only, standard speed read back before start.
Use the same private hashed S106 media and overlays as S142.

## Implementation and review

The [S143 patch](t594-s143-keyboard.md) applies to the original
hashes and reverses against the final source. Git alignment counts
production C/H +8/-23, CMake +1/-1, test +2/-7 and manifests +5/-5.
Net -20 lines. The patch generator aligned two extra unchanged lines
as remove/add, accounting for the difference from the estimate.

The 8042 link now takes x86_keyboard_signals by value. Its return ABI
changed. All in-tree callers and providers were rebuilt together.
The existing chip dependency becomes PUBLIC because the 8042 interface
now names the keyboard type. The Board and the contract fixture
forward the entire sample, including LEDs. The duplicate type and
two field conversions were removed. No snapshot is retained.
No new state, timing, alternate callback, command or App-specific
path. The direct dependency in the controller implementation still
serves its native scan code translation.

Reviewed the reader in serial drain, the delayed response admission
predicate, advance before BAT and after acceptance, and deadline
selection. They sample at the same points. Repeat release, command
parameters and pending native input remain visible at once. Existing
tests retain the observation and BAT counts and all payload checks.
No remaining reference to the deleted type in production or tests.

## DeskPro before feedback

GCC Release, no LTO, recompile the feedback-sensitive CPU and memory
units without profiles. Link the S142 or S144 Board-AT and controller
objects in the same order with the same remaining libraries. Keep the
same probe in both builds. Pin x64 to logical CPU 2 and x86 to 6.
Collect elapsed time and CPU worker cycles from the first refresh to
linear 7C00h. A is the baseline, B the selected implementation.
All eight runs agreed at 639 endpoints on linear PC, refresh count,
ticks and rolling PC/tick hash. Each reached 41,855,658 refreshes,
tick 292,192,777 and hash 35c50eb4849b55ed. This samples execution
and does not establish full state equality.

| Width | Order | Seconds A / B | Worker Gcycles A / B |
| --- | --- | --- | --- |
| x64 | AB | 62.359 / 56.656 | 106.351 / 98.036 |
| x64 | BA | 64.218 / 50.672 | 110.944 / 95.269 |
| x86 | BA | 82.359 / 82.938 | 137.884 / 143.492 |
| x86 | AB | 74.422 / 75.593 | 133.661 / 128.471 |

Mean x64 worker cycles decreased 11.04%. Separate images can be
sensitive to layout and host load. The chip-level result cannot
explain the full change on its own. The x86 cycle deltas changed
sign and averaged +0.15%. Both x86 B elapsed times were slightly
higher, by 0.579 and 1.171 s. In the AB pair B used 5.19 billion
fewer cycles despite taking longer. Retain the measured local
simplification. Check the shipping path separately.

## Release comparison

Use S142's hidden Console method, unchanged overlays, one-second
confirmation excluded from the reported stable time. One Enter
must reach defaults. Verify pause and normal exit. The IDs in
receipts end in order index and image (A old, B new). Use CPU 2
for x64 and CPU 6 for x86 unless marked. DeskPro both orders were
preselected. Repeat My5170 in reverse because of conflicting widths,
then verify x64 again on CPU 6 and back on CPU 2 in BAAB order.

| Machine | Width / CPU | Indices | Order | Stable seconds A / B | Enter ms A / B |
| --- | --- | --- | --- | --- | --- |
| My5160 | x64 / 2 | 01 | AB | 35.281 / 35.297 | 422 / 438 |
| My5160 | x86 / 6 | 01 | BA | 35.313 / 35.766 | 328 / 328 |
| My5170 | x64 / 2 | 01 | AB | 20.437 / 22.000 | 171 / 219 |
| My5170 | x64 / 2 | 23 | BA | 18.156 / 18.421 | 156 / 156 |
| My5170 | x64 / 6 | 45 | AB | 20.938 / 21.468 | 156 / 203 |
| My5170 | x64 / 6 | 67 | BA | 24.312 / 25.750 | 234 / 234 |
| My5170 | x64 / 2 | ef | BA | 18.156 / 19.313 | 156 / 156 |
| My5170 | x64 / 2 | gh | AB | 19.156 / 21.171 | 156 / 187 |
| My5170 | x86 / 6 | 01 | BA | 33.625 / 24.625 | 265 / 250 |
| My5170 | x86 / 6 | 23 | AB | 30.813 / 29.672 | 250 / 250 |
| MyDeskPro386 | x64 / 2 | 01 | AB | 58.921 / 59.906 | 187 / 204 |
| MyDeskPro386 | x64 / 2 | 23 | BA | 58.360 / 58.093 | 187 / 203 |
| MyDeskPro386 | x86 / 6 | 01 | BA | 88.453 / 77.781 | 250 / 250 |
| MyDeskPro386 | x86 / 6 | 23 | AB | 80.953 / 81.750 | 266 / 235 |

DeskPro x64 and x86 each changed sign. My5160 is the XT control.
Both My5170 x86 pairs improved, with high variance. My5170 x64
regressed in all six pairs, mean 20.193 to 21.354 seconds (+5.75%).
The first pair was already 1.562 s behind at Setup detection,
compared with 1.563 s at the prompt. Investigate before attribution.

## My5170 x64 controls

A first private observer mistakenly selected DeskPro build inputs
with My5170 media and hit its instruction cap. Discarded, no timing
from it used. The corrected observer uses My5170 product binding,
firmware, INI and Machine. Alternate the two 8042 deadline and
advance routines every 65,536 refreshes with deterministic group
offsets, invert the assignment on the second pass. Same non-feedback
image, active keyboard, controller state and other operations.
The old getter is reached through a separate function pointer.
All four runs matched at 263 checkpoints up to 7C00h, 17,180,772
refreshes, tick 80,696,354, hash f057168b9400f80d. 23,064,501
advances and 22,180,855 deadline calls per run. B worker cycles
changed -0.715% on CPU 2 and -1.063% on CPU 6. This isolates the
two hot reads before boot sector execution. It cannot account for
all differences between separate shipping binaries.

The shipping x64 .text shrank by 128 bytes. Comparing named code
symbols shows a 32-byte shift at PIT advance, 64 at 8042 advance and
128 at keyboard sampling. For a layout sensitivity control only,
link two private images from current objects. Plain (P) uses the
usual link order. Match (S) adds unexecuted 32 and 64 byte assembly
gaps via archives after Board-AT and 8042 to restore those three
sample addresses. Exclude earlier trial links that did not restore
them. No gaps or linker changes in the release. In layout the three
comparison arrays report common symbol names, same addresses and
differing bytes within overlapping .text. P is not byte-identical
to B (744 differing bytes). Match restores 1,774 of 1,856 shared
named locations versus A. PSSPSPPS yielded 20.211 s P and 20.875 s S.
Restoring selected addresses alone did not recover the time.

Keep shipping binaries and reduce only the pre-prompt Console scan
sleep from 12 to 96 ms on CPU 2. In the separate ABBABAAB block
(quiet), A averaged 20.867 s, B 19.348 s. All four pairs reversed
the initial direction. Do not attribute that to the observer without
controlling run order. Interleave both intervals in ABBAABBA order
(mixed, indices 0257 at 12 ms, 1346 at 96 ms). Now 12 ms gives
26.524 s A and 23.844 s B while 96 ms gives 19.547 s A and 22.766 s B.
The first 12 ms A sample observed 30.062 s wall time, with only
21.313 s process CPU at 29.984 s. The other A at 12 ms recorded
22.985 s, with 20.312 s CPU at 22.922 s. Time outside the process
CPU accounting varies materially even with the identical image.
Process cycles also vary within the same image. Keep each series
separate. Neither the observer nor placement explains every shift.
The initial regression is real in that series but does not persist
across the controls. Do not claim an end-to-end win or exclude a
smaller release-specific regression. Revisit My5170 in S145 with
work and cost separated by phase.

## Qualification

Both cached builds passed 8 focused keyboard cases each, 718 x64
and 717 x86 unit cases and 48 serial integration cases per width
with no failures or skips. Verified 161 source and 306 test manifest
entries, 497 retained-strict rows per width, feedback hashes, version
strings, PE width, deployment SHA-256 and committed bytes for 16 EXEs.
40 non-EXE assets unchanged. No manual Window or RDP assessment.
