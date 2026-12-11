# T594 S37 - Per-instruction handoff research

Status: research delivered for coordinator review; not a release qualification.
Baseline: S36 closure `6af91bd96`; production and sixteen artifacts are unchanged.

## First source-path reconciliation

The S35 native samples identify instruction execution and execution-refresh
locations but do not separate child costs. This research therefore starts with
the actual production admission conditions, not the size of a helper body.

| Owner/path | Actual admission and lifetime | Initial disposition |
| --- | --- | --- |
| Machine construction in `machine.c` | Ordinary non-physical machines bind the fault-only diagnostic provider; verified physical timing binds the full provider. | Preserve the distinction; do not count full diagnostic work as ordinary release cost. |
| `debug.c` fault-only provider | No instruction callback; `omit_retirement_formula_details` and `omit_completed_observation` are true. Fault/exception callbacks remain. | Already optimized; no new reduction claimed. |
| CPU `_execution_refresh` | Resets current timing/outcome, executes, selects timing before asynchronous entry, optionally copies completed observation, then dispatches interrupts. | Preserve timing-before-entry and the separate execution/entry lifetime. Investigate actual remaining work. |
| Machine eligibility capture | Called only for physical timing or an installed retirement observer. | Already skipped on the ordinary no-observer route. |
| Successful retirement publication | Caller checks the observer callback before calling the publisher. | The publisher's early timing copy is not an unconditional release hot path. |
| Entry checkpoint | `ExecBoundary` copies architectural state before execution; exceptions, timing operands and explicit Debug entry snapshots consume it. | Retain S33's lifetime proof; no blanket deletion or lazy replacement proposed. |
| Hardware breakpoint matching | Instruction and data matchers return before their four-slot scans when DR7 enables no breakpoint. | Already bounded by a cheap active-breakpoint test. Do not claim eliminating those loops from the normal route. |

These findings exclude misleading optimization claims. They do not establish
that all ordinary instruction-entry work is necessary or minimal.

## Concrete follow-up boundaries

1. `retirement_observation_capture_context` captures a timing result internally,
   while its eligibility and publication callers already hold that result.
   Passing their existing value into the private helper could remove copies
   without changing the public contract. This is observer/physical-path cleanup,
   not a claim of faster ordinary desktop execution. The instruction-entry caller
   has a different timing phase and must obtain its own correct value.
2. `_kma_record_access` records ranges for hardware breakpoints and copies the
   first bounded values for explicit Debug observation. The absence of a running
   monitor observer does not prove those values disposable: a later paused
   debugger can read them. Inspect all consumers and generated copy code before
   proposing a reduction. No disabled-debug shortcut is admitted.
3. Integer timing selection still visits existing specialized/common ledgers in
   defined priority. S26 already optimized preparation and S33 already reconciled
   opcode families. Further selection changes require actual rejection costs,
   unchanged form/origin/ticks and exceptional-form precedence; a new opcode
   table is not justified merely because the source contains several calls.

## Baseline machine-code inspection

Eight isolated assembly outputs (four source owners on both architectures) were
generated from the current Ninja compiler commands with PGO and LTO disabled.
They do not replace any repository build object or artifact. The retained
[assembly receipt](t594-s37-assembly-observations.json) records source and output
hashes. The first driver completed x64 but assumed the other compiler was named
`gcc.exe`; correcting the i686 compiler-name match resumed only the remaining
x86 outputs. All eight completed successfully.

The x64 `_kma_record_access` body really contains the generic copy's 16/32/64-byte
branches and loop, although each stored Debug value is a `lib_u64`. Therefore
the compiler has not inferred the slot boundary from its destination. A bounded
copy is now a concrete candidate for generated-code reduction. This is not
permission to drop access ranges or Debug values: `cpu.c` copies those stored
values to an explicitly requested instruction observation, including after
execution has stopped. All caller sizes and segment-wrap fragments must be
reconciled before selecting a candidate, with actual value/sentinel tests.

