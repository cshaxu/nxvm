# T594 S114 - Cost inside external waits

[Raw measurements](t594-s114-service.json) use cf597ca0d and the
[S112 protocol and reference trajectory](t594-s112-firmware.md).
No production or artifact changes. Hidden disposable DeskPro runs,
standard speed asserted before start, no UI or profile feedback.
Both widths used the existing cached integration graph, rebuilding
the two profiled translation units without PGO. Machine thread cycle
counts exclude checkpoint printing. All 18 runs matched all 25 rows
including PC, guest ticks and activity of both PITs. Rechecked INIs
and private media against the source and S106 hashes after execution.

## Where the clocks go

Sample every 521st slice independently for external waits and other
origins. Raw sample rows list other then external, with slice count,
sample count, sums of consecutive RDTSCP deltas for empty pair, slice
selection, arbitration, board before, internal and board after, then
counts of nonzero DMA ticks, occupied refresh on entry, refresh request,
bus used, idle with nonzero DMA ticks and wait quanta, second refresh
and DMA probes and prefetch service calls. Instrumentation adds counter
work to arbitration. The table subtracts the empty pair mean and shows
approximate host timestamp ticks per sample. These are neither guest
clocks nor isolated function timings. Do not add them to thread cycles.

| Width and slice | Select | Arbitrate | Before | Internal | After |
| --- | ---: | ---: | ---: | ---: | ---: |
| x86 external | 8.5 | 214.3 | 192.7 | 30.2 | 219.9 |
| x64 external | 4.0 | 118.4 | 80.9 | 45.6 | 110.2 |
| x86 other | 411.0 | 225.6 | 456.6 | 27.2 | 210.4 |
| x64 other | 240.6 | 129.0 | 158.5 | 28.8 | 106.8 |

External waits already bypass deadline selection for one tick. Of
3,834,619 such slices, 15,900 reported refresh. 954,054 others
observed no DMA or refresh service with a nonzero DMA clock and wait
quanta. Another 5,121,506 ordinary slices met the same condition.
The existing scheduler polls both providers again before prefetch
on each such slice. Across 10,532,880 slices the 386 also enters
486SX bus accounting, which immediately returns for this profile.

## Controlled alternatives

A is the current scheduler. B removes repeated null, positive-duration
and overflow checks from the three private callees beneath validated
publication and gates the bus accounting call on 486SX. Keep CPU's
public guard. C adds a local negative observation reuse for prefetch
only after idle arbitration with no intervening service. No new machine
state. M is instrumented A and excluded from comparisons. Keys in the
receipt give order and arm followed by 24 interval cycle counts.

| Pair | Width | A mean billion cycles | Candidate | Change |
| --- | --- | ---: | ---: | ---: |
| ABBA | x86 | 22.933 | 22.489 | -1.94% |
| BAAB | x64 | 16.846 | 16.043 | -4.77% |
| ACCA | x86 | 23.705 | 23.483 | -0.93% |
| CAAC | x64 | 16.124 | 16.441 | +1.97% |

Two samples per arm, concurrent widths, reversed pairs. Baselines
move more between series than C's apparent penalty. No isolated
regression or speedup established. The 6,291,456-refresh endpoint
at 42,678,551 guest ticks precedes stable Setup. The [S109 release
comparison](t594-s109-stable.md) remains separate.

## Engineering decision

Take the private simplification and avoid redundant accounting in
S115. Preserve exactly one clock path. Narrow the idle reuse to the
measured wait-quanta path if that avoids another branch. The saving
there is 6,075,560 pairs of observations without eliding any service.
DMA request is explicitly observational. The board refresh providers
read pending state or return false, including D4 and PC110. Make the
observation requirement clear before relying on it. Keep a fresh poll
after any refresh occupation, completion, DMA service, fallback callback
or zero-clock callback. CPU bus bookkeeping does not invoke devices.
Keep the transaction and hold checks, including when no provider exists.
Use existing executor and prefetch tests to check withdrawal, reinjection
and bus ownership. Compare B and the narrower combined form directly
before qualification. No change to READY, budget, stop, PIT ordering,
prefetch grants, guest time or profiles. No solution claimed for S109
input or the full x86 boot delay.
