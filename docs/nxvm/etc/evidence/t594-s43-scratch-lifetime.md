# T594 S43 - Instruction scratch lifetime research

Baseline: `608a2e825`, including the qualified S42 CPU. This is research into
shared execution work, not a mouse gain adjustment or a Windows speedup claim.
Production source, test corpora and all publications remain unchanged.

## Frozen batch and ownership proof

| Subject | Current ownership / consumer | Disposition under investigation |
| --- | --- | --- |
| bit | Only production reads are `_kaf_calc_SF`; `_kaf_set_flags` reaches it after arithmetic macros, shift, CMPS/SCAS, DAA/DAS, AAM/AAD or double-shift assign the actual width. Invalid widths return through the existing exception checks. | Entry zero is redundant; keep each real producer. |
| opr1 | Arithmetic macros assign masked operands; multiplication/division record actual inputs before flags/timing. CMPS/SCAS explicitly initialize before narrow memory writes. Bit scans store the actual source before the timing consumer. | Entry zero is redundant; retain CMPS/SCAS local initialization. |
| opr2 | Binary arithmetic and shift/rotate define the source/count; INC/DEC use one, NOT zero and NEG the original destination. Bit macros assign the bit mask. CMPS/SCAS own the narrow-read clearing. | Entry zero is redundant; keep local producers. |
| result | ALU macros, shifts, rotates, multiply/divide and bit operations define the full field. Group dispatch and NEC emulation consume those helpers' results. Zero-count SHLD/SHRD skip the result writeback; zero-source BSF/BSR skip both writeback and result-dependent timing. | Entry zero is redundant; keep guarded result consumers. |
| udf | Per-instruction undefined-flags qualification mask is accumulated and inspected by existing shift/rotate/NEC tests; NEC flag commit clears subsets. It is not a second architectural EFLAGS value. | Retain reset and current qualification semantics. Removing the entire mask is a different contract/test change, not needed here. |
| opcodes | Fetch replaces the valid prefix, while fault snapshots, completed observations and Debug observation copy the full fixed array. Timing reads also require their existing length/zero assumptions. | Retain clearing. Deleting it alone would leak prior instruction bytes; changing all publication/partial-decode consumers is outside this minimal candidate. |

The source inventory records six subjects across CPU execution and timing.
Address-taking of operands occurs in CMPS/SCAS, whose local clears must remain
for every REP iteration. No reader of bit/operand/result scratch is exported in
the public Debug observation. Private test readers are reviewed separately.
Architectural entry and task-switch checkpoints remain untouched.

The main refresh path selects instruction timing only after successful execution:
`instruction_fault_delivered`, `instruction_wait_stall` and `stop_requested`
exclude operand-based retirement timing. Exception entry and restart retain their
existing owners. Arithmetic flag helpers cannot be reached after a failed
producer because their callers preserve `CPU_TRACE_CHECK_RETURN`.

## Two bounded designs

1. Remove only bit/result entry zeroing: production design +0/-2.
2. Remove bit/opr1/opr2/result entry zeroing: production design +0/-4.

The second subsumes the first; it does not add a cache, validity flag, branch,
public interface, executor or timing model. Neither design is applied to src.
Each also has an intentionally poisoned scratch-only variant, which writes
nonzero sentinels instead of zero at instruction entry. This tests for hidden
reads; it is not production code and is not performance evidence.

## Completed bounded validation

The existing CPU fixture objects and libraries are reused with freshly compiled
instruction objects using the recorded production optimization/section flags,
but no PGO and no LTO for the changed instruction translation unit. This is not
a claim that an entire product is built without PGO. Fixture assertions remain
active in the existing test objects. No permanent test target is added.

The initial two-field design and poison variant passed nine existing fixtures on
both widths, including the baseline: 54 executions. The complete four-field
variants expand to sixteen fixtures with their baseline comparisons: 132 total
fixture executions, zero failures. Source/operand observations and timing
assertions remain those of the existing fixtures. The [receipt](t594-s43-scratch-lifetime.json)
retains commands, outputs, hashes and the exact research drivers.

