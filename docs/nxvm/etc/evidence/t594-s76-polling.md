# T594 S76 - PC110 firmware polling attribution

Baseline 21428fda1. [Reproduction and summaries](t594-s76-polling.json).
Research only. Retain the [S75 release](t594-s75-joint.md).

## Method

Use the S75 matrix and trials scripts extracted by measure.py. Run
measure.py x64 x86, scheduler.py x64 x86, fetch.py and route.py in the
owned scratch directory from the repository root. Replay fetch x64,
board x64, board x86 and route x64 in sequence with trials.boot as in
follow.py and last.py, omitting the historical process-handle waits once
the preceding process exits. Then report.py, board_report.py, extra.py
and receipt.py. The initial scheduler build rejected potentially
uninitialized diagnostic stamps. Initialize the local array, retaining
warnings as errors. All probes replace the two feedback-compiled objects
without PGO, on the existing release graphs. Serial guest runs on mask 4.
Some compilation overlapped observations. No absolute speed comparison.

The four intervals are the [S68 checkpoints](t594-s68-post.md), numbered
in units of 262,144 CPU refresh calls. Sample roughly one in 256 rounds
using deterministic xorshift. Report raw medians in host timestamp-counter
units, including fences. Adjacent empty stamps measured 80. Individual
medians are not additive. The transfer interval lies inside dispatch.
The gap runs from refresh tail to next refresh, including Machine and
possible host scheduling, not pure device service. The independent
scheduler sample uses roughly one in 512 slices. The control retains
operation counters without the per-round timestamps.

| Interval and primary opcode | Samples per width | Prefetch x64 / x86 | Port transfer x64 / x86 | Gap x64 / x86 |
| --- | ---: | ---: | ---: | ---: |
| 63-104 E4 | 10,262 | 740 / 880 | 160 / 160 | 720 / 940 |
| 104-134 EC | 5,953 | 320 / 340 | 140 / 140 | 660 / 860 |

Do not assign all E4 or EC instructions to a single port. The exact port
counts in these windows are 2,534,912 reads of 61h and 1,568,447 reads
of 3F4h respectively. On x64 the median gap following AND AL,imm8 is
360 in both windows. Thus a substantial between-round cost also exists
without I/O. In the two windows 5,461,385 and 3,257,885 deadline selections
lead to 161,712 and 120,139 nonterminal slices. A selection that does
not split the interval still establishes safety. Never cache it across
unknown I/O, DMA or interrupt state changes. See [S47](t594-s47-execution-chain.md).

## Fetch evidence

The x64 prefetch observer counts line fragments, not instructions.
A 15-byte refill at F6440 fits one line, while one at FC84B spans two.
E4 in the first polling window incurred 1,991,388 misses in 3,090,388
fragment lookups and only two fills. EC in the next window incurred
30 misses in 3,136,918 lookups and zero fills. Neither group had CD or
PCD set at these lookups. A miss can legitimately end in an ordinary
bus read after the provider declines caching. Do not force firmware
cacheability or remove the second fragment.

## Where a scan is redundant

The x64 route observer counted all accesses in each interval. In 63-104
there were 2,274,839 fill probes. Of 2,274,813 probes entering bytewise
resolution, 2,274,813 selected a provider for byte zero. Only 3,105 more
byte iterations occurred. The issue here is not 16 full byte checks
per miss. In 32-62 (SMM-heavy) 9,601,196 probes entered byte resolution,
all stopping after one byte. In 10-29 there were no fill probes.

In memory.c the read-only route resolver passes a null writable cache
to route_candidates. This discards even a valid immutable page mask.
In 63-104 the diagnostic checked frozen, page-contained lookups with
no writable cache and no failure notification after raw and alias
resolution. Of 2,263,893 checks, 2,262,917 already had the page key.
Of 4,534,224 ordered candidate visits on those hits, 2,263,085 could
not intersect that page. The corresponding avoidable visits were
864,859 in 32-62 and 4,981 in 104-134. These are structural counts,
not savings in seconds. The separate read-only page classification hint
never indicated a single live provider on these probes.

Select for S77 a read-only hit in the existing route mask lookup.
On a frozen, single-page span consult the two current registration
keys even when updates are forbidden. A read-only miss must retain
the full ordered search and leave both keys unchanged. Keep raw
providers, selected aliases, address wrapping, replacement priority,
partial claims, unsupported fallthrough, live queries, errors, cache
permission and bus callbacks. A provider can change its decision
between identical reads. Never cache that decision. Reuse the same
mask owner for writable lookups and avoid a duplicate key check.
Compare cold and warm pages, cross-page and overlapping ranges, provider
reordering and removal, 64 providers, application of A20 and callback
sequences on both widths. Check generated cost for the common two-entry
case. A skipped candidate is not automatically a throughput win.

Next review deadline and board advancement separately. In 63-104
the median multi-tick selection measured 260 / 320 against 80 / 80
empty. The one-tick path already omits it. Prefer eliminating duplicated
work inside the participating owners over a second cached deadline.
Keep the [S67](t594-s67-post.md) FDC correction separate.

## Checks and limits

All eight runs matched through 134 checkpoints for round count, summed
CPU timing-result ticks, 61h and 3F4h counts, input value hash, primary
opcode counts and refill counts. The board pair additionally matched
Machine ticks, PC and counters. The route run matched Machine ticks
and PC. CPU ticks alone omit external/event work. Machine tick deltas
in the polling windows were 50,890,588 and 37,761,598. No claim of full
register or memory equivalence. Both widths passed the original native
DOS and pen CRC checks, pause/resume/exit and unchanged input hashes.
No interactive RDP, production, release refresh or full suite in this
research step. Documentation, line endings and actual diff reviewed.
