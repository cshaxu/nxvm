# T594 S30 - Opcode result and descriptor reuse

Status: full dual-width qualification and final publication passed; delivery review pending.
Baseline: S29 accepted at `7cb969eaf`; source baseline remains S28.
Qualified Shared source/test commit: `3ef403e6c`.

## Actual implementation

The reviewed S29 combined design is installed in `cpu_instructions.c` and
`cpu_timing_model.c`. BSF/BSR uses bounded index calculation and timing consumes
the captured result. Far transfers and task routes pass instruction-local
descriptors through existing private operations. No public API, persistent
state, additional cache or App-specific path is added.

Production C is +142/-261 (net -119), including normal multiline
formatting of the index calculation. Existing bit-scan, protected-far and
TSS16 tests gain +51/-4 (net +47). They assert zero-result preservation, 386/AMD
timing consumption, one target descriptor's bytes across direct/indirect far
transfers, and cold TSS16 penalty 34. Existing cache/fault matrices remain the
owner of their broader cases. Both affected manifests are regenerated.

## Qualification so far

Both stable Ninja release trees build and pass the same twelve focused CPU
tests, including bit scan, far/gate/task/return, paging, the full CPU cache
matrix and 486 nominal timing. No tests are replaced or weakened. This is not
the full shared, board, App or integration qualification.

The first x64 build correctly rejected stale S28 PGO counters after function
changes. The original failure receipt and log hash are retained in the evidence;
no warning was disabled. PGO was temporarily unset in the same two stable build
trees for the source comparison, then retrained for the final implementation.

## Fixed-work measurement boundary

The scratch harness executes two million BSF, two million BSR and two million
protected far JMP operations per run. It uses the same Release O3/LTO settings
with PGO disabled. The reference overrides only the two changed CPU objects;
other objects, libraries and harness are identical. Ordering is baseline,
candidate, candidate, baseline on each host width.

The harness compares result digests, computed BSF/BSR ticks, final far CS/base
and exact Accessed-write count. Its far phase does not evaluate the standalone
timing query (that output field is zero); timing qualification for transfers
belongs to the existing focused/full regressions and S29 cold-bus evidence.
Do not call that zero field a measured guest-cycle total.

Both widths complete with equal per-form output across all four runs. Elapsed
seconds for the complete six-million-instruction workload are:

| Host | Baseline first | Candidate first | Candidate second | Baseline last |
| --- | ---: | ---: | ---: | ---: |
| x64 | 3.065 | 2.557 | 2.493 | 2.716 |
| x86 | 3.259 | 2.814 | 2.473 | 3.243 |

The BSF/BSR digests are `6490a458` / `338ecc5d`, with computed costs
`35125000` / `111187500`; far JMP preserves the expected final CS/base and
two million Accessed writes. The raw receipt and source hashes are in
[the machine-readable evidence](t594-s30-opcode-reuse.json). These short windows
show improvement for this workload, not a statistical desktop guarantee.

No Windows desktop latency, physical RDP or all-App qualification is claimed by
this microbenchmark. Final PGO training and configuration passed on both widths.
The formal publisher completed all sixteen EXEs in 676.038 seconds. Their
deployed SHA-256 values match its log, all PE architectures match their release
names, and no tracked non-EXE asset changed. These hashes are recorded in the
machine-readable evidence. Both cached aggregate builds passed, followed by all
716 unit and 48 integration tests on each width. Unit/integration elapsed time
is 327.76/175.32 seconds on x64 and 119.36/164.11 seconds on x86. Each integration
suite includes five desktop-labelled cases and native MIDI output. These are
the registered test contracts, not a new physical RDP or desktop-latency
measurement. Full-suite durations are not throughput comparisons between host
architectures. Final publication after review also passed in 510.008 seconds;
all sixteen final deployed hashes and PE widths match the publisher receipt.
Scoped commits and coordinator acceptance follow this qualification record.

## Actual-change review

The implementation stays within CPU execution and timing. The four duplicate
direct CALL/JMP code-segment validators are replaced by one validator; the
existing code-descriptor load operation owns Accessed writes and hidden-cache
publication. Explicit segment loads still read their descriptor. Gates retain
their distinct destination and stack descriptors. Task entry borrows a captured
descriptor only for the synchronous instruction; backlink and uncaptured target
paths retain their own reads and existing failure order. No pointer escapes,
persistent cache, public interface or alternate executor is introduced.

The timing change consumes the operand/result captured by successful bit-scan
execution. Zero input retains its prior destination policy. The existing cache,
task-switch, paging and far-transfer tests remain the semantic owners; the three
small extensions add destination/timing assertions and actual descriptor-byte
counts rather than replacing those tests with a new framework.

Review corrected leading indentation in two far-transfer branches after initial
publication. Reconstructing the previous indentation reproduces the exact
initial source hash; every line after removing its leading whitespace, and all
line numbers, are unchanged. Final publication followed qualification so the
delivered source and publisher inputs are aligned. This is not a new performance
candidate or a reason to repeat the no-PGO comparison. Existing serial-LTO worker
warnings remain visible; no compiler warning policy was weakened.

## Temporary-output disposition

After both background drivers exited, formal cleanup preview and Apply removed
the owned `build/t594-s30` directory: 71 files / 8,706,089 bytes. The
[cleanup inventory](t594-s30-cleanup.json) preserves file hashes and sizes;
qualification, measured outputs, final artifact hashes and original failure
evidence are retained in this record and its JSON. Stable Ninja/ccache trees,
external inputs and user assets remain untouched.
