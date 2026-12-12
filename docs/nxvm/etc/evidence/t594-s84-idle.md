# T594 S84 - 486SX idle bus advancement

Baseline 57bafb69b. [Patch, source hashes, scripts and results](t594-s84-idle.json).
Decision for the joint release following the preview audit. No deployed
change in this research stage.

## Reduction

In x86-core CPU cpu_bus.c, x86_core_cpu_execution_advance_bus (+3/-2):

1. Zero invalidation cycles imply a zero contribution at any elapsed
   time. Adding zero cannot overflow even at UINT64_MAX. Avoid the
   resource tests and possible read-modify-write in that case.
2. After accounting for any invalidation, skip write service if the bus
   is unavailable or both count and credit are zero. With zero credit
   the old reconciliation subtracts zero. With zero count the service
   loop cannot enter. Both facts must hold. The existing check for
   unavailable bus stays first.

External reads can leave service credit without a queued write. A
blocked bus may still incur an invalidation charge. Neither fact may
be dropped. Leave admission, clock state, cache policy, overflow,
write ordering, DMA and CPU retirement boundaries intact. This is
constant work removed on a frequent path, with no new storage, API,
profile selection or timing model. The additional predicates may cost
more when the bus is busy.

## Independent state checks

Run observe.py to populate matrix.py and trials.py from S75 and build
both variants in disposable build/t594-s84. Run verify.py, controls.py
and archive.py in that directory from repository root. The extra
controls use the same check.c body and the same source functions.

Both widths passed 219,520 combinations each. Compare the entire bus
timing structure and the invalidation subtotal after one call to extracted
old and new bodies. Vary all queue counts and heads, partial writes,
NW, cache use, bus availability, initial subtotal including near overflow,
credit, elapsed ticks and invalidations through 64-bit extremes. Existing
cpu_bus_timing_smoke covers the actual instruction path including
invalidation contention, invalid state, hold and reset. Its release rerun
belongs to the joint qualification.

Median thread cycles per isolated call including test setup in the loop,
four samples of 12 million, alternating order without feedback. The
controls use a different affinity mask and overlap the boot probe.
Compare only within each pair.

| Pattern | x64 baseline / selected | x86 baseline / selected |
| --- | ---: | ---: |
| Cache used, one credit per three | 11.420 / 9.828 | 22.034 / 17.385 |
| No cache use, three credits per seven | 20.012 / 16.949 | 31.235 / 26.840 |
| One pending write | 21.283 / 20.587 | 39.494 / 36.291 |
| Blocked with invalidation | 16.503 / 15.473 | 23.062 / 24.672 |

The last control is adverse on x86. It never occurred in the measured
pre-DOS interval. No general claim about other devices or hosts.

## PC110 receiving

Same private counters in both builds. Compile CPU instructions and Machine
memory without profile feedback. Keep the original cached graph and boot
isolated copies of the configured product inputs, pinned to mask 4.
The first 134 checkpoints at 262,144-refresh intervals match the S81 tick
and linear PC reference through refresh 35,127,296. Each trace also records
eight counters followed by eight unused zeros. Counter order and totals:

| Observation | Count |
| --- | ---: |
| Admitted SX advances | 35,900,522 |
| Zero invalidation cycles | 35,900,522 |
| Bus available | 35,900,522 |
| Available without writes or credit | 19,496,738 |
| Available with credit only | 15,028,675 |
| Cache used | 2,828,219 |
| Queued writes | 1,375,109 |
| Nonzero invalidation with no writes or credit | 0 |

The fourth row eliminates reconciliation in 54.3% of these advances.
The fifth row explains why checking queue length alone would be wrong.
The first guard avoids evaluating eligibility on all advances here,
not necessarily an addition on every advance.

All four instrumented runs matched the full trace and reached the
calibration image 68a22286 with pause, resume, exit and input checks.

| Host | Version | DOS seconds | Calibration seconds |
| --- | --- | ---: | ---: |
| x64 | Base | 25.117 | 45.268 |
| x64 | Selected | 28.711 | 48.499 |
| x86 | Base | 32.478 | 59.564 |
| x86 | Selected | 32.236 | 57.668 |

The x64 selected run overlapped additional control work. These results
motivated a separate measurement without counters. They do not isolate
the cost of the two guards.

## Uninstrumented receiving

Run actual.py x64 x86 after the previous steps, then finish.py. The first
attempt changed only the outer endpoint assertion. The observer still
ran through calibration, so its new assertion rejected the result.
Corrected the observer to stop at either established DOS CRC and kept
the lifecycle and private input checks. Reused the exact same binaries.
Exclude the setup failure from the ordered comparison. Each width runs
selected, baseline, baseline, selected on the same affinity mask without
concurrent build or test jobs.

| Width | Version | DOS wall seconds | CPU seconds |
| --- | --- | ---: | ---: |
| x64 | Selected | 23.764 | 22.656 |
| x64 | Base | 25.861 | 24.406 |
| x64 | Base | 29.561 | 25.141 |
| x64 | Selected | 25.501 | 23.828 |
| x86 | Selected | 35.273 | 31.922 |
| x86 | Base | 33.181 | 30.781 |
| x86 | Base | 31.779 | 30.234 |
| x86 | Selected | 32.449 | 30.266 |

All eight endpoints matched 67ceedb2. x64 mean wall time fell 11.1%
and process CPU fell 6.2%. x86 wall rose 4.3% and CPU rose 1.9%.
The second x86 pair differed by 31.25 ms of CPU time. The first
instrumented pair had the opposite direction on both widths. This is
a small sample and does not establish a stable end-to-end improvement
or a causal explanation for the variation. Retain the reduction for
joint qualification on the strength of the exact state proof, high
incidence and lower isolated costs in both idle mixes. Recheck x86
on the combined source and actual release. If a material regression
persists, isolate the two guards before publication. No release PGO,
full suite or new artifacts in S84.
