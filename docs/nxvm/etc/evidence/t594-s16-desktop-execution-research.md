# T594 S16 remaining desktop execution research

## Baseline and observation boundary

The owner identifies Program Manager desktop icon population as the worst
remaining experience and permits automatic acceptance of qualified optimization
batches. This research freezes S15 Shared 677f7dc32 and release e81bc4a18;
admission is c5f850ac7. No production, test, configuration, media or artifact
changes belong to S16. The [receipt](t594-s16-desktop-research.json) preserves
executable/text identities, observations, input-independent algorithm results
and raw-result hashes.

The exact published x64 MyOB300 text section matches its unstripped symbol
image byte for byte. The external probe launches that published executable on
a private, unswitched native desktop using disposable copies of the already
approved card, disk and CMOS. Original input hashes are checked before and
after each run; none of these inputs is committed. The guest stays on logical
processor 2. The final sampler uses processor 3, separate from the guest.

Program Manager's first empty window and the complete Main group are distinct
visual checkpoints. The latter has the established icon digest a28eca09.
Inspection of the captured paused image confirms the complete icons; it is
not inferred from a console marker. The early native-running capture belongs
to the initial 640x400 screen, not the completed Windows desktop. Pause,
resume through the same native window, and product exit zero all pass.

## Account for all threads before selecting a subsystem

All observed thread CPU deltas reconcile exactly with process CPU deltas.
The final focused sampling run records:

| Phase | Process CPU seconds | Execution-thread CPU seconds | Execution-thread share | Execution samples |
| --- | ---: | ---: | ---: | ---: |
| Boot to graphics | 25.562500 | 25.281250 | 98.90% | 1,128 |
| Graphics to Program Manager | 28.703125 | 28.546875 | 99.46% | 1,337 |
| Program Manager to complete icons | 16.546875 | 16.453125 | 99.43% | 737 |

The complete icon checkpoint is at 85.937 wall seconds, Program Manager at
66.750. These are intrusive observations, not a before/after speed comparison.
The sampler suspends the selected thread for 1.263 seconds in total across
3,202 samples, with zero capture failures. Scheduling and cache disturbance
are additional limitations; subtracting suspension does not produce a valid
unprofiled latency measurement.

Earlier sampling attempts are retained, not silently combined. An immediate
post-CreateProcess module query failed before the loader was ready; moving
that query after the actual Running window fixed the external probe. The
first completed all-thread sampler caused 16.60 seconds of suspension and
cannot rank fine-grained costs. A subsequent CPU-increment-selected sampler
reduced suspension to 0.048 seconds but shared a logical processor with the
guest and collected only 67 icon-phase worker samples. The separate-processor
run above supplies the current function-level evidence. These are research
tool changes, not product fixes.

Low CPU consumption in the other threads establishes where process CPU is
spent. It does not prove that waiting or host presentation can never affect
wall latency. Guest video emulation also runs within the execution thread.

## Current source attribution

Instruction pointers are resolved against the exact loaded text base and
matching symbols. Counts are exclusive sampled PCs, not inclusive call-stack
cost. Inlining, padding and nearest-symbol resolution limit precision.

| Icon-phase symbol or group | Samples out of 737 | Current interpretation |
| --- | ---: | --- |
| ExecIns | 61 | Instruction execution and inlined work remain substantial. |
| CPU bus memory read | 35 | Per-lane transaction, policy and routing cost. |
| Machine scheduler advancement | 34 | Guest-clock and attachment work, not host UI. |
| Board keyboard-input adapter | 28 | Repeated endpoint snapshot and ABI conversion. |
| CPU refresh | 24 | Boundary, retirement and interrupt work; not all is a snapshot copy. |
| RTC next IRQ | 23 | Existing alarm reduction remains integrated; no evidence of the old unbounded invalid-alarm search returning. |
| CPU raw bus read | 20 | Guest lane and external-cycle semantics. |
| Board deadline collector | 20 | Multiple device deadlines remain queried. |
| Machine routed memory read, first clone | 20 | Remaining routing cost after S15 proof indexing. |
| Primary timing shape classifier | 16 | Sequential tests of mutually exclusive opcode families. |
| Video capture plus Machine frame conversion | 6 | Low observed sample count; not selected as the primary CPU-cost target. |

The low video count is specific to this image and phase. It does not justify
lowering display frequency, omitting frames, or treating all visual latency
as solved. Memory and device costs remain visible after the previous batches.
The result supports another generic execution optimization, not an OB300 or
Windows-name special case.

## Selected bounded design: primary timing classification

Owner: src/x86-core/cpu/cpu_timing_model.c, existing private
x86_core_cpu_source_timing_primary_shape. This encoding classifier is used by
the primary timing ledger and legacy dynamic-arithmetic evaluation. It must
not be replaced by instruction-handler identity: read/write/register forms
can have different timing rows despite sharing an execution handler.

Keep the initial null/length checks, following-byte availability rule, output
field writes, and current early IMUL/MOV-family tests. Replace only the later
mutually exclusive opcode if-chain with a switch whose cases contain the
existing form-selection bodies. Keep group-extension validation in its case;
keep SETcc's secondary byte and length checks in the 0F case. One classifier
continues to own the encoding-to-form mapping. No new table, cached shape,
decoder, callback, public API or persistent state is required.

