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
