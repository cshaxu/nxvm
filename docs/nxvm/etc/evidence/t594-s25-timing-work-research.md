# T594 S25 CPU boundary and timing work research

## Scope and source baseline

The owner prioritizes Windows Program Manager icon population and authorizes
continued generic optimization. Baseline 894b30a83 contains S24's delivered RAM
prefetch/parity work; all sixteen published artifacts remain unchanged in this
research. S16's execution-thread samples are historical leads, not a fresh
profile of S24. No new Windows latency claim follows from this experiment.

The inspected owners are X86 Core CPU instruction boundaries, timing selection,
timing model and Debug snapshot publication. Read-only searches cover all
`oldcpu` consumers in src/x86-core/cpu, assignments in cpu_instructions.c,
the complete primary timing function, and primary-transfer-plan references in
src and test. Scratch is bounded under build/t594-s25; no production, test,
build, manifest, App, Lib or Emulator file changes belong to this S.

## Complete candidate disposition

| Candidate | Source proof and disposition |
| --- | --- |
| Remove the complete instruction-entry CPU image | Not selected. ExecBoundary's oldcpu is restored as a complete t_cpu by execution_deliver_exception, including nested fault delivery. It also supplies the public instruction-entry Debug snapshot and old register/segment/mode values for timing. CPU refresh samples alone do not identify copy cost. Replacing it with partial rollback requires a new complete mutation/restart proof, not deleting apparently unused fields. |
| Merge task checkpoint with ordinary oldcpu | Not selected. A committed task switch changes the restart boundary; the explicit task checkpoint is selected after instruction_task_switched and during subsequent fault entry. Sharing storage would destroy one of these distinct histories. |
| Skip string timing when a primary evaluator accepts | Not selected. The string/IO evaluator clears source_repeat_active on non-string and undefined-repeat paths. Reordering also changes evaluator priority and partial failure outputs. The existing single selector and its side effects stay intact. |
| Skip legacy prefix scans for the 386 ledger | Screened. Only 80386 and AM386SXLV satisfy the existing family predicate. Their primary path uses its own source-prefix admission and data->flagLock. All consumers of the two legacy scan results lie in the non-386 admission arm or 8086/8088/80186/80286 branches. No new opcode table, cache, profile or timing row is needed. |
| Remove primary transfer-plan wrapper | Screened with the preceding change. It has one caller passing a non-null local shape. The wrapper copies shape.form, computes word transfers and always sets complete=true. Use shape.form directly, retain the existing word-transfer function only where the selected family consumes it, and remove the wrapper/local plan/impossible rejection. |
| Remove other transfer plans or bypass source admission | Not selected. String-transfer plans carry real completeness/lane information; they are not the always-complete primary wrapper. Source-backed prefix validation remains necessary and unchanged. |

The proposed 386 guard applies to an existing CPU capability, not a product,
Windows mode or machine name. Other profiles retain both legacy scans. No
timing value, origin, formula input, repeat state, exception behavior or callback
is intentionally altered. Ordinary CPU checkpoint ownership is unchanged.

## Exact screened change

One existing source file, cpu_timing_model.c: +12/-25, net -13 lines, as counted
by git diff --no-index against the frozen source. It removes one private helper
and one local aggregate, adds no helper or public declaration, and introduces
no persistent state. The existing family predicate is evaluated into one local
Boolean and reused at its existing checks. This is less work within fixed-size
instruction decoding, not a claim of a different asymptotic complexity class.

The authoritative shape classifier and primary word-transfer classifier remain
single owners. The selector's order and all fallback ledgers remain intact.
The candidate patch and source hashes are archived in the companion receipt;
the scratch source is not a second maintained implementation.

## Differential and fixed-work method

Reference and candidate compile the actual complete timing-model source in
separate translation units, using the repository's real private types and
declarations. Public symbol renaming isolates both arms; there is no separately
reimplemented timing algorithm. GCC O3, no LTO and no PGO are used for those
objects. The eight existing profile values, every primary opcode and following
byte, and eight representative prefix sequences produce 4,194,304 cases per
host width. Return value, output ticks and the complete timing-result structure
are compared, including rejected-input output. Memory/register forms and old
PE/default-size facts vary across that corpus.

