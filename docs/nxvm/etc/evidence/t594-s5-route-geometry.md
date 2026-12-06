# T594 S5 decoded route geometry

The S4 release remains the receiving baseline. A scratch x64 OB300 probe
recorded 211,306,922 decoded resolutions, all within single pages.
209,863,654 were hits in a two-page simulation. Of 1,182,339,170 visited
candidates, 849,361,563 had disjoint geometry. The 332,977,607 callbacks
include 128,070,136 dynamic declines, which remain live by design.

An initial single-machine prototype produced DOS boot 62.737 to 53.534 s
and 47.703 to 46.974 s in opposite-order x64 runs. DIR took 5.666 to 3.879 s
and 4.613 to 4.101 s. Existing probe binaries and the same disposable image
were reused. The Machine memory object was built without PGO for both
variants. Host variation was material and neither variant met the DIR goal.
These results predate the instance-local prototype.

The instance-local prototype uses two keys and 64-bit masks per Machine,
using the existing registry order. Cached geometry only excludes unrelated
ranges. It does not store provider selection, responses or guest bytes.
A span crossing a page retains all original candidates. Move/disable and
registry ordering changes invalidate both indices. Dynamic bank selection,
permission and A20 need no new invalidator because dispositions stay live
and the cache key is derived after address decoding.

Both widths passed six existing Machine checks on stock and candidate
plus the extra two-instance movement test. Removing move invalidation
caused that fixture to fail on both widths. Four interleaved 5M-instruction
samples per variant preserve 21,250,000 guest ticks and result 4816.
Medians: x64 ROM 4.189 to 4.049 s, x86 ROM 5.596 to 5.308 s. Ordinary RAM
controls were 1.928 to 1.925 s and 2.537 to 2.478 s. These use matched O3/LTO
archives, without Machine PGO, and shared cached CPU/FPU. Candidate is
eligible for production translation, not release-qualified by this result.

Production translation has three Core source files (+62/-9) and the existing
registration test (+41/-1), excluding manifests. A bounded helper selects the
lowest set bit using the GCC/Clang intrinsic, with an ISO C fallback. Source
and test manifests, Core dependencies and NXVM documentation structure pass.
The actual diff keeps one route resolver and carries mutable cache storage
only from existing routed read/write callers.

Both Release widths retrained PGO and passed memory device registration,
rational clock and scheduler checks (3/3 each). Full publication and receiving
qualification are active. No updated release or production latency is claimed
at this checkpoint.


The initial publication completed for all sixteen products. Every explicit
receipt matches the resulting PE, host width, version and hash. Full test
receiving remains active. The integration target may redeploy the default
NXVM pair, so release identities will be reconciled again after all suites.


Fresh x64 Release unit verification passed 717/717 after the full test
build (1644.374 s build, 442.31 s CTest). The same pipeline advances to
integration before x86 full verification. These durations measure build
and test cost; guest throughput is measured separately after both widths.


Fresh x64 integration passed 48/48 with no skips. The default x64 artifact
was redeployed by the integration link step and its SHA-256 matches the
linked executable used by that stage. The x86 full test build has started.


A focused scratch check forced the portable C11 bit-scan fallback with
strict warnings on both widths. It selected the correct first bit at
each of the 64 positions, with both isolated and adjacent set bits.
The full Release builds use the normal GCC intrinsic path.


Fresh x86 Release unit verification also passed 717/717 (153.76 s CTest),
including the dual-machine geometry invalidation fixture. Only x86
integration remains before final publication reconciliation and measurement.


Fresh x86 integration passed 48/48 without skips. The final delivery check
reconciled all sixteen executable hashes, PE widths and version strings with
the actual build and deployment records. No non-EXE asset changed. Release
fixed-work and real guest timing are running after qualification completed.


## Release receiving

Both widths completed fixed-work and real guest replay. Every fixed-work loop
retired the same 1,000,000 instructions with the same ticks and answer as
S4. Runtime includes retrained PGO, so the matched-archive study above is the
isolated measurement of the route change.

| Measurement | S4 x64 | S5 x64 | S4 x86 | S5 x86 |
| --- | ---: | ---: | ---: | ---: |
| DOS prompt (s) | 51.276 | 37.079 | 59.793 | 49.372 |
| DIR response (s) | 4.689 | 3.262 | 5.718 | 4.443 |
| DIR worker CPU (s) | Not isolated | 3.219 | Not isolated | 4.391 |
| DIR retired instructions | Not isolated | 3,280,896 | Not isolated | 3,297,280 |

Boot, input and pause pass both widths. DIR misses the 1 s target. Its
phase now excludes the subsequent input and pause checks, with boundary
attribution to a single worker quantum. Worker CPU accounts for almost
the entire DIR wall interval in this probe. This points to more execution
throughput work, rather than idle waits in this DOS interval. The current
timings are observations from one replay per width, not a causal gain
estimate. Native Window and RDP timing were not repeated in this batch.
Disposable DOS and card inputs were removed after both workers exited.
[Release results](t594-s5-receiving-results.json) contain hashes, commands,
phase observations, test suites and all sixteen final artifacts.
