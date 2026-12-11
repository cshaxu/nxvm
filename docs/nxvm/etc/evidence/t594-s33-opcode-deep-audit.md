# T594 S33 - Opcode and form-specific implementation audit

Status: research accepted; no production or artifact change. Baseline `49c3f199e`.
Final dispositions and verification boundaries: [closure review](t594-s33-closure.md).
The entries below preserve the investigation sequence; later dispositions supersede earlier leads.

## Inventory reconciliation

The existing S29 512-slot inventory matches the current Intel dispatch mapping:
256 explicit primary slots and 89 explicit 0F slots, with the remaining 0F
slots using the undefined default. The [reconciliation receipt](t594-s33-opcode-reconciliation.json)
records the exact instruction source hash and the nineteen group entry owners.
This is lexical reconciliation, not execution-admission or ISA correctness proof.

The first scanner deliberately recognized only unconditional handlers and
therefore reported primary 66/67 as missing. Source review confirms conditional
dispatch: Intel uses operand/address size prefixes, V30 uses FPU_ESCAPE. The
scanner now records both paths explicitly. No production defect follows from
that scanner omission. The Intel inventory is unchanged; NEC remains a
preservation boundary, not silently certified by the Intel review.

## Form expansion in progress

Nineteen INS_* group entries require deeper review. Their extracted numeric
case labels include nested width/profile switches and are not yet a normalized
ModRM suboperation matrix. The next review must distinguish those dimensions,
register versus memory access, privilege, width/sign extension and failure
publication order before assigning a disposition.

Initial source inspection confirms that group 80 prepares ModRM, immediate and
read access once, but uses read-modify-write for arithmetic/logical suboperations
and read-only for CMP. Those paths cannot be merged by removing the write-access
distinction. The existing arithmetic macro's 12/20 selectors represent sign-
extended immediate forms with 16/32-bit arithmetic; they are not new hardware
operand widths. A generic width table must preserve that distinction and the
existing flag consumer. These are retained semantics, not a selected optimization.

The complete manual/form audit, generated-code review and screened designs are
still outstanding. S29's existing optimized mechanisms and rejected candidates
remain authoritative prior evidence; this record does not restart their work
or claim that no remaining optimization exists.

## Primary sources and scalar-stack lead

The existing external 1979 8086 family manual, 1985 80286 PRM, 1986 80386 PRM
and 1992 486 family PRM were extracted read-only. The
[source receipt](t594-s33-manual-sources.json) records original and extraction
hashes. Originals remain in the existing manuals-nxvm/cpu archive; extracted
text is temporary research material, not committed. An initial invocation used
an incorrect Poppler path and exited before extraction; the corrected local
tool completed all four sources. This was a research-tool setup error, not a
product failure.

80386 PRM printed pages 17-131/132 specify PUSH's operand/stack-width behavior,
the old ESP source value and stack/page exceptions. Current `_kec_push` calls
`_s_test_ss_push`, computes the destination, and calls `_s_write_ss`; the latter
re-enters logical address/alignment/translation handling. `_s_test_ss_push`
also has whole-frame callers in CALL and interrupt paths, so deleting that
helper or replacing all callers would not be a valid optimization.

The bounded lead is whether the scalar push owner can avoid a duplicate access
probe while retaining the explicit protected-family underflow rule, cross-page
failure atomicity, page-table side effects, stack-pointer publication and guest
timing. The write path already prepares both translations before a split write;
that observation alone does not prove equivalent ordering for every profile.
This lead is unresolved, not selected. It needs caller/failure analysis and a
matched existing stack/paging regression experiment before a concrete design
can be accepted. Whole-frame preflight remains a distinct responsibility.

### Initial scalar-stack experiment

The [scratch design](t594-s33-scalar-stack-experiment.patch) removes the scalar
owner's `_s_test_ss_push` call and retains its two width-specific underflow
checks before the unchanged logical write. Whole-frame callers and the helper
remain untouched. This is +6/-1 in an uninstalled source copy, not a production
change or an accepted timing alteration.

Both reference and candidate override the real instruction object using the
existing Ninja compiler recipe with PGO and LTO removed from that object.
Existing test objects and unchanged CPU/FPU archives are reused. Eleven existing
tests pass for each arm and architecture: GPR push/pop, immediate push, flags,
PUSHA/POPA, FS/GS, legacy segment stack, V30 stack, execution paging, execution
fault events, protected far transfers and 16-bit task switching. All 44 runs
passed; see the [screen receipt](t594-s33-stack-screen.json). No build tree,
production source, manifest or released EXE changed; all sixteen release hashes
still match S32.

These tests establish preservation of their existing assertions only. The
experiment has not yet proven equal fixed-work retirement/ticks, complete
page-table side-effect ordering or a stable throughput gain. Those remain
required before selecting this candidate; the test count is not a replacement
for that analysis. Scratch logs and source remain owned by active S33.

### Fixed-work scalar-stack screen

