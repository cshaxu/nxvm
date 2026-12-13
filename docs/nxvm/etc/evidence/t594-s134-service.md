# T594 S134 - Shared execution costs

[Receipts and proposed delta](t594-s134-service.json). Research only
against 0261094e5. Standard speed verified before every Machine or
Console start. Private [S106](t594-s106-setup.json) overlay inputs.
No changes to firmware, input, speed or production files.

## Fixed work

Follow the [S125](t594-s125-attribution.md) serial non-PGO method.
Rebuild both profiled units without feedback. Pin x64 to CPU 2 and x86
to CPU 6. Stop immediately before the first refresh at 7C00h. Compare
guest work and hash, not wall time of instrumented versus plain images.
Accumulate PC XOR guest ticks into a rolling hash every 65536 refreshes
(previous hash times 16777619 XOR PC XOR tick). All controls, including
the x64 timer census and both combined probes, reached 41,855,658
refreshes at tick 292,192,777 with hash 35c50eb4849b55ed.
This checks sampled execution, not full state equality or arrival at Setup.

Choose one of 24 spans per sample using xorshift32 seed 49373,
initial delay 10, then 8 + low five bits. Select 1 + (value shifted
right eight bits modulo 24). Accumulate RDTSCP intervals to next
refresh. Each stats row records samples, calls, samples without calls,
p99 cap, capped mean and adjusted mean. Round down to bins of eight,
saturate at 65528, subtract capped empty mean per call. Host timestamp
units per refresh are approximate. Independently sampled and nested
spans are not additive.

| ID and span | x64 | x86 |
| --- | ---: | ---: |
| 1 Total | 2679 | 3033 |
| 2 CPU refresh | 892 | 1005 |
| 3 ExecIns | 525 | 591 |
| 4 Timing | 278 | 317 |
| 5 Scheduler | 1085 | 1277 |
| 6 Arbitration | 173 | 209 |
| 7 Deadline and limit | 323 | 371 |
| 8 Before internal | 270 | 335 |
| 9 After internal | 211 | 288 |
| 10 PIT | 184 | 228 |
| 11 Profile | 19 | 15 |
| 12 RTC, keyboard and PIC | 137 | 174 |
| 13 Video | 66 | 113 |
| 14 Empty, unadjusted | 70 | 66 |
| 15 Capture timing | 27 | 26 |
| 16 Internal | 31 | 38 |
| 17 DMA conversion | 45 | 67 |
| 18 Refresh advance | 40 | 46 |
| 19 PIT conversion | 61 | 86 |
| 20 PIT chip delivery | 136 | 145 |
| 21 RTC | 35 | 47 |
| 22 Keyboard | 78 | 91 |
| 23 PIC | 43 | 47 |
| 24 Storage | 57 | 65 |

The scheduler remains comparable in cost to execution itself, as in
S125. Deadline selection remains larger than PIT but cannot simply
be skipped. Of 63,788,194 publications, 21,932,538 already cover one
tick. There are 2,851,546 cuts before target. Counts 0 to 12 are wait
visits, direct retirements, slices, single ticks, cuts, publications,
single tick publications, primary and auxiliary PIT nonzero, PIT tick
equality and RTC, keyboard and video nonzero. Slots 17 to 47 bin slice
lengths 1 to 31 or more. The two widths agree on every bin.

## Selection

Of 66,639,740 slices only 598,410 return nonzero RTC ticks. Skip the
call that immediately returns for zero while keeping fractional phase
and tracing. Keyboard and video both return nonzero on every slice in
this sample. Do not share the two PIT conversions on the strength of
occasional equality. Their clock domains differ.

The x64 census records nonzero control word masks across both PITs,
number of calls, tick sum and calls above three ticks. Mask 5 accounts
for 40,844,650 calls and mask 7 for 20,152,788. Do not specialize for
a mask or assume which hardware mode ran. Test every mask independently.

Use a single predicate before mode selection in single and quiet
advance, and for rising gates. Active and pending counts need clock
service. Ready alone also describes a reset channel with no reload.
A programmed zero count expands to a nonzero effective reload. Keep
terminal free counting, mode 0 partial writes and pending triggers.
Only modes 2 and 3 set restart, and reprogramming clears it. Only
modes 1 and 5 set trigger and they ignore gate level when counting.
No change to falling gate handling or output writes.

An extra control-word check slowed busy cases. Clearing ready on reset
instead required reconstructing status and lost the distinction between
zeroed and reset state. Checking ready and reload first was costly on
all-channel runs. Test active first, simplify the free-count predicate
by mode and omit a redundant output write from the trial.

Compare original and selected objects linked together at -O3 on each
width. For each of 8254 and 8253 run 500,000 operations using one
LCG stream (seed 2468, multiplier 1664525, increment 1013904223).
Compare data, reads, deadlines, marker and combined output stream on
mixed writes, gates, resets and advances. Output hashes combine levels
without channel IDs. Both widths matched 261,967 and 242,972 edges
respectively. The 8254 status reads were 64 before reset and 0 after
on all channels.

For each mask run one million advances per arm per sample, in order
0110100110010110. Use mode 3 on channel 0, mode 2 elsewhere, counts
0, 18, 0. Advance one tick plus one every fourth and sixteenth visit.
Median thread cycles fell 21.56% / 24.54% on mask 5 and 12.34% /
21.06% on mask 7 (x64 / x86). All eight masks improved in this
control. These are chip costs, not a prediction of launch time.
Select the two changes together for S135 and recheck released images.

## Standard-speed release comparison

Compare the same A (S130) and B (S133) release hashes used by
[S133](t594-s133-port.md). Follow the hidden [S131 Console
method](t594-s131-release.md). Query speed before start. Time from
start to unchanged Setup welcome and Enter instruction, excluding
one second confirmation. Send Enter once, require the default
settings page to persist, pause and exit. Run serial BA x64 and AB
x86 on IBM. DeskPro values below are the two-order means already
measured in S133, not another set of runs. No manual RDP claim.

| Machine | Width | Stable A/B ms | Enter A/B ms |
| --- | --- | ---: | ---: |
| My5160 | x64 | 35625 / 35297 | 422 / 438 |
| My5160 | x86 | 35297 / 35297 | 453 / 438 |
| My5170 | x64 | 20515 / 18468 | 187 / 171 |
| My5170 | x86 | 32015 / 28125 | 265 / 265 |
| MyDeskPro386 | x64 | 67508 / 68297 | 196 / 234 |
| MyDeskPro386 | x86 | 90476.5 / 91890 | 320 / 289 |

Only one IBM pair per width. The DeskPro direction reversed within
both widths. These releases predate the PIT and RTC experiment.