The string/I/O timing evaluator clears `source_repeat_active` even when it
rejects a non-string instruction. An outer opcode filter that skips that call
would skip state retirement too. Preserve this behavior or move it to its sole
correct owner; do not treat a failed evaluator as a pure predicate.

Assembly also confirms a separate timing-capture call in the eligibility caller
and in its context helper. That remains a narrow observed/physical-path cleanup,
not a normal desktop hot-path claim. Dynamic candidate comparison and semantic
screens remain outstanding; no throughput gain or final design selection is
claimed yet.

## Copy candidates: actual helper screens

The isolated screen appends a caller to the actual CPU implementation, rather
than copying its recording algorithm. Both architectures passed 1,440 cases per
variant: offsets 0-15, widths 0-8, slots 0/31/32/511/512 and read/write direction.
Checks include recorded ranges, count, watchpoint outcome, all 32 value slots and
neighbor sentinels. This is a helper contract screen, not instruction execution
or a proof that every production caller uses at most eight bytes.

Three variants were inspected with PGO and LTO disabled:

| Variant | x64 helper bytes | x86 helper bytes | Disposition |
| --- | ---: | ---: | --- |
| Existing variable-width copy | 544 | 459 | Reference. |
| Copy length bounded to the value slot | 560 | 472 | Not selected: GCC retained the generic branches and added a bound; this does not establish reduced work and changes oversized-input semantics. |
| Constant copies for 1/2/4 bytes, original fallback otherwise | 607 | 529 | Continue fixed-work evaluation: common paths have direct scalar copies, but the full helper grows. |

Sizes are disassembled symbol extents, including padding; disassembly row counts
are not exact retired instruction counts. The scalar candidate preserves the
original path for segment-wrap fragments and other widths. No production source
has been changed. Actual CPU/Machine workload comparison uses the existing
`tools/shared/core_pgo_workload.c`, without generating or consuming profile
counters in the two normally profiled objects. Each of its three mapping cases
requires 1,549,105 guest instructions, 6,668,907 ticks and final DX low word 15,552.
Both architectures completed the reference/scalar/scalar/reference sequence:

| Architecture | Reference seconds | Scalar seconds |
| --- | --- | --- |
| x64 | 4.390, 4.666 | 1.747, 1.524 |
| x86 | 4.108, 4.197 | 3.973, 3.481 |

All eight runs satisfied the workload's instruction, tick and final-state
checks. These are whole-process wall times, with only two samples per variant,
not an isolated copy latency or a Windows desktop speedup. The x64 effect is
large enough to justify further implementation qualification; x86 also did not
regress in this screen. Both normally profiled objects were rebuilt without PGO
or LTO and linked ahead of the reused stable libraries. Release objects were not
replaced and no profile counters were changed.

The same reference and scalar objects also passed the existing Machine Debug,
CPU Debug state, operand-address and execution-context fixtures on both widths
(16 successful executions). The initial harness stopped after two successes
because three fixture source names require the `_smoke` suffix; correcting the
lookup resumed the remaining cases without rerunning those two. This was a
research harness path error, not a failed CPU assertion. Compact results, source
hashes and experimental artifact hashes are retained in the
[screen receipt](t594-s37-copy-screen.json).

The scalar candidate is selected for the implementation receiver, subject to
the remaining S37 caller-width review and normal changed-component qualification.
It adds seven source lines in one helper, with no state, API, new memory route or
loss of recorded values. Keeping the non-scalar fallback preserves the existing
semantics rather than silently truncating an unexpected width. Full release and
desktop claims remain outside this isolated screen.

The private retirement-context helper consumes only `formula_inputs` from its
captured timing result. Its eligibility and publication callers already hold
that exact phase's value; the entry caller does not. A minimal design can pass
that fact privately while retaining an entry-phase capture. This does not justify
merging entry and retirement snapshots or claiming ordinary desktop savings.

## Caller widths and preservation boundary

