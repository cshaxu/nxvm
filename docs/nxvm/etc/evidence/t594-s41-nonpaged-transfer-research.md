# T594 S41 - Non-paged transfer research

Baseline: S40 `98054972a`; research admission `c8972d030`. This investigation
changes no production source, public interface, test package or release artifact.
It addresses generic execution throughput, not an assumed OB300 mouse multiplier.

## Actual ownership and executed work

CPU logical accesses validate segments and alignment before linear translation.
The ordinary single-page `_kma_physical_linear` path already returns the linear
address and zero paging attributes when paging is disabled. It does not initialize
a translation record, search the TLB or walk page tables in that case. Its body is
inlined into the inspected callers: deleting an imagined function-call overhead
would not be a justified optimization.

The CPU trace entry/block macros are empty. Their exception-check macros are real
control flow and must remain. Physical access owns model-specific bus splitting,
cache/provenance handling and provider invocation. Core owns route proofs,
transactions and device access. Existing direct page routes and optional trace
callback checks already avoid work; this batch introduces no alternative route,
MMIO bypass, provider cache or App branch. S18's callback constraints and S20's
segment-check experiments remain applicable.

The remaining concrete cost is in `_kma_read_linear` and `_kma_write_linear`:
the crossing-page branches have two prepared translation records. Generated
ordinary-access functions reserve space/save registers for that rare branch even
when it is not executed. Separately, the crossing branch initializes both records
and enters both no-op commit functions even with paging disabled.

## Bounded designs

1. Extract one private crossing-page transfer helper, used by read and write.
   Keep prepare-first, prepare-second, commit-first, commit-second, transfer-first,
   transfer-second ordering and every exception check. The existing compiler-guarded
   noinline convention in Core memory keeps its frame out of ordinary access.
   This candidate is +50/-71 lines, net -21, but initially retains redundant
   non-paged translation setup. It is an intermediate experiment, not a delivered
   production optimization.
2. Refine that same helper: initialize physical addresses from the two linear
   spans and attributes to zero; prepare and commit translation records only when
   paging is enabled. Both cases join the same physical read/write calls. This
   applies the already-established single-page non-paging rule to crossing access,
   without another transfer implementation or persistent state.

The second design is safe to skip preparation only because, with paging disabled,
preparation has no provider call: it checks the already-derived within-page span
and initializes a record; commit immediately returns. No guest-visible operation
is removed. Paging-enabled behavior retains both validations before publication,
including second-page faults, A/D updates and live TLB invalidation. Logical
access recording, legacy segment wrapping, physical bus lanes, preview semantics
and the 486 timing tail remain at their existing owners.

The validation-only `_kma_test_linear` is retained: unlike a transfer it must not
read or write the addressed device. Adding an operation mode or calling the new
transfer helper there would conflate different contracts. No public API, state,
thread, clock, recovery path or test framework is proposed.

## Generated code and verification boundary

Both CPU objects are built from the stable Ninja compiler recipes with PGO and
LTO removed, retaining optimization and source warning options. The same existing
fixture objects and dependency libraries link against each CPU object. Production
build trees, configurations and publications are not overwritten.

For the first candidate, x64 ordinary read changes from eight pushed registers
and 168 bytes of stack adjustment to five and 96. x86 ordinary read changes from
120 bytes of stack adjustment to 52 plus four pushes. These are generated-code
facts, not an asymptotic reduction or an end-user speedup. Nested crossing calls
can have a larger peak stack; this is not a universal space-reduction claim.

Seven existing fixtures cover TLB, execution paging, execution bus, cache,
alignment, NEC segment wrapping and bus timing. Original/first-candidate runs pass
on both widths: 28 executions. The refinement requires its own 14 executions.
These are targeted preservation checks, not the complete ISA or repository suite.

