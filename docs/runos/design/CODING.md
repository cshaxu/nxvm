# RunOS code quality and layout

Use C11 under app-runos/. The App selects hardware and connects public
interfaces. The repository owns shared implementations and their tests.

| Planned path | Product responsibility |
| --- | --- |
| src/product | CLI, instance validation, errors, equipment selection and shutdown |
| src/machine | Compose public Machine and Board services with Emulator, including wake and frame handling |
| src/board | Declare the runos equipment, memory and port layout, CMOS and IRQ choices |
| src/firmware | Verify and map approved firmware and option ROM inputs |
| src/storage | Select bounded VHD media and, later, host device policy |
| test | Product checks, disposable media fixtures and performance measurements |
| cmake and tools | App registration and product-specific verification |

Create modules only for actual responsibilities. Consume x86-core-base and
x86-core-whp through the common Machine integration. Do not create a private
WHP backend, second clock or device copies. Keep platform types private.
The current root options REPOSITORY_BUILD_RUNOS and REPOSITORY_BUILD_WHP
are independent. Enabling a check does not produce runos.exe.

[Shared review](../etc/components.md) · [Candidate packages](../proposals/shared-reuse.md)

## Seven review gates

Apply the [shared coding](../../rules/CODING.md) and
[architecture](../../rules/ARCHITECTURE.md) rules to product code, tests
and tools. For every M0–M7 S, name the affected paths, owners, baseline
and checks in the existing packet. Review each implementation P and each
experimental revision used for a decision. Record the following evidence
against the actual diff before accepting the round.

1. **No defensive programming.** Identify the owner of each precondition.
   Validate external input and guest-controlled ranges at the responsible
   boundary. Handle real allocation, I/O and host failures there. Remove
   speculative guards, repeated validation of established invariants,
   impossible-state rejection tests and silent defaults. Preserve required
   negative tests, capability errors and partial initialization cleanup.
2. **One-way layers.** Trace changed includes, calls, link dependencies and
   callbacks against the [composition map](ARCHITECTURE.md). Check both
   module edges inside each component and public edges between components.
   Record added and removed edges and the state owner. Reject cycles,
   private imports and indirect back edges.
3. **No redundancy.** Search production, tests and existing shared owners
   for the same operation. Identify the surviving path and removed code,
   report size deltas and justify any distinct semantics. Reject duplicate
   routing, mirrored state, pass-through helpers and unused scaffolding.
4. **Minimize cyclomatic complexity.** Report before and after per changed
   function, including extracted helpers, the affected path's decision
   count and the highest function score. Fix the counting method and build
   configuration across both revisions. For manual C review count one plus
   each if, loop condition, non-default case, conditional operator and
   short-circuit operator. Mark additions and removals explicitly. Remove
   avoidable decisions and explain each increase by required behavior.
   Do not move branches into macros, tables or trivial helpers to lower a score.
5. **Maximize readability and analyzability.** Trace the normal path and
   each real failure or teardown path from caller to owner. Check names,
   units, lifetime, state transitions and observable side effects. Cite
   relevant tests and required compiler and static analysis results.
   Resolve ambiguous ownership, hidden mutations and unexplained diagnostics.