This reduces serial classification branches; both implementations remain
constant-time over the fixed x86 opcode domain. It is not an asymptotic
complexity-class improvement. The screened production delta is +36/-34,
net +2 lines in one existing function. The gain is flatter classification,
not fewer source lines. The compiler remains responsible for lowering switch
cases; there is no project-maintained dispatch table beside the classifier.

The first full-switch trial regressed the short MOV mixture on x64 while
improving the others. It is not selected. Preserving the original common
early families avoids changing that route merely to optimize later cases.
Early short probes and a mirror-structure harness are diagnostic only. Final
proof uses the original tagged enum and structure declarations in each
translation unit, separately compiled at O3 without LTO or PGO.

### Equivalence and fixed-work screen

Each host width passes 3,801,088 reference/candidate cases, checking the return
value and all output fields, including fields left partially written on
rejection. The corpus covers every primary and following byte at all fifteen
opcode positions and applicable remaining lengths zero through three, every
0F following/third-byte combination, and null argument behavior. It does not
execute arbitrary encodings as valid guest instructions or invent timing
values for unsupported ones.

Each timed arm makes 100 million classifications. Three rounds alternate arm
order and use the same logical processor, with equal accumulated result
digests. Independent translation units prevent folding both implementations
into the loop. Process-cycle medians change as follows:

| Synthetic mixture | x64 | x86 |
| --- | ---: | ---: |
| MOV families | -0.10% | +2.79% |
| ALU families | -8.68% | -8.44% |
| Control encodings rejected by this classifier | -25.55% | -14.45% |
| Mixed encodings | -8.29% | -1.87% |

The x86 MOV result and all raw rounds remain in the receipt; no uniform gain
is claimed. The modest increase does not override the demonstrated reduction
in the later cases, but must remain visible in implementation qualification.
These synthetic distributions are not the measured Windows instruction mix.
The classifier's 16/737 desktop samples also prohibit presenting its local
percentage improvement as a whole-emulator speedup.

## Similar-path dispositions and counterexamples

| Candidate | Decision and reason |
| --- | --- |
| Whole classifier replaced by a full switch | Superseded by the retained-early-family design; early short MOV regression must not be concealed. |
| Timing evaluator priority and shared prefix scans | Retain in this batch. The string evaluator clears repeat state on non-string paths, and fallback evaluators can set unallocated/form state. Skipping calls requires a complete side-effect/priority proof, not a second opcode table. |
| Nonpaging memory fast path | Already exists in _kma_physical_linear. Do not add a duplicate shortcut or claim that all protected-mode reads perform a page walk. Cross-page preparation must validate both halves before commit. |
| Wider ordinary data reads | Not admitted. Am386SXLV's word/byte lanes, traces, SMM/cache policy, MMIO and external waits are observable. Existing proven prefetch spans do not authorize wider data transfers. |
| More page-proof entries | S15's indexed proof owner is retained. No new sequential cache or speculative provider acceptance is introduced. |
| KBC snapshot reuse across deadline and advance | Not admitted without a new scope proof. Keyboard repeat, BAT/response consumption and callbacks can change between these calls; a persistent snapshot would duplicate live state. The existing S3 local reuse remains. |
| Blanket deadline caching or deferred device advancement | Not admitted. I/O, DMA, IRQ, register writes and callbacks can invalidate the result. Prior rejected cutoff/guard experiments remain in the candidate ledger. |
| Full entry checkpoint removal | Retain exception-restart and Debug ownership. CPU refresh samples are not proof that copying alone dominates. |
| Video-frame throttling or product-specific bypass | Rejected as a response to this evidence. It changes experience or architecture without addressing the observed execution cost. |

These are dispositions for this research batch, not claims that no future
generic optimization exists. Further admission needs new cost/contract
evidence rather than reopening a rejected patch by name alone.

## Implementation receiver and verification obligations

The next S receives only the selected classifier change and its source
manifest. Estimated tracked production +36/-34; no test API, new executable
or permanent exhaustive mirror of the old classifier. Reuse current timing
ledger, preview, protected control/IO, repeat, legacy-profile and 486 fixtures.
The independent finite differential proof above complements those actual
execution tests; it does not substitute for them.

Before publishing, inspect the actual diff against the screened candidate,
verify both widths' X86 Core cases, then run the required cached full unit and
integration groups, refresh compatible PGO data and publish all sixteen
current-version EXEs. Compare actual released desktop receiving only after
this accumulated batch is ready. Retain guest ticks, timing-origin/form
semantics, final frame and lifecycle behavior. Do not claim desktop throughput
improvement merely because the classifier benchmark passed.

No native x86 Windows latency, physical RDP input, Word/Excel operation or new
full-repository release qualification occurred in S16. Those are not required
to accept this documentation-only research. Original media, production and
sixteen artifacts remain unchanged. The S16 scratch corpus transfers only to
the immediately following implementation receiver for reproduction; it keeps
its existing 2 GiB/60-second fixed-probe and 330-second native-run budgets and
must be archived and cleaned when that receiver finishes.