The fixed workload executes eight million real CPU instructions per run:
16-bit MOV from memory, INC, MOV to memory, JMP. It uses the existing instruction
fixture; protected mode is entered by its guest bootstrap. No per-instruction
fixture CPU snapshot is copied. Real and non-paged protected mode each exercise
aligned and crossing-word data addresses. Every paired result must match:
34 million guest ticks, zero event ticks, two/four million write callbacks,
final memory value 33920, EIP zero, EAX 33920 and flags 146.

Runs alternate candidate/reference order. A first wall-time screen showed material
host variation; a second screen records native process user/kernel CPU time as
well as wall time. Process CPU time excludes scheduler waits but does not eliminate
frequency/cache/host variation. Results must not be presented as Windows startup,
mouse responsiveness or application-launch measurements.

Initial CPU-time medians expose the tradeoff rather than concealing it: the first
candidate's crossing-heavy loops are about 2-10% slower in this screen, while
ordinary x86 loops improve about 5-8%; x64 ordinary results are small and mixed.
This motivates removing the proven redundant non-paged preparation, not rejecting
all structural simplification or declaring every ordinary access faster.

## Final disposition

Select design 2 for the next implementation S: +59/-71 production lines, net -12.
Design 1 is superseded, not retained as another pending optimization. Its
crossing-only call cost is addressed by deleting the redundant non-paged work.
All fourteen refined-candidate fixture executions pass; all fixed-work variants
match their guest state, ticks and callback counts exactly.

Ordinary read/write object disassembly is identical between the two candidates
on both widths, although separate unpinned runs reported differing times. This
rules out additional ordinary-path instructions as the explanation for that
particular difference; it does not distinguish scheduler/frequency/cache effects
from final linked-code placement. The final screen therefore fixes all three
variants to the same allowed logical CPU (affinity mask 1), alternates their
order and retains two observations per variant/case. No priority or production
affinity setting changes.

| Width and mode | Ordinary access time change | Crossing-word time change |
| --- | ---: | ---: |
| x64 real | +2.7% | -1.2% |
| x64 protected, non-paged | +2.0% | -7.1% |
| x86 real | +1.7% | -2.0% |
| x86 protected, non-paged | -4.0% | -8.4% |

Values compare medians of process user CPU time for refined candidate versus
reference; negative is less time, not a percentage increase in throughput.
Small ordinary-path changes overlap observed variability and are not a claim
that every path is faster. The selected design has a concrete constant-work and
source reduction, smaller ordinary transfer frames, preserved semantics and no
established large regression in this bounded screen. It does not change the
O(1) access complexity or demonstrate faster Windows application startup.

[Exact receipts](t594-s41-nonpaged-transfer-research.json) retain every measurement,
compilation recipe, candidate/object identity, fixture result, probe source and
native CPU-time/affinity measurement driver. The [ready source patch](t594-s41-crosspage-design.patch)
is an implementation design against the frozen S40 source, not an applied Shared
change. No additional architecture, cache, timing downgrade or mouse adjustment
is needed.

Implementation scope is CPU instructions and its manifest. Extend the existing
TLB/translation fixture with one small non-paged crossing read/write case that
checks value and lane/write count for the existing profiles; do not add a new
test executable. Expected test change is about 25-40 lines plus its manifest.
Use existing failure/paging/bus fixtures for the preserved paths. Then perform
the required cached dual-width complete build, unit/integration qualification,
source-matched release PGO and sixteen-EXE publication before delivery. That
qualification belongs to implementation, not to this research-only batch.

The research rechecks all four S40 source/manifest identities, sixteen deployed
EXEs and eleven owner inputs without differences. Physical RDP movement,
Windows launch latency and release-PGO performance were not measured here.
The unpinned and pinned differences are retained rather than reduced to a single
optimistic result; identifying an exact host microarchitectural cause would
require additional evidence and is not asserted.

After native process exit was verified, the real cleanup tool previewed and
deleted the owned scratch directory: 271 files, 66,887,777 bytes. The
[hash inventory and applied result](t594-s41-cleanup.json) preserve ownership and
deletion evidence. Stable Ninja and ccache trees are untouched.
