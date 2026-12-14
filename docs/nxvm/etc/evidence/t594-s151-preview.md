# T594 S151 - Preview work at control transfer

[Measurements, check digests and selected source diff](t594-s151-preview.json).
Baseline eef0d7b1e. Research under build only. No production changes,
artifact refresh or new desktop claim.

## Decision

At the timing boundary the decoder already knows the expected sequential
linear address from _kdf_skip. ExecPrefetch discards a range on mismatch,
even if the target still lies within its bytes. Preserve that behavior.
The timing calculation needs the target length on 286 and component count
on 386 before any asynchronous entry. The captured observation also feeds
optional diagnostics. Never adopt preview state for real execution.

Reproduce the [S149](t594-s149-costs.md) fixed firmware prefix to 7C00h.
Same S106 hashed overlay media, real integration bindings and standard
readback. Private Release GCC -O3 without feedback for instructions,
memory, machine loop and timing. Widths on distinct affinity masks
(4 x64 and 64 x86). Check linear PC and ticks every 65,536 refreshes
and at exit, plus the timing tuple digest across all selections.

| Target | Retained | In range, wrong expected PC | Outside or invalid | Additional byte reads |
| --- | ---: | ---: | ---: | ---: |
| My5170 | 316 | 138,836 | 421,470 | 5 |
| MyDeskPro386 | 4,929,716 | 4,809,565 | 2,842,742 | 99,630 |

All extensions came from retained ranges. Count reads, not instructions.
Thus at least 4,830,086 DeskPro previews can finish before setting up
the private fetch context. At most 316 My5170 previews can benefit.
No reliance on physical RAM identity or a persistent cache.

Sample one region per call with probability 1/32 per region (high bits
of S149 LCG). RDTSCP histograms capped at 4095, subtract matched empty
samples after trimming top one percent. Counts store calls, mismatches,
initial faults, successful scans, total length, extension reads, then
retained sample count and sum for empty, setup, prefetch, scan including
continuation and combined regions. Each cost row omits the empty pair.
These estimates include instrumentation and are not additive.

| DeskPro x64 / x86 TSC units | Prepare | Prefetch | Scan | Combined |
| --- | ---: | ---: | ---: | ---: |
| Retained | 12 / 91 | 9 / 17 | 54 / 71 | 133 / 253 |
| Wrong expected PC | 13 / 110 | 175 / 229 | 79 / 107 | 353 / 555 |
| Other | 13 / 108 | 179 / 237 | 67 / 102 | 346 / 549 |

On My5170 most calls fall in the last row (113 / 114 prefetch,
45 / 129 scan). Omit its retained cost inference, with fewer than
eleven samples in each retained bucket.

## Design review

- Trial B shares a retained-window predicate. Directly scan eligible
  bytes before constructing the [S85](t594-s85-preview.md) private
  fetch state. A partial retained instruction entered the slow path
  and repeated a failed scan. On the single-byte IN fixture, old/B
  medians were 187.62/251.60 x64 and 303.12/364.31 x86 cycles.
- C skips rescanning the known suffix, but still tests the prefetch
  condition twice on misses. The same fixture measured 216.91/226.83
  and 406.45/406.77 cycles in separate pairs.
- D returns the available length once to both actual and preview
  fetch. A valid nonempty suffix is borrowed from the existing buffer.
  Failure to scan it copies it through ordinary prefetch, then extends
  at the next byte before rescanning. Zero means refill using the
  same segment, page, profile, privilege, lock, translation and bus
  checks. A failed refill cannot set available. The next real fetch
  makes its own decision. No new host callback, guest state, lookup
  table, exception handling or cross-instruction proof. Only the private
  instruction unit changes.
- In the isolated x86 D image, the split entry saved registers,
  released a 36-byte frame and tail-jumped to ExecPreviewFetch.
  The latter reserved 0x4324 bytes via the compiler stack probe.
  There was no second probe in the caller. The wrong-PC case rose
  from 284 to 319 cycles and in a quiet repeat from 260 to 326.
  E keeps the available-length proof but folds the slow fetch back
  into the public function. The equivalent pair measured 260 to
  267. Layout changes may contribute. The assembly does not isolate
  the cost of individual instructions. Prefer E (+43/-25), retaining
  the original stack allocation even on hits.
- Both modes share one lexeme scanner including the NEC emulation
  length rule. No product or ROM predicate. Inspect the generated
  CPU unit with the retained strict policies again before release.

## Differential checks

Extend the S85 comparison to 21 layouts, eight profiles, 256 opcodes
and 16 following-byte choices, 688,128 cases per arm and width.
Include mismatched expected addresses, retained nonzero offsets,
invalid and empty ranges, incomplete bytes, differing backing bytes,
transfer failure, segment and page edges, memory lock, reset fetch,
SMM and NEC emulation. Compare a digest of success, availability,
byte/component counts, last address, observation/reset counts and
ordered read metadata (address, width, provenance, observe-only flag,
reset and cache control). Check CPU, instructions and execution context
bytewise unchanged and no delivered fault, write or retirement.
Original, B, D and E match f1ce7808d5bdcfce with 173,683 unavailable
cases and 1,271,581 observations per arm. These fixtures do not
establish every paging, interrupt or self-modification scenario.

