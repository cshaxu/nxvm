# T594 S135 - PIT and RTC service

[Qualification receipts](t594-s135-timers.json). Base 457370727, shared
9f06cade9. Apply the two [S134](t594-s134-service.md) changes only.
Verify both production hashes against the non-PGO experimental
implementations. No new state, public surface or guest timing changes.

## Review

* PIT reset leaves ready high and reload zero. Counter writes map zero
  to an effective count. A pending load must see its next edge and a
  mode 0 partial reload stops counting. Reprogramming clears trigger
  and restart. Use the same predicate on ordinary ticks, quiet spans
  and rising gates. Leave falling gates, output and deadline invalidation
  intact. Only modes 1 and 5 trigger. Only modes 2 and 3 restart.
* Keep RTC conversion and tracing even on zero. Skip only the chip call
  which returns before touching divider, register or calendar state.
  No change to keyboard, PIC, video, storage or DMA ordering.
* Production +18 / -17, manifest +2 / -2. Existing 8253, readback,
  waveform, contract, RTC calendar and contract and board port tests
  cover the changed owners. S134 differential controls additionally
  checked reset readback and half a million mixed operations per
  personality per width. No permanent probe in production.

## Released Setup

Compare A (S133) and B (S135) using the [S131](t594-s131-release.md)
hidden Console method. Query standard speed before start in every
case. Pin x64 to CPU 2 and x86 to CPU 6. Run one process at a time,
AB on x64 and BA on x86 with private verified overlay media. Only the
temporary DeskPro INI selects Console instead of Window. Require the
welcome page with Enter prompt unchanged for a second and exclude
that confirmation interval. Send Enter once, verify stable defaults,
pause and exit. Enter latency includes the requested 30 ms key hold.

| Machine | Width | Stable A/B ms | Process cycles A/B billions | Enter A/B ms |
| --- | --- | ---: | ---: | ---: |
| My5160 | x64 | 35281 / 35281 | 64.45 / 64.41 | 438 / 438 |
| My5160 | x86 | 35313 / 35578 | 54.65 / 56.03 | 391 / 453 |
| My5170 | x64 | 31484 / 31016 | 52.11 / 50.60 | 250 / 265 |
| My5170 | x86 | 47625 / 49187 | 65.89 / 65.31 | 562 / 343 |
| MyDeskPro386 | x64 | 86328 / 81812 | 148.45 / 147.31 | 281 / 234 |
| MyDeskPro386 | x86 BA | 92625 / 99000 | 179.45 / 181.33 | 344 / 266 |
| MyDeskPro386 | x86 AB | 93266 / 96829 | 177.36 / 182.35 | 281 / 250 |

## DeskPro x86 investigation

Repeat just this pair in reverse order because B was slower. B takes
97.9145 s on average versus 92.9455 s for A (+5.35%). Host process
cycles to Enter rise 1.93%. Costs in the receipt are [ms, process
cycles, process CPU ms] sampled just after each mark. Final 2048 KB
is the first periodic screen with that text, with roughly one second
sampling uncertainty.

| B minus A, ms | First KB | KB to 2048 | 2048 to detection | Detection to prompt | Process CPU total |
| --- | ---: | ---: | ---: | ---: | ---: |
| BA | +10516 | +15 | -3828 | -328 | +921 |
| AB | -2609 | +16 | +6062 | +94 | +2376 |

The largest delay changes phase. The visible count itself differs
by about one poll. Mean process CPU time rises from 89.2735 to
90.922 seconds, explaining only 1.6485 of the 4.969 second difference.
The remaining wall gap is not charged as process CPU time. This is
not enough to identify pacing, host scheduling, a binary layout effect
or a particular guest instruction as the cause. The CPU increase in
both orders warrants fixed-work isolation in S136. Do not treat a
faster timer microbenchmark as proof the x86 release is faster.

Process cycles measure start to the first full Enter instruction,
not the one-second confirmation. These short comparisons cannot
isolate code layout, host frequency and scheduling. The same My5170
x64 A image measured 18.468 seconds as B in S134 and 31.484 here.
Do not compare absolute times across batches as a code effect.
Keep the simplification on direct S134 evidence. No general startup
speedup demonstrated. No manual Window or RDP verification.

## Qualification

Verified production and test manifests (161 and 306 entries), 497
strict rows per width and retained S120 profile hashes. Seven focused
timer tests per width. Hidden cached publication of 16 changed EXEs
verified by PE width, embedded identity, version, publish digest and
committed bytes. All 40 non-EXE assets unchanged. Built both full
test graphs with specialized gates. x64 718 unit and 48 integration,
x86 717 unit and 48 integration. No failures, disabled or skipped
cases in the selected suites. Integration ran serially. Reviewed
production and manifest diff, documentation and LF gates.