The record helper is reached from the logical read/write owners only when
`force` is false. Scalar ModRM, stack, string, NEC bit/nibble and emulation
accesses forward their operand width. Pair reads issue their two constituent
reads; they do not copy a concatenated far pointer into the record slot. The
pseudo-descriptor store explicitly records six bytes. Legacy segment wrapping
splits a logical access into its actual fragments, so non-power-of-two lengths
must remain supported. FPU escape validation can check 14/28/94/108-byte regions,
but its absent-unit stores iterate in two-byte writes; implemented M32 and
control-word execution uses four and two bytes. Region preflight is not a
recorded copy of that region. Forced descriptor/TSS accesses bypass this helper.

No new clamp, width rejection or capacity change is justified by this audit.
The selected design changes only exact 1/2/4-byte copies and leaves every other
input on the original path. Thus its correctness does not depend on claiming
that no future caller can supply another width. Capacity and watchpoint ordering,
zero initialization and all recorded values remain unchanged. Existing operand
address and Debug fixtures exercise the real logical-memory route; the isolated
helper screen supplements them with fragment/value-slot combinations.

## Resolved designs and implementation receiver

| Candidate | Decision and exact production estimate | Qualification already obtained |
| --- | --- | --- |
| Scalar record-value copy | Select `cpu/cpu_instructions.c`, +8/-1, net +7. Existing helper, no new state/API. [Exact design](t594-s37-scalar-copy-design.patch). | Both-width helper screens, eight fixed-work runs, sixteen existing semantic-fixture executions. |
| Retirement formula fact reuse | Select `machine/retirement_observation_interface.c`, +7/-7, net zero. Pass one existing `lib_u32` into a private helper; entry still captures its own phase. [Exact design](t594-s37-retirement-design.patch). | Combined with scalar copy, ten existing both-width retirement/timing/V30 fixture executions passed; [receipt](t594-s37-retirement-screen.json). |
| Outer opcode filter before string/I/O timing evaluator | Reject this design: rejected forms still retire `source_repeat_active`; treating the evaluator as a pure predicate changes state semantics. Keep its current sole owner and priority. | Source and assembly evidence establish the side effect. No unsafe filter was installed or benchmarked. |

For formula reuse, CPU timing capture is a read-only value return. Between the
callers' capture and the helper there is no execution, asynchronous dispatch or
driver callback: observation copy and private prefix/ModRM classification only
read the completed facts. Entry capture remains separate. The existing combined
tests cover provider enabled/disabled, physical admission, control-flow timing,
REP and NEC observation. No retirement cache is introduced.

The receiver should apply these two patches together, update the production
manifest and reuse the existing component tests. No new fixture is necessary
for either patch: retain this isolated evidence and run the changed component's
normal qualification plus the mandated cached double-width repository/release
qualification. Refresh profile training for the changed CPU instruction source
before the separate user-facing release; do not use PGO to substantiate the
unprofiled source comparison above. Review the final generated code and actual
diff, publish all sixteen products, push scoped commits and clean the workspace.

This research has not rerun Windows desktop, RDP, full repository integration or
release qualification. The patches are still evidence-only and current production
and assets remain at S36. Documentation governance, repository LF and whitespace
checks pass; all sixteen artifact and eleven owner-input hashes match S36, as do
its four recorded source/test hashes. Git confirms no source/test/asset diff.
See [research gates](t594-s37-research-gates.json).

Native process inspection confirmed the research jobs had exited. The real
cleanup tool previewed and removed only the owned scratch directory: 119 files,
39,313,047 bytes. [Cleanup hashes](t594-s37-cleanup.json) preserve the inventory;
stable Ninja and ccache trees were retained. The accidental Python import cache
under tools/shared was separately removed after inspection; no tool source was
changed. The final implementation estimate is two existing production files,
+15/-8 (net +7), plus their manifest hashes. S37 itself changes documentation
and evidence only. Coordinator acceptance follows the pushed research delivery.