6. **Measure performance every round.** Attach the
   [round measurements](PERFORMANCE.md#round-measurements) to the same review.
7. **Match tests to source and run each case once.** Use the
   [test plan](#test-ownership-and-execution) to prove coverage, unique
   execution, elapsed time and stop conditions.

Use the existing S evidence record. Index each round by revision and
link its measurements, findings, corrections and verdict. Explain any
inapplicable check with the actual change surface. Missing applicable
evidence or an unresolved violation blocks acceptance. Recheck the
affected paths after corrections. Milestone qualification remains required.

## Verification tiers

The executor chooses the least costly tier that covers the risk each round.
Record the tier, reason, affected consumers, expected checks, time budget
and escalation triggers in the active packet. Use the five Windows lanes
below. The columns describe coverage, not three successive runs.

| Lane | Small | Medium | Large |
| --- | --- | --- | --- |
| x86 Release build | Changed targets if applicable | Affected targets and dependents | Complete required x86 build |
| x64 Release build | Changed targets | Affected targets and dependents including WHP | Complete required x64 build including WHP |
| x86 unit | Direct cases for affected portable code | Affected component suites | Complete repository unit suite |
| x64 unit | Direct cases | Affected component and consumer suites | Complete repository unit suite |
| x64 integration | Shortest affected scenario | All affected scenarios and lifecycle paths | Complete required integration suite including applicable media and hardware checks |

- **Small** for isolated edits with known callers and a local proof.
- **Medium** for interactions across modules, device behavior or a hot
  path with a bounded impact. Escalate when a failure escapes that scope.
- **Large** for shared contracts, broad build changes, uncertain reach
  or a gate that requires full coverage. **Every numbered S ends with
  Large**, including intermediate S within a T. Run it on the final
  implementation inputs before acceptance. A focused pass cannot close S.

Use x86 for repository coverage. RunOS WHP remains x64 only. Verify that
the selected build trees actually include the required targets and tests.
An empty selection, missing required guest media or unavailable WHP blocks that
claim. Preserve all additional packet, release and T-level requirements.
For standalone documentation Td, [Execution](../../rules/EXECUTION.md)
limits Large to the complete applicable governance checks and review.
Record why each runtime lane is inapplicable. Apply the same self-audit.

Measure the affected workload at every tier. Go directly to Large when
ready to close. Use one deduplicated final execution for coincident S and
T obligations. Keep focused filters only in the active packet. Retain
scope, counts, timings and outcomes without a permanent focused list.
Apply the [test plan](#test-ownership-and-execution) when inputs change.

### Large self-audit

Review the complete S diff against its starting revision, including tests,
build wiring and all rounds. In the existing evidence record give each
of the [seven gates](#seven-review-gates) its own verdict, evidence
location, finding and correction or justified inapplicability. Reconcile
planned and executed counts, failed or skipped cases, timing and remaining
risk. A blanket pass, missing evidence or unresolved violation blocks
closure. After a correction re-establish Large coverage on final inputs
and update the audit. Self-review complements coordinator review.

## Test ownership and execution

Within app-runos, mirror each `src/<owner>/<subpath>` in `test/<owner>/<subpath>`
for unit cases. Place product scenarios under `test/integration/<owner>/`
and map each to its source entry point and participating modules. For
example, storage units check VHD sector bounds. A machine integration
case proves persistence through IDE and restart. Keep shared unit cases
with their shared source owner. Never copy them into the App. Record
source, test path, registered name and distinct behavior in the S plan.

Before running, expand CTest selections with -N -V and inspect nested
scripts, fixtures and build dependencies. Map each required check to one
invocation. Combine overlapping selections and remove duplicate registrations
or direct calls already included by a wrapper. For example, runos.governance
already includes the App and shared RunOS documentation checks.

Execute each case once per required evidence set. Match source and dependency
inputs, toolchain, configuration, architecture, backend, binary, test inputs,
environment and required checkpoint before sharing one result across gates.
A changed input invalidates affected results. Preserve mandatory matrices,
fresh release checks and predeclared performance repetitions. Record why
each repeat is necessary. Never substitute a past pass for required execution.

Set finite per-case and total time limits, an idle-progress threshold and
a retry limit before launch. Schedule cheap checks first, isolate competing
fixtures and reserve exclusive time for performance runs. At a limit, stop
the owned run, preserve logs and identify the last progress marker. Do not
blindly retry, extend timeouts or mark missing coverage as passed. Diagnose
before a bounded rerun and report unresolved coverage as blocked. Record
planned and actual unique counts, duplicate calls avoided, elapsed time,
slowest cases, failures and retries. Compare like-for-like coverage and
elapsed time before claiming a faster gate.
