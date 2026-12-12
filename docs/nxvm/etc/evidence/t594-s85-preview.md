# T594 S85 - Narrow lexical preview copying

Baseline bdd409af5. [Patch, private scripts and results](t594-s85-preview.json).
Select the measured cpu_instructions.c change for S86 with the S84 bus
guards. Delete the stale decoder copy-range comment next to oldcpu on
integration. Production, manifests and artifacts remain unchanged in S85.

## Read set

The CPU timing owner needs the target lexeme before interrupt entry.
Keep its entire private CPU image, including segment limits, privilege,
translation and exception state. No reordering, reuse across writes,
new instruction cache or second fetch implementation.

- ExecFetchBoundary establishes EIP, linear address, exception, error,
  length and opcode bytes. ExecPrefetch and _s_read_cs consume the same
  window, crossing and legacy wrapping semantics as before. The scan
  uses those bytes and CPU/profile options, including NEC emulation.
- Carry memory_lock_active explicitly. The physical read can reject a span
  or bypass a cache lookup under lock. Initialize private access_timing
  because the linear read takes a data_misses snapshot even for fetch.
  Preview does not publish it. Forced fetch suppresses _kma_record_access.
  No operand, arithmetic, previous opcode or checkpoint copy is needed.
- Keep the execution context from timing_bus_active to the task checkpoint
  and from memory_access_provenance to the end. These preserve live bus
  binding, SMM, preview guards, prefetch bytes and profile options. As
  before, override the two local pointers, suppress diagnostics, set
  preview mode and borrow memory from the owner. No instruction dispatch,
  repeat resumption, completed observation or bus service occurs. Preview
  reads suppress physical writeback and cache fills. Page translation
  still uses the live read-only TLB and does not publish A/D updates.

Source copy sizes measured from the two compilers' layouts, including the
one-byte lock field. On x64, 228 + 380 + 436 + 64 becomes
228 + 1 + (436 - 264) + 64, or 1,108 to 465 bytes. On x86,
228 + 348 + 384 + 60 becomes 228 + 1 + (384 - 248) + 60, or
1,020 to 425. Both clear 96 local bytes. These are source operations,
not cache traffic or a stack allocation reduction.

## Verification

From the repo root restore the scripts under build/t594-s85. Run probe.py,
fixtures.py, compare.py, run.py, pair.py and archive.py with the same
populated release graphs. S75 supplies the no-feedback compiler helper.
S83 supplies the workload and reference observations.

- First fixture linker attempt added a Machine object to CPU-only links
  and failed on unresolved ROM references. Keep the original dependency
  graph and substitute only the CPU object. All 42 fixtures referencing
  preview_lexeme or next_lexeme_components passed per width, covering
  paging, cache, limited fetch, unavailable targets, observation, timing,
  fault/event dispatch, SMM, NEC and debug. No new production test path.
- Each width and variant ran 393,216 cases across eight profiles,
  256 opcodes, 16 following-byte choices and twelve input arrangements.
  These include limited segments, page ends, retained prefixes, failure,
  memory lock and profile-specific modes. All four runs returned
  130,286 failures, 941,119 observed reads and digest 96add3bc6f5b7ff4.
  The digest includes availability, byte and component counts, last
  address and callback counts. Each case checks byte equality of CPU,
  decoder and execution context before and after, and no writes, reported
  faults or instruction deliveries. This is not exhaustive ISA validation.
- All 160 polling cases matched S83. Median host thread cycles per guest
  instruction in the JMP-only control went from 618.9 to 464.8 on x64
  and 948.1 to 888.2 on x86. Mixed x64 loops varied, including IN DX
  increasing from 328.7 to 394.3. Even the 486SX negative controls
  without a preview changed, so do not assign the whole difference to
  this edit.

## Paired check

One process alternates baseline and selected preview functions sharing
one fetch implementation. Four samples per arm, one million calls each.
Median thread cycles per call including fixture checks. No feedback or
LTO for this isolated comparison.

| Profile and target | x64 old / selected | x86 old / selected |
| --- | ---: | ---: |
| Am386SXLV IN immediate | 419.9 / 399.0 | 526.3 / 524.3 |
| Am386SXLV IN DX | 476.0 / 412.2 | 659.5 / 624.8 |
| Am386SXLV JMP | 446.0 / 421.8 | 662.9 / 594.5 |
| Am386SXLV retained IN | 151.1 / 120.0 | 294.2 / 226.3 |
| 80386 IN immediate | 229.3 / 188.1 | 376.6 / 327.0 |
| 80286 IN immediate | 217.5 / 173.1 | 322.3 / 282.7 |

The reduction is structural with favorable paired medians. Small
differences may be noise. No whole-product gain is claimed. S86 must
check actual receiving, both widths, all sixteen artifacts and the full
suite. No private media was used.
