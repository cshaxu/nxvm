# T594 S77 - Read-only physical route masks

Source 44aa15b13. [Exact scripts, patches and controls](t594-s77-routing.json).
Select records.cycles.patch (guard, +13/-12) for S80 in
src/x86-core/machine/memory.c. No production or artifact change in S77.
Check the candidate source SHA-256 against records.cycles.contract
before integration. Do not stack the intermediate patches.

## Ownership and correctness

[S76](t594-s76-polling.md) found that cache-fill probes ignored an
existing two-page registration index. A null mutation destination means
no replacement on a miss. It does not invalidate the frozen page keys.
Move the hit test to route_candidates, reuse it from classify_page,
and leave mask construction and publication in index_page. Cross-page
and unfrozen requests retain all providers. A read-only miss makes no
writes. The initial classified page already has frozen mappings and a
page-aligned start. Mutable callers always supply this RAM's own data.

The raw provider check and selected RAM aliases precede the indexed
search. The key uses the decoded address, including A20. Registration
order determines bit rank, not registration array index. Reordering
and removal clear the keys in memory_order_devices. Relocation clears
both keys in update_memory_device_range. No data, acceptance, failure,
permission or instruction byte is cached. A previously unsupported
provider may accept the next identical request.

The additional guard skips a provider starting after the first byte
only if no partial-claim report was requested. Otherwise a one-byte
overlay halfway through a word can still force a split. Avoid reading
cpu_only on a CPU access. Do not change locked access, CRTC, BIOS,
ports, guest ticks or cache-line eligibility. Both public inspection
and CPU fill proofs use the same read-only resolver. Existing memory
registration smoke covers mutable access, split and live prefetch.

## Evidence

Run the archived files from a scratch folder under build with repository
root as working directory. In order run run.py, compare.py, single.py,
early.py, refine.py, precision.py, cycles.py, reverse.py and archive.py.
Use bench.c beside them. The archive initially passed a path to a byte
hash function after writing the file. The corrected archive was rerun
and independently hashed. No measurement was rerun for that correction.

Both Release GCCs used the cached target graph without feedback for
memory.c. The existing registration smoke linked the replacement object
before the cached archives and printed CORE-MEMORY-DEVICE:OK for each
of the seven builds per width including baseline. The focused programs
compiled the actual source into their harness without LTO or PGO.
Synthetic reads call query functions, not real device I/O.

- Every build matched 384,000 request groups and trace fc1c82a36c382670
  per width. The extended baseline, reuse, order and guard checks matched
  768,000 groups and trace 5970a39e2335c9e0. This includes duplicated
  requests with changed acceptance, decline, terminal error, partial
  replacement, CPU-only, raw, fallback, selected aliases, 1/2/12/64
  providers, A20, crossing spans and removal with key invalidation.
  Every group checked read-only state byte-for-byte. Trace digest inputs
  include results, callback arguments, failure notifications and, in the
  extension, partial decisions. These are bounded comparisons.
- On a warm page with one intersecting provider ranked last, the decoded
  search visits one instead of N providers. The preceding ordinary-span
  test can still scan N entries. No whole-operation constant-time claim.
  Applying sparse enumeration to that separate scan (both) worsened the
  cold 64-provider x64 test. A singleton special case (one) added code
  without fixing cold cost. Early end filtering (early) relies on a
  nonwrapping endpoint. Guard avoids that reliance and keeps partial
  claims visible. The query-only variants reuse and order still visit
  CPU policy checks on providers starting too late in a cold lookup.

## Host cost

Each cell shows baseline to guard median thread cycles per query over
eight samples of 300,000 fill probes on mask 4. The matrix places the
only matching device last. It accepts the first byte but declines caching.
Cold means no writable operation primes the page, even between queries.
Warm 1 and 2 refer to the two key positions. QueryThreadCycleTime
includes harness work. Cycles and reverse use identical binaries and
matched result digests. Earlier clock and wall screens are archived
separately. Absolute timings vary with host load.

| Width | Providers | Cold | Warm 1 | Warm 2 |
| --- | ---: | ---: | ---: | ---: |
| x64 | 2 | 54.0 to 60.4 | 50.4 to 49.3 | 49.2 to 47.2 |
| x64 | 12 | 93.0 to 91.5 | 95.7 to 61.1 | 87.6 to 62.3 |
| x64 | 64 | 424.9 to 286.0 | 397.4 to 137.1 | 411.2 to 125.8 |
| x86 | 2 | 113.7 to 112.6 | 103.1 to 98.4 | 94.0 to 104.5 |
| x86 | 12 | 217.2 to 183.4 | 206.6 to 145.6 | 198.2 to 141.8 |
| x86 | 64 | 852.9 to 684.8 | 880.2 to 371.2 | 857.0 to 360.7 |

The 2-provider cold x64 and second-slot x86 medians increased by
6.4 and 10.5 cycles. A read-only miss now checks keys before fallback,
and skipping one provider can save very little. Small cases varied
between orders. No claim that every case improves. At 64 providers
the order variant still took 515.7 versus 432.9 on x64 cold in the
first cycle screen. Moving address rejection ahead of eligibility
reduced this to 294.1 in the same screen. This is an observed workload
effect, not a claim about individual pipeline stalls.

S80 must retain the narrow-overlay and changing-provider regressions,
compare fixed guest state and ticks without feedback, and separately
qualify the combined release. No real boot, interactive desktop, full
suite or application gain claimed in this isolated step.