This finite corpus is not every prefix permutation or a full guest execution
proof. The static owner/use proof explains why skipped legacy results cannot
influence a 386 outcome. Component cost probes make 20 million actual primary
calls per arm for zero, one and two prefixes, with matching checksums. Short
alternating rounds are a screen, not a statistical desktop benchmark.

The outward fixed-work probe reuses tools/shared/core_pgo_workload.c through
the actual Core Machine and CPU, running its three RAM/ROM/partial-provider
mapping variants. Each mapping must retire 1,549,105 instructions, consume
6,668,907 guest ticks, end halted and produce DX=15552. CPU instructions and
Core memory are independently rebuilt without profile use or LTO; unchanged
archive dependencies are shared. The combined experiment reuses these exact
no-PGO objects rather than recompiling them. Original machine timing and bus
semantics remain part of the workload.

## Regression investigation

The prefix-only and combined component screens pass, but the first combined
whole-workload x64 pair is slower. That result is retained. Symbol inspection
shows that placing the changed model object first moved the unchanged CPU
execution-refresh address from 0x140065520 to 0x1400655a0. This proves a layout
change, not that the address shift alone caused the slowdown.

A separate control places the identical CPU/memory objects before the changed
model in both arms, verifies their symbol positions, and repeats the exact
work in balanced arm order. Merely changing argument order did not hold the
addresses fixed: PE section ordering still placed the unsectioned model before
the sectioned CPU. Inspection of the real Ninja model command exposed the
missing `-ffunction-sections -fdata-sections` in that scratch compilation.
The final screen uses those existing production options, strict warnings and
NDEBUG, with only LTO/PGO disabled for comparison. It adds no production padding,
alignment option, compiler workaround or runtime fast path. All earlier runs
remain evidence; none is a released Windows comparison.

Both final arms place execution_refresh at 0x14005f6a0 on x64 and 0x45a7b0
on x86, and the primary evaluator at 0x1400640d0 and 0x45f640 respectively.
That establishes controlled placement for these functions, not identity of all
other functions or a complete causal explanation of every timing fluctuation.

The final screen uses three balanced runs per arm. Median process-cycle changes:

| Actual Core mapping | x64 | x86 |
| --- | ---: | ---: |
| Code in ordinary RAM | -4.19% | -8.00% |
| Code in immutable ROM with a declining overlay | +3.13% | +1.65% |
| Code in immutable ROM with a separate partial route | +0.57% | -1.40% |

All mappings retain the exact retirement/tick/result requirements. The early
unsectioned combined x64 increases (+10.33%, +14.98%, +13.32%) are retained
in the receipt; they are not silently dropped or represented as proven cache
effects. The final small ROM increases prohibit a universal speedup claim.
The reduced work, removed intermediate representation and RAM gains justify
selecting the combined simplification under the owner's incremental policy.

## Selected implementation receiver

S26 should install the archived combined patch exactly in cpu_timing_model.c
and update its source manifest: production +12/-25, net -13; one manifest hash
replacement. No new permanent test framework or mirrored reference algorithm
is needed. Existing primary/legacy/prefix/timing fixtures plus the finite
research comparison cover the changed calculation; actual protected-mode,
fault/repeat and consumer qualification must remain part of implementation.
The prefix-only draft is superseded, not retained as another candidate.

Research's exact candidate and no-PGO objects transfer in build/t594-s25 to
S26 only for reproduction and actual-diff comparison, then formal cleanup.
No research process remains live. The [receipt](t594-s25-timing-work-research.json)
records process exits, output, selected patch and scratch identities. No user
configuration or external media was read or changed by these finite probes.

## Remaining qualification boundary

No actual released Windows/RDP comparison, App behavior test, full repository
suite or artifact refresh is claimed by this research. Any selected production
batch must preserve the exact screened semantics, run existing prefix/timing,
protected-control, repeat/fault and legacy-profile regressions on both widths,
then complete cached full qualification and all sixteen artifact deliveries.
The new artifact receiving stage must measure the actual icon checkpoint,
not substitute DIR or the startup splash. T594's desktop objective remains open.