The [fixed-work receipt](t594-s33-stack-work.json) records eight executions:
reference/candidate/candidate/reference on each host width. Each execution uses
the existing CPU instruction fixture and real protected-mode bootstrap, then
runs three million PUSH AX / POP BX / JMP instructions for each of 286, 386 and
486SX. Every arm finishes with EIP 0, ESP 32768 and BX 4660. Guest ticks are
respectively 16, 14 and 13 million; write counts also match exactly. This covers
protected 16-bit, non-paged scalar stacks, not all stack forms or paging.

x64 reference runs took 3.523/3.508 seconds and candidate 3.602/3.484 seconds;
x86 reference took 4.986/4.910 and candidate 5.007/4.951 seconds. There is no
demonstrated throughput improvement in these short screens. The instruction
override and probe are compiled without PGO/LTO, but unchanged archives are
reused from the existing release tree: this is not a fully rebuilt non-PGO
performance qualification. The result supports this scenario's final-state and
tick equivalence, not a production selection or a measured desktop gain.

The first script completed x64, then failed to recognize the prefixed x86 GCC
executable name. The script now reads the exact compiler name from CMakeCache;
only the unexecuted x86 branch was resumed. Both processes have exited. No
production source, existing test source or release artifact was changed.

### Additional bit-immediate decode lead

`INS_0F_BA` reads ModRM through `_s_read_cs` to classify BT versus modifying
bit operations, then `_d_bit_rmimm` calls `_d_modrm` and reads that byte again.
The helper's `write` parameter is unused in its body. Its five callers already
select the real read-only or RMW access after decoding. A possible single-owner
design is to decode once, classify using the decoded `cr`, and remove the unused
argument from this private helper and its callers. No public contract is needed.

This is a source-confirmed duplication, not yet an accepted patch. Before
selection, verify prefix/LOCK admission, instruction fetch side effects, immediate
and displacement faults, and invalid suboperations. In particular `_s_read_cs`
can reuse prefetch data, so two function calls must not be reported as two
physical bus reads without evidence. Existing BT-family and timing tests should
be reused; the Intel encoding and exception comparison remains outstanding.

### Group responsibilities and bit-decode screen

The [group review](t594-s33-grouped-opcode-review.md) now explicitly maps all
nineteen owners to ModRM suboperations and preserves width, access, privilege
and publication distinctions. It records existing constant-work shift/rotate
arithmetic as already implemented, not a new optimization. In particular POP's
delayed destination EA and system-instruction privilege ordering prevent a
blanket removal of all initial ModRM peeks.

For BA, 80386 PRM pages 17-29 through 17-36 confirm /4 BT and /5-/7 modifying
forms, operand widths and bit-index semantics. The isolated
[candidate patch](t594-s33-bit-decode-experiment.patch) is +7/-14 in
`cpu_instructions.c`: remove the unused private helper parameter and its five
call arguments; decode BA once and classify read/RMW from `cr`. No public
interface, state, helper or dispatch path is added.

Five existing regressions passed for each reference/candidate arm and host
width (20 runs): bit operations, legacy LOCK, signal/prefetch, execution paging
and fault events. The bit test covers illegal /0-/3 register/memory forms and
both operand widths on 386/486, asserting no operand read or write on rejection.
This is preservation evidence, not proof of every malformed fetch sequence.

A second instrumented fixture screen runs 32 normal forms per executable:
386/486, 16/32-bit operands, register/memory destinations and /4-/7. Reference
and candidate match on all four host/arm executions: final IP/AX/memory/CF,
fetch/data access counts and ticks. See the
[screen receipt](t594-s33-bit-decode-screen.json). Existing prefetch reuse means
the eliminated internal read is not an eliminated physical read in these cases.
The structural benefit is removing repeated checking/copying and an unused
argument, with no measured throughput claim.

Before implementation admission, finish non-prefetched instruction-read failure
and boundary ordering review. The unchanged release archives were reused, so
neither screen is a whole-program non-PGO benchmark. The candidate remains in
scratch; no production, manifest, existing test or EXE has changed. S33 remains
open for the complete opcode/form audit rather than closing on this one lead.

### Non-prefetched BA boundary evidence

The [boundary receipt](t594-s33-bit-boundary-screen.json) adds 56 cases per
host/arm: instruction starts at 0xFFE so its ModRM is outside the page-limited
initial prefetch, with register/memory /4-/7 on 386/486 and optional bus failures
at ModRM, immediate or displacement. All four executions exit successfully.
Across each matched pair, architectural outputs and failure fields agree;
failed instruction reads publish no destination write. These are synthetic bus
I/O failures, not page-permission faults or a full board experiment.

Forty cases per host remove one physical fetch callback. Eight successful 486
cases also lose two ticks. `_kma_read_bus` adds
`1 + ((physical & 3) + bytes + 3) / 4` for each completed 486 fetch; the redundant
one-byte ModRM fetch at 0x1000 therefore contributes exactly two. The cold-path
candidate is not tick-identical: implementation admission must explicitly treat
this as removing duplicate modeled fetch service, verify the timing consumer,
and preserve that evidence in its regression. Do not hide the difference by
adding an artificial charge or report the earlier warm-prefetch equality as
covering this case.