The first fixed-work screen preserves instruction count, memory result, register
state, flags, writes and guest ticks across both widths and real/nonpaged
protected modes. Its mixed timing results require further investigation rather
than either a speedup claim or automatic rejection. The only changed text
section size is ExecBoundary: x64 912 to 880 bytes, x86 896 to 832 bytes. Actual
removed stores are three on x64 and seven on x86, covering 28 scratch bytes.
A scratch-only padding experiment restores that section's old length to isolate
movement of subsequent linked functions; this padding is not a production fix.

## Planned implementation receiving

If the complete design is selected, remove exactly the four entry assignments,
update its manifest and strengthen existing ALU/CMPS/SCAS cases with nonzero
initial scratch. Do not add a test executable or permanently poison the shared
fixture for unrelated tests. Required receiving includes cached full dual-width
qualification and sixteen published artifacts. Actual Windows launch and pointer
responsiveness need separate accumulated-release evidence, not extrapolation
from this short loop.

## Placement investigation and selection

The 32-run initial screen had mixed timing, including slower real-mode cases.
A 48-run padding screen preserved all outcomes but still had substantial
within-variant variation. A further 36-run screen added native process cycle
accounting and equal-length NOP substitution at the original store sites.
Those diagnostic objects are not deployable designs. The final eight-run
x86 real-mode crossover isolated the remaining address-layout effect:

| Variant | Native process cycles, two runs (billions) | Linked function addresses versus baseline |
| --- | --- | --- |
| Baseline | 4.010, 3.901 | Reference |
| Four-field source reduction | 4.727, 4.650 | 938 changed |
| Same reduction, old section length restored after the function | 3.748, 3.771 | All unchanged |
| Equal-length NOPs replacing original stores | 3.744, 3.838 | All unchanged |

The corresponding x64 linked-address inventory finds 926 changed functions
without padding and none with either layout control. Only ExecBoundary changes
text-section size. Thus the unpadded synthetic regression cannot be attributed
simply to fewer memory stores: restoring external code placement while retaining
the deletion reverses the measured x86 effect in the same crossover. This is
specific evidence of layout sensitivity, not identification of a particular
cache or branch predictor mechanism. Earlier mixed observations are retained.
Do not claim a universal 5% speedup or discard the unpadded regression.

Select the complete four-field design; the two-field design is superseded.
Keep the original instruction-local producers, undefined-mask reset and decoded
byte clearing. The exact [source design](t594-s43-scratch-design.patch) removes
four lines, writes 28 fewer scratch bytes per reached boundary, and adds no
state, branch, function, interface or layout padding. Actual src/test changes in
S43 are zero. C storage layout and every existing public interface are unchanged.

S44 is the bounded implementation receiver, not yet admitted by this research
record. It must qualify the real source reduction in its actual receiving
build, including the known unpadded synthetic regression, before publication.
Use the existing finite Windows receiving checkpoints after accumulated
source-level qualification, with PGO assessed separately. If that real receiving
comparison regresses materially, S44 remains open to diagnose the resulting
layout; do not silently deploy padding, alter guest timing, or erase this record.
The retained benefit is structural work reduction; whole-product benefit is
still unproven.

## Review and boundaries

All 31 recorded source/manifest/artifact/owner-input hashes from the S42 receipt
remain unchanged, including sixteen EXEs and eleven INI/CMOS inputs. No source,
test package, manifest or publication was changed by this research. The scripts
only create isolated objects and reuse stable cached test/library inputs.
The 124 fixed-work executions preserve the expected results and guest ticks;
they do not replace full receiving qualification or physical RDP input testing.
Two research harness errors were corrected before their respective measurements:
a concurrent JSON read and an incorrect native cycle API name. Neither was a
production failure or a silently ignored fixture failure.

The all-subject sweep has a disposition for each of the six frozen subjects;
there is no unexplained default-value removal and no architectural-checkpoint
change. The final coordinator review must inspect the actual documentation and
exact patch, verify gates, clean owned scratch after native jobs exit, and push
this complete research delivery before recording acceptance.