## Paired and machine evidence

Use the [S85 harness](t594-s85-preview.json) extended to ten cases,
alternating one million calls per arm four times each within one
image. Same fetch helper for both arms. Measure median thread cycles
per call. Raw records list case, variant (1 old, 0 trial) and cycles.
paired, contrast, single, quiet and flat denote B, C, D, serial D and
serial E respectively. Early micro probes overlapped private machine
trials. Compare only within a pair. Serial E results:

| Case | x64 old / E | x86 old / E |
| --- | ---: | ---: |
| 0 Am386SXLV IN immediate | 428 / 445 | 464 / 455 |
| 1 Am386SXLV IN DX | 383 / 392 | 454 / 469 |
| 2 Am386SXLV JMP | 388 / 392 | 442 / 457 |
| 3 Am386SXLV retained | 123 / 86 | 161 / 73 |
| 4 386 refill | 221 / 221 | 327 / 356 |
| 5 286 refill | 190 / 218 | 279 / 259 |
| 6 386 retained | 118 / 76 | 169 / 79 |
| 7 386 wrong expected address | 215 / 215 | 260 / 267 |
| 8 386 partial suffix | 254 / 252 | 286 / 291 |
| 9 386 retained at offset three | 122 / 80 | 176 / 70 |

Cold 286 x64 and 386 x86 refill results need checking against real
firmware. The hot cases consistently save work across the shapes.
The trial removes neither the cost of a real bus read nor the need
to account for its effects.

All machine arms matched survey progress and timing digests. In the
JSON, arms is the preliminary original/B ABBA (BAAB x86), final
is the original/D pair, flat is the original/E pair, reverse is E
first on x86 alone. Values are thread cycles then elapsed ms. Initial
B, D and E runs used both widths, with some early compiler and micro
activity during B. Compare within runs only. The following full-unit
builds contain E and no measurement of individual previews.

| To boot sector | Original / E ms | Thread cycles change |
| --- | ---: | ---: |
| My5170 x64 | 12,563 / 12,125 | -2.9% |
| My5170 x86 | 17,219 / 17,860 | +3.1% |
| DeskPro x64 | 46,969 / 45,500 | -3.2% |
| DeskPro x86 | 61,453 / 62,640 | +0.8% |
| My5170 x86 reverse | 17,563 / 17,969 | +3.4% |
| DeskPro x86 reverse | 60,688 / 65,578 | +5.5% |

An x86 disassembly check found the ordinary ExecInit symbol at
15d30h in the original object and 40880h in E. Only E calls the
out-of-line observation copy there. This does not prove the call
executes in this workload. Keep the complete binary comparison
separate from function-level attribution.

Two further x86 controls:

1. In one image per product, use a startup switch for old or E
   preview, sharing E's ordinary fetch (same). My5170 decreased
   16,719 to 16,078 ms while DeskPro increased 61,485 to 70,297 ms.
   Run-to-run variation can persist with the same binary.
2. Restore the single-argument ordinary fetch, retaining a shared
   predicate but rechecking it on preview refill (local, F). My5170
   rose 24,781 to 25,844 ms and DeskPro 85,484 to 94,422 ms even
   as both thread cycle totals fell. Do not select the extra check.

## Within-boot attribution and selection

In a single executable per width and App, call exactly one version per
preview according to the high bit of the same LCG. Both versions use
the same prefetch function, host placement and guest stream. No second
read of any guest instruction. Measure the entire preview call with
RDTSCP including selection overhead. The mix fields are category, arm
(0 baseline, 1 E), calls, successes, retained count, trimmed sum and
untrimmed sum. Trim by category and arm as above and weight means by
the actual total frequency of each category. These numbers are not
comparable to the separately instrumented sample costs.

| Mean TSC units per preview | Original | E | Difference |
| --- | ---: | ---: | ---: |
| My5170 x64 | 416.9 | 421.0 | +1.0% |
| My5170 x86 | 657.7 | 622.7 | -5.3% |
| DeskPro x64 | 466.2 | 433.0 | -7.1% |
| DeskPro x86 | 703.8 | 623.2 | -11.5% |

DeskPro x86 retained calls fell from 480.5 to 264.4. Wrong-PC
refills cost 853.0 versus 855.7. This separates a local improvement
from the standalone x86 slowdown. Timing probes perturb code and
branch history. They do not establish the full cause of the latter.

Select E for S152. Its single eligibility calculation and avoided
copies are concrete. No claim of faster end-to-end startup. Verify
the complete receiver, including x86 Setup and CPU cost, rebuild
feedback for the changed CPU unit, and investigate meaningful losses
before delivery. Reconstruct the candidate from the diff against
the pinned source and verify the inline.c digest. No production
build, publication, full suite, RDP or interactive testing in S151.