The arithmetic-family review has also found an independent, bounded host-width
lead: [narrow IDIV forms use unnecessary 64-bit host division](t594-s33-arithmetic-width-review.md).
It leaves guest timing and the 32-bit guest form unchanged. Its existing-test
and generated-code screen passed and the design is selected for a bounded
implementation receiver; no source candidate is installed.

### Scalar-stack paging screen and disposition

The [paging receipt](t594-s33-stack-paging-screen.json) records 48 cases on each
reference/candidate executable for x86 and x64: 386/486, 16/32-bit operands,
single/split-page destination, initially clear/set A/D bits and failures reading
the first/second stack PTE. All four runs succeed and every reported row agrees:
ordered address/width/read-write trace summary, callback counts, page-table
memory summary, destination, EIP/ESP, failure state and tick count. Failure
cases assert no destination write. These are rolling summaries and injected bus
errors, not exhaustive concurrent page-table or privilege proofs.

Combined with the existing 44-run stack/paging/transfer regression screen and
the protected fixed-work screen, the scalar-only design is selected for a
bounded receiver. Exact production scope is `_kec_push` (+6/-1) and its manifest
entry: retain its existing underflow conditions, let the unchanged write owner
perform access validation, and publish SP only after successful write. Keep
`_s_test_ss_push` and every whole-frame caller. Reuse the existing stack/fault
fixtures for any necessary durable regression rather than installing the
scratch experiment as another test framework. There is no demonstrated wall-
clock gain; selection is justified by removing a duplicate validation path
without new state, interfaces or adverse behavior in the checked cases.

### Operand/control routing follow-up

The [routing review](t594-s33-routing-review.md) records data movement,
conditional transfers, prefixes, I/O and direct-flags responsibilities against
manual sections and current helper owners. Nine token-identical profile
branches are selected for source flattening (+18/-90) after sixteen successful
existing-test executions. Generated code does change beyond the edited wrappers;
this is a source-maintenance benefit, not an unmeasured speedup claim.

The same review identifies repeated reads of one TSS permission byte across the
ports of a wide I/O operation. The bounded instruction-local reuse proposal
still needs access-order/denial validation; it is not yet selected. Final S33
disposition must resolve it together with the BA cold-fetch timing consumer and
the remaining cross-family timing/checkpoint reconciliation, not accumulate an
unowned candidate backlog.

### I/O permission follow-up: evidence changes the design

The [routing review](t594-s33-routing-review.md#bitmap-experiment-and-manual-correction)
now records the completed bitmap reuse screen and the reason its exact patch
is not selected. The 486 manual requires a two-byte permission window, beyond
what either the existing loop or the first candidate expresses. Resolve this
access/fault/timing contract before choosing its replacement. This finding is
why existing passing tests are not treated as proof of complete opcode-form
coverage. No production, test source, manifest or EXE changed in this research.

### Timing consumer clarification and checkpoint ownership

Following the cold BA difference through its consumer corrects the earlier
producer-only explanation: `_kma_read_bus` records both fetch ticks and physical
bus service. For ordinary 486 BA retirement, the operative path is
`x86_core_cpu_bus_read_complete` -> `cpu_bus_account` ->
`x86_core_cpu_80486_bus_scope_cost`, which floors the instruction at observed
bus service after adding waits/stalls. It is not a generic direct addition of
`timing_fetch_bus_ticks` to every 486 instruction. Removing the repeated
one-byte read removes two modeled service clocks; the existing 56-case boundary
screen already establishes the eight changed retirement results. Keep the
single bus-service owner and do not add compensating fetch charges.

The entry snapshot is likewise not solely a timing copy. `ExecFetchBoundary`
precedes the assignment to `instruction_state.data.oldcpu`; exception delivery
selects that checkpoint or the completed task-switch checkpoint, preserving
fault-specific CR2/DR6 and repeat flags. The public Debug entry snapshot reads
that same owner. Timing formulas consume entry operands, flags and segment
facts after execution has modified live CPU state. Lexical preview already
skips copying the oldcpu region and the task/cache/TLB region it does not need.
These are distinct lifetimes, not evidence for deleting the entry checkpoint or
merging it with live state. Retain this existing ownership; no replacement
checkpoint framework is selected by S33.

The permission-window follow-up is now screened against the explicit 486 rule;
see the routing review. Page-split fault qualification and final source-path
selection remain open. Production remains unchanged.

### Selected receiving plan

The [implementation review](t594-s33-implementation-review.md) consolidates five
screened designs (+49/-109 estimated production lines) with actual test owners
and unchanged interfaces. The 486 permission window now passes both-width
actual page-fault screens. This supersedes the earlier unresolved bitmap lead;
the first bitmap reuse patch is retained only as rejected research evidence.
S33 still requires final audit/disposition review and owned evidence cleanup,
not another open-ended round of per-opcode microbenchmarks.
