# Execution Policy

This file owns the multi-product repository's mandatory request lifecycle,
identifiers, evidence, artifact, and milestone gates. The public
[Execution Governance skill](https://github.com/cshaxu/skills/blob/main/execution-governance/SKILL.md)
is supplementary reusable guidance, not a prerequisite. One subtask is active
at a time **per product**. Between accepted subtasks, the latest open numeric task may retain
only its compact progress and has no active packet. Follow the local
requirement packet and closure audit defined here. For every App and
Shared task read the [eight review gates](CODING.md#eight-review-gates)
and [verification tiers](#verification-tiers). Before implementation, the
coordinator creates the one active subtask packet
in the selected product's `docs/<product>/states/CURRENT.md` as the fixed
two-column `Field | Required record` table;
the executor reads, questions, and executes that packet. It must record
identifier mode, admission and owner approval, objective, non-goals, reference
baseline, candidate proposal, files/ABI surface, applicable rules, exact
verification, expected markers, asset needs, reporting requirements, stop
conditions, exit criteria, original owner request, and the similar-issue sweep.
Coordinator admission and closure review reject packets with missing fields,
incorrect table shape, or empty record values. The structural script does
not perform this packet review. The rules review names each applicable invariant, its planned
evidence, and any requested owner-approved exception; a task may mark a rule
not applicable only with a short reason.

The exact packet fields, in the required table's first column, are: `Identifier
Mode`, `Admission And Approval`, `Objective`, `Non-goals`, `Reference
Baseline`, `Candidate Proposal`, `Files And ABI Surface`, `Applicable Rules`, `Verification`,
`Expected Markers`, `Asset Needs`, `Reporting Requirements`, `Stop Conditions`,
`Exit Criteria`, `Original Owner Request`, and `Similar-Issue Sweep`.

For this policy, the owner is the person or authority that issued or approved
the original request. `Admission And Approval` identifies that owner, the
approval source and date or baseline, the approved scope, and every allowed
exception. A non-empty table cell is not evidence of approval by itself.

## Request Lifecycle

Answer a question, discussion, or exploration normally. When an owner requests
one or more changes, preserve the request, inspect the current system and
applicable rules, and split the work into bounded tasks with explicit exit
criteria before implementation. Obtain approval before admitting the work to
the selected product's `states/CURRENT.md`; only that product's active packet
may execute. A shared change explicitly names all affected product consumers.

Use this entry table to select an existing path; it creates no additional
authority or exception:

| Situation | Permitted action | Required before execution or acceptance |
| --- | --- | --- |
| Discussion or read-only investigation | Explore, inspect, and ask questions. | No active packet or repository change; an owner request is required before change work is admitted. |
| Approved new implementation | Admit `New` `T<n> S1`. | Owner approval, the next numeric identifier, an active packet, and its named proposal. |
| Next step of the latest open implementation task | Admit `Continuation` `T<n> S<m>`. | Retained progress for that latest T, its next S identifier, and an active packet. |
| Defect in the latest closed implementation task | Admit its narrow `Corrective` S, or a new T when outside that scope. | The corrective boundary, current evidence, active packet, and normal closure proof. |
| Approved standalone governance or documentation | Admit `Td S<n>`. | Owner approval, the next Td identifier, an active packet, applicable gates, and actual-change review; it creates neither numeric T nor artifact baseline. |
| Completed admitted S | Deliver one or more reviewable P commits. | Coordinator actual-change review, applicable verification, evidence/transfer update, and acceptance before closure. |

During execution, the executor reports discovered repository issues. For a
clear in-scope instance, the coordinator either revises the active packet/brief
or admits a later subtask, then requires the similar-issue sweep; otherwise the
coordinator records the issue in `states/TODO.md` with priority, boundary,
admission condition, and risk. The executor never adds a subtask itself.
At closure, re-read the original owner request, map every requested outcome to
evidence, run the required verification, record the retrospective/prevention
action when applicable, and report the result. A task is not complete merely
because its implementation or tests look complete.

**Mechanism defects.** For a repeated construction, lifecycle, state-publication,
validation, or failure-atomicity defect, the packet and evidence identify the
shared owner, relevant variants and callers, and the validation-to-commit or
rollback boundary. The scope repairs that mechanism or explicitly transfers an
excluded variant through Queue or TODO; the architecture and coding rules own
the resulting production-path constraint.

Before accepting or closing any task or subtask, inspect its actual repository
changes, rather than relying only on a report, test summary, or diff statistic.
Review the relevant added, modified, renamed, and deleted files and the actual
code, build, test, and documentation changes against the packet scope, exit
criteria, and recorded evidence. In a one-session run, the session performs
this review after switching to the coordinator role. When separate sessions
hold the roles, the coordinator performs it independently before acceptance;
the executor's report is an evidence index, not a substitute for reviewing the
actual Git/worktree changes.

**Concise reporting.** Each conversation report states only the information
applicable to its purpose. A completion delivery records completion, pushed
commit, verification result or evidence location, and known boundary or
transfer. A blocker delivery records the blocker, current commit status if
any, relevant evidence, and the requested decision or transfer. Contract
confirmation or objection and S-required progress reports state the applicable
decision or progress node and link to their evidence. Reports link to rather
than reproduce command output, requirement matrices, implementation narratives,
or full evidence. The committed delivery and its indexed evidence retain the
complete requirement-to-proof record. Concise reporting never reduces
self-review, actual-change review, verification, or acceptance requirements.

## Roles And Execution Cycle

Every executing S follows one coordinator/executor lifecycle with one active
`states/CURRENT.md` packet, the same identifier rules, evidence requirements,
similar-issue sweep, and closure audit. Between an accepted S and the next
admission, that packet is removed and the latest open numeric T retains its
compact progress row; no implementation may run in that interval. One session
may perform both roles in sequence, or two sessions may each perform one role;
session assignment never changes the lifecycle or authority.

**T, S, and P.**

`states/QUEUE.md` owns the ordered queue of T task packages. A T is a bounded,
owner-approved goal with a stated scope, non-goals, dependencies, completion
standard, and stop condition. It is not a pre-allocation of every implementation
step. The coordinator observes the evidence produced by each admitted S and
dynamically plans the next S within the active T boundary.
### Task-Scale Convergence And Coverage

Dynamic S planning is evidence-led adaptation, not permission to redefine a T as the sequence of its first observed failures. A **coverage-bearing T** is a task whose stated outcome uses complete, all, qualification, closure, audit, L3, or an equivalent whole-domain claim. Before its first implementation S, its proposal or an admitted planning S must define one durable task convergence ledger. The ledger is detailed evidence or task history, not a second current authority; the active packet links to the applicable ledger and names the batch it consumes.

The ledger records, at the level appropriate to the T, all of:

- the frozen coverage universe: named capabilities, forms, state transitions, devices, routes, or finite corpus/checkpoints to which the claim applies;
- the unit of coverage and required context, including any source, ownership, timing, lifecycle, reset, failure, or interoperability facts needed to make a disposition;
- each permitted disposition: accepted with direct proof, explicitly non-applicable with reason, retained non-eligible/deferred with its named receiver, or blocked by a stated authority/implementation prerequisite;
- the evidence and regression owner for an accepted disposition, and the admission path for every non-accepted one; and
- the T-level completion predicate: which ledger states must be exhausted or transferred before its claimed gate can open.

The universe may be refined only by evidence that changes the admitted domain; the coordinator records the change, its reason, and its effect on every affected disposition before more implementation proceeds. Refinement must not silently turn an unbounded runtime path into a moving target. Where execution or firmware is the consumer, the corpus uses named finite semantic checkpoints; a retirement, wall-clock, byte, or retry budget is containment only and never coverage success.

Every S inside a coverage-bearing T states which ledger batch it consumes and, at closure, records the before/after disposition of that complete batch. A successful replay that reaches farther, a new first terminal, or one repaired form is diagnostic evidence only. It cannot by itself select the next repair, advance a qualification gate, or support a complete/L3 claim. The coordinator first collects or reconciles the full affected batch, then either admits one batch repair with exact authority and regressions or transfers the whole underdetermined class to its earliest owner. A narrowly scoped safety fix may stop unsafe publication immediately, but it does not count toward coverage until it enters the ledger and receives the same batch disposition.

Before accepting an S or closing a coverage-bearing T, coordinator actual-diff review verifies that the implemented and observed surface is mapped to the ledger, that no unresolved member is hidden by a later checkpoint, and that every claimed gate has its stated completion predicate. The documentation gate checks structure only; it cannot prove convergence. A T that cannot establish this ledger is not eligible for a whole-domain conclusion and must remain an inventory, diagnostic, or bounded implementation task with its residual work transferred explicitly.

An S is the smallest implementation, review, and acceptance unit inside an
active T. Its active `states/CURRENT.md` packet is the required task contract. Each S
brief must state its objective, precise scope, non-goals, authority/baseline,
verification and evidence requirements, quality standard, expected changed
surface, reporting requirements (initial objection or confirmation,
S-specified progress nodes, and final delivery), stop conditions, and exit
criteria. The brief defines task-specific
technical requirements; this policy does not prescribe them. An S must not be
silently turned into a moving target: a material scope, authority, acceptance,
or risk change requires an explicit packet/brief revision before implementation
continues. The coordinator may clarify or consolidate work that remains within
the admitted objective and non-goals. A revision that expands scope, risk,
authority, or exit criteria requires renewed owner approval before work
continues.

**Result simplicity, code-size and cleanup.** Prefer the simplest resulting
mechanism, not merely the fewest edited lines. A local patch is insufficient
when it leaves duplicate production paths, mirrored state, an obsolete owner,
or a reversed dependency that the admitted work can correctly retire. A
code-changing T records its counted tracked source/test paths, excluding
documentation and generated/artifact paths. At T closure, report added, removed
and net lines with the method, identify the retained production path and state
owner, and explain any material positive increase. Non-positive net code is a
design goal, not an admission or closure gate: a broader cohesive replacement
is required when it produces the simpler correct result. Remove
obsolete/duplicate/unreachable code in the changed mechanism, or name each
live retained path, its distinct semantic reason, and its planned receiver in
the evidence.

The S brief is the task-specific delivery instruction recorded in the active
packet, not an independent contract. A coordinator message may reproduce or
clarify it, but may not add a material requirement without the packet/brief
revision required above.

A P is one sequential, pushed commit within an S. For a numbered implementation
T, the executor forms an implementation P by completing its assigned brief,
performing the required self-review, committing, and immediately pushing that
complete delivery. It is not a planning marker, internal batch, or partial
implementation milestone: it must satisfy the entire assigned brief, including
every required implementation, task documentation update, focused proof,
regression/gate result, and evidence artifact. The coordinator then reviews the
pushed implementation P independently. A standalone Td P is its complete
governance delivery: it may include truthful status closure, and requires no
later coordinator governance P.

Each pushed implementation or governance commit consumes the next `P<part>` in
that S's commit-subject sequence; the two roles share one consecutive sequence.

If coordinator review rejects an implementation P, the coordinator creates one
consolidated corrective brief containing all then-known defects and acceptance
requirements. The executor must question or confirm that brief, then complete,
commit, and push it as the next implementation P before returning it for
review. Do not create a new P for a local vector, fixture diagnosis, individual
gate, admission-artifact step, or executor-owned task-documentation follow-up
that the assigned implementation P should have included. A pushed P is
immutable: a necessary correction uses the next P rather than rewriting
history.

If post-review evidence demonstrates that an accepted and closed S did not meet
its contract, the coordinator does not reopen that S. While its containing T
remains open, the coordinator admits the next bounded corrective S in that T.
After the T has closed, the coordinator uses the narrow corrective-S exception
in **Linear Identifier Allocation** when it applies; otherwise it admits a new
T. The corrective S begins its own implementation-P lifecycle.

For a numbered implementation T, the governance P required after coordinator
acceptance is the sole exception: it is a later P without a rejected
implementation P, records only truthful closure, and adds no implementation
scope. It does not apply to standalone Td work.

When the coordinator accepts a numbered implementation P, the coordinator
updates the applicable Status, history, and governance records, commits and
pushes that purely governance P, and closes the S. The governance P records
acceptance; it does not add implementation scope. Pure documentation, status,
or state changes therefore remain in the current S when they are required for
its closure, but do not by themselves allocate a new T or S.

After pushing the numbered-T governance P, the coordinator reports to the owner
the accepted implementation P, verification conclusion, closed S or T,
transferred or deferred items, and every remaining owner decision. A Td
completion report instead names its complete Td P and governance result.

### Parallel work inside one S

In a shared main worktree the main session may take the integration
executor role with up to three helpers. Keep T and S serial within the
product. Use one packet, one implementation delivery per assigned target
and the existing P sequence. No helper owns a P or a separate admission.
The main session alone changes task state, the Git index, refs and remote.
It integrates and immediately pushes each complete scoped delivery as
executor, then switches to coordinator review. Include an independent
read-only review by a helper outside the changed path before acceptance.

Record each assignment in the packet with allowed writes, read contracts,
output directory, limits, dependencies and join point. Assign each file
and mutable fixture to one writer. Helpers confirm scope or raise objections,
report progress and blockers, check their implementation and its effects
and return paths, proof and open issues. They may inspect Git read-only.
Stop on overlapping writes or contract changes. The main session revises
the assignment before handoff and verifies that the prior writer stopped.
Apply the five-minute stop check to each helper. On timeout or interruption
preserve work, reconcile the diff and affected evidence before takeover.
Do not reset another writer's work.

The main session schedules one writer per build tree, a total concurrency
budget and disjoint test outputs. Combine equivalent test requests. Reserve
performance runs exclusively. At the join stop all edits, inspect the actual
combined diff for ownership, duplicates and cross-module failures and verify
the final inputs under the [verification tiers](#verification-tiers).
Invalidate affected results after edits. Retain conflicts and rework affecting scope or proof. No partial commits or relaxed review gates.

**Executor completion goal.** An executor creates one durable goal for its
entire executor session: **Complete the coordinator's assignment fully.** It
does not create, replace, reactivate, or update that goal for an S, corrective
brief, implementation P, or resume. The active packet and S brief, rather than
the goal, define the current objective, complete acceptance, stop conditions,
and no-partial-delivery rule. A local smoke, diagnosis, individual gate, or
internal batch does not alter the goal. A material objection or newly discovered
contract change pauses work pending coordinator direction; a corrective brief
then continues under the same goal. The goal is retired only when the executor
session ends or the coordinator transfers or cancels that executor role.

When a separate executor session is assigned, an unreported stop occurs when it
stops active work without reporting progress, a result, or a blocker to the
coordinator. The coordinator checks every five minutes whether that executor is
stopped; when it is and no report was made, the coordinator records one stop
for that S. Reported waiting for coordinator direction is not an unreported
stop.

Only the coordinator may create, admit, re-plan, suspend, close, cancel, or
reorder T packages and their S tasks. The executor may question and execute an
admitted S, and may commit and push only its complete assigned P. It may not
allocate identifiers, admit or expand S scope, create the next S, or close a T.
A finding outside an admitted S is
reported to the coordinator; the coordinator decides whether it is an in-scope
S revision, a later S in the active T, a future T, or a `states/TODO.md` deferral.

A T closes only when its stated completion standard is proven, every in-scope
remaining gap is closed or explicitly transferred through the normal queue/debt
process, and the T-level closure audit completes. Merely completing some S
tasks does not close a T. A T-level audit reviews documentation, code quality,
open debt, task evidence, and applicable rules; it cannot be bypassed by a
passing local implementation.

**Per-S reading index.** Before first work, and again on its first resume, the
executor first follows the selected product's Task Reading Set and then reads
the active packet plus the S-contract, P-lifecycle,
completion-goal, stop, and role-authority paragraphs above. It also reads each
project rule triggered by the packet or change surface. This index is
navigation only; the referenced authorities remain the sole requirements
sources.

**Role cycle.**

Apply the preceding rules in order: coordinator admission under **Request
Lifecycle** and the S contract; executor confirmation or objection, completion
goal, reporting, self-review, and complete-P push; then coordinator
actual-change review and the applicable P-lifecycle outcome.
Coordinator review compares the original request, S brief, packet, applicable
rules, evidence, and actual Git/worktree changes against the exit criteria; an
executor report indexes evidence and cannot substitute for that review.
**Role authority**
and the one-session/two-session review boundary above govern who performs those
steps and whether the review is independent. One-session runs switch to the
coordinator role for that review; a separate-session coordinator review is
independent. A material objection pauses
affected work pending coordinator direction and cannot be overridden by a
request to continue. A mid-S handoff records the
accepted brief, current evidence, unresolved objections, and worktree state
before the receiving session resumes.
## Change Discipline

**Declared change targets.** An admitted T or Td has one numeric task identity
and one product-local packet location, but neither is a restriction on the
target of every later S or P. Each active S declares its allowed change targets
from exactly `NXVM`, `MyNES`, `MyRaidenII`, `runos`, and `Shared`; each P and its one
Git commit have exactly one declared target.

- `NXVM` owns only NXVM code, configuration, documentation, tests, tools,
  artifacts and media declarations. `MyNES` owns the corresponding MyNES
  surface. `MyRaidenII` owns src/app-raidenii, test/app-raidenii,
  assets/myraidenii, docs/myraidenii and its own future tools/configuration.
- `runos` owns `src/app-runos/`, `test/app-runos/`, `cmake/runos/`,
  `tools/runos/`, `assets/runos/` and `docs/runos/` with an independent
  MTSP sequence. Until the layout migration lands, the existing
  `app-runos/` sources, matching tests and private build files retain
  that ownership. Move each once and retire the old root at cutover.
  Root registration and shared selection or publication logic remain Shared.
- `Shared` owns shared component source and tests, including `x86-core-*`,
  shared configuration and shared governance documents.

The five PC-family Apps `app-5160`, `app-5170`,
`app-pc110`, `app-ob300` and `app-default` share one `NXVM` change target
and MTSP sequence. They have independent source, test and artifact roots
and share `docs/nxvm`, `tools/nxvm` and the EXE product version declaration.
This does not add commit-target names
or permit NXVM changes to MyNES or Shared-owned mechanisms.
- An S may name more than one target only when its packet identifies the
  cross-target mechanism, every affected consumer, each boundary, and the
  verification for every target. It delivers one P per target; no P or commit
  may modify more than one target. A required cross-target result is therefore
  split into ordered, independently reviewable P commits.
- A product-led T may therefore deliver NXVM, MyNES, MyRaidenII, runos, or Shared P
  commits when those targets were explicitly admitted. The T identifier remains unchanged
  across those P commits; it is the active task number, not an ownership label.

Reading any sibling or shared path is allowed. A discovered need to change one
is not permission to edit it: revise the active packet with owner approval or
admit a follow-up whose declared targets cover it before editing.

Structural relocation uses `git mv`: repair direct includes and build paths,
run the relevant checks, then continue with the next bounded move. A deferred
issue uses `TODO(High)`, `TODO(Medium)`, or `TODO(Low)` only with a ledger entry
and bounded admission path. Do not leave an equivalent production defect
unclassified after a local fix; apply the similar-issue sweep below. Only an
admitted standalone `Td` task may modify `docs/rules/`. An implementation T or
S must report a needed rule change for separate Td admission; it may not fold
that change into its implementation or governance closure.

Every successful task or subtask commit must be pushed to its configured remote
immediately. Do not accumulate local completed commits or defer the push until
the end of a task package. A push failure blocks acceptance, task closure, and
completed-result reporting until it is resolved, or until the owner explicitly
approves and the task evidence records a bounded deferral and recovery
condition. It does not block a report that specifically identifies the push
failure and awaits further instruction.

## Similar-Issue Sweep

Every implementation task that fixes a source, behavioral, compatibility, or
architecture defect must close the defect class, not only its first observed
site. Its active task packet and completion evidence must record a
**similar-issue sweep** containing:

- the defect class and the original reproducer or observation;
- the repository scope and exact search commands or static queries used. The
  default scope is all tracked production source, tests, build descriptions,
  and task/governance records relevant to the defect class; every exclusion
  needs a short reason;
- every production-path hit and its disposition: fixed, not applicable with a
  reason, or deferred into `states/TODO.md` with priority, owner/boundary, and an
  admission task or gate; and
- the post-fix result, including a focused regression. When the defect class
  is mechanically detectable, add or update a closure/static gate so the same
  forbidden shape cannot return through another path.

The sweep is not a request for unrelated cleanup: a hit outside the active
scope is deferred or causes an owner-approved scope change. A task may mark the
sweep not applicable only for work that cannot correct a defect class, such as
standalone documentation; it must state that reason. A defect-fix task cannot
complete with an undocumented production hit or an untracked deferral.

## Work Identifiers

Numeric `T` identifiers are reserved for implementation tasks. A standalone
governance, roadmap, architecture, audit, or other documentation task is
identified as `M<milestone> Td`, where `d` literally means documentation. It
does not allocate a numeric task identifier, advance a task-version artifact,
or create a runnable-output requirement. It also has no task-history record;
its commit and current-status summary are its durable evidence. A multi-step
documentation task may use `M<milestone> Td S<subtask>`.

Design or contract work that is an explicit prerequisite of implementation
belongs to the admitted implementation task's subtask sequence. Before that
admission it remains an unnumbered Queue candidate; do not allocate a numeric
`T` merely to make prospective work look task-shaped.

Every commit subject starts with its actual change target so the multi-App
history is readable without opening the diff. Use exactly one of `NXVM`,
`MyNES`, `MyRaidenII`, `runos`, or `Shared`. `Shared` names only a shared-component or
root-governance P; a product prefix names only its respective product surface.
One P changes exactly one target.
Do not use a product prefix for a shared-source change merely because that
product's packet admitted it.

MyRaidenII has its own MTSP and numeric T sequence, independent of NXVM and
MyNES. Its owner-approved milestones are M0 planning and M1 implementation.
Standalone M0 governance/design uses Td; implementation T1 is allocated only
on M1 admission. A new product's bootstrap may admit Shared registration and
the old product's queue transfer explicitly, with one target per P as above.

The resulting subjects are
`<target> M<milestone> Td [S<subtask>] P<part>: description` for a standalone
documentation task, or
`<target> M<milestone> T<task> S<subtask> P<part>: description` for an
implementation task and its task-specific design work. The `T<task>` element
is always the currently admitted task number, even when its P target differs
from the product that hosts the active packet. For example:
`MyNES M6 T38 S1 P1: reconcile product layout` and
`Shared M5 T537 S4 P1: repair repository boundary`.

## Linear Identifier Allocation

The selected product's `states/QUEUE.md` holds ordered but unnumbered candidates.
A candidate enters that Queue only after its proposal is stored in the selected
product's `proposals/`. Allocate the next numeric task identifier only when the
owner approves one candidate and it becomes that product's active packet; at
that transition, create its `history/M<milestone>-T<task>-<name>.md` main
record. At task closure, retain the proposal by moving it to
`history/M<milestone>-T<task>-<name>-proposal.md`. When a candidate or
task is withdrawn and will not be implemented, clean up or retain its proposal
and main record according to the documented retention decision. Reordering,
withdrawing, or refining an unapproved candidate consumes no identifier.
Numeric tasks therefore exist only while active and after closure in
implementation history. Allocate them in strict ascending order; never skip an
identifier and never reuse a closed subtask identifier. An owner-reopen is the
sole task-level exception and is governed below.

Allocate implementation subtask (`S`) and standalone documentation (`Td S`)
identifiers strictly after the latest used identifier in their own sequence.
Historical records and any historical discontinuity do not become reusable
capacity. Later identifiers continue from the latest used identifier and never
fill a historical gap.

Git commit subjects prove the immutable `P` history. The coordinator reconciles
that history with the selected product's packet and task records before allocating
its next identifier; a commit's target prefix is not its task-sequence owner.
`states/CURRENT.md` task-level rows determine whether the latest numeric task is
closed: a `| T<n> |` row is closed; a `| T<n> S<m> |` row is retained progress
for the one latest open numeric task. This is a required manual review, not an
implemented Git/status check in the structural script. Historical cross-product
identifiers retain their recorded hosting context; do not renumber old commits.

The packet's `Identifier Mode` explicitly declares `New`, `Continuation`,
`Corrective`, `Owner-Reopen`, or `Governance` so allocation is inspectable before code changes
begin:

- `New` requires the latest numeric task to have a task-level closure row (or
  no numeric history), allocates the selected product's next `T`, and starts at `S1`.
- `Continuation` requires retained progress for the latest open numeric task,
  uses that same `T`, and allocates exactly its next unused `S`.
- `Corrective` requires no open numeric task and may use only the most recently
  closed numeric `T` with that task's next unused `S`.
- `Owner-Reopen` requires an owner rejection of the immediately prior closure
  after its successor was admitted then withdrawn before implementation; it
  uses only the rejected task's next unused `S`.
- `Governance` allocates the next milestone-local `Td S` and never allocates a
  numeric implementation task.

The only corrective exception is narrow: when there is no active task, the
most recently closed **numeric** task may receive its next unused subtask for
an in-scope corrective repair. It must preserve that task's scope, run its
normal evidence, update that task's developer artifact and SHA-256 record, and
close again before a new task is admitted. It cannot reuse a closed `S`, fill a
missing identifier, add unrelated work, or bypass a queued task. Standalone
`Td` work and older numeric tasks have no such exception.

A design milestone is not complete until it has produced the bounded Task and
subtask breakdown for its immediate implementation milestone. The breakdown
maps each task to an approved decision, contract, regression set, acceptance
result, and stop condition. Do not pre-create or activate implementation tasks
from an earlier milestone: their shape is an output of the preceding design
gate, not an early roadmap prediction. Research work likewise approves one
bounded breakdown for each admitted implementation increment.

A subtask completes only when scoped behavior works, focused tests pass,
established corpus entries remain valid, applicable local rule invariants pass
or have an owner-approved exception recorded, and its commit records compact
tracking, verification, and provenance facts where needed. A later governed
history-consolidation task may replace completed per-task documents with a
milestone summary; Git history remains the detailed evidence source.

**Test closure.** [Verification tiers](#verification-tiers) govern delivery.
Keep task filters transient and preserve selected names, rationale and outcomes
in the run evidence. Apply full integration at numbered S and T exit unless
the owner has explicitly scoped a particular exit. Standalone documentation
runs its applicable governance checks.

**Long-running build and test execution.** Run a complete build, unit suite,
integration suite, or other command that can outlive an interactive command
output interval in a persistent, pollable terminal session. Poll that same
process to completion; do not repeatedly launch it through a short foreground
execution interval that can terminate it partway through. A partial build or
test has no verification value and must not be reported as a failure or pass.
Use configured Ninja parallelism and the persistent project ccache directory
where available, but do not represent cache hits as a substitute for linking
targets or executing the required suite.
Documentation/design tasks apply only the rules relevant to their artifact and
do not manufacture runtime verification requirements. Standalone `Td` work
does not create a task artifact or change the current artifact version.

## Command and automation tools

On Windows explicitly select cmd.exe as the command interpreter. Use the
first suitable option in this order for interactive work and automation.

1. CMD commands and .cmd or .bat files.
2. CMake, including cmake -P.
3. JavaScript running on Node.js.
4. Purpose-built C programs and tests.

Use native Git, Ninja, CTest, compilers and other required native tools
directly from the permitted environment. Choose the next option when the
previous one cannot handle the task reliably, for example structured
sample analysis or native timing instrumentation. Apply this order to
inline commands, temporary files, ignored build directories, diagnostics,
test orchestration, log parsing, evidence, builds and publication.

Do not use Python or PowerShell. This includes implicit shell defaults,
inline code, script hosts, wrappers, generated commands and child processes.
If the environment forces a prohibited interpreter and cannot switch,
report the limitation and leave that operation pending. Do not route
around the restriction. Preserve work already in flight at adoption.

Before reusing automation, inventory tracked and relevant local scripts,
check the selected shell, inspect launchers and follow their actual
child commands, including generated build and test actions. Check staged
paths and invocation changes at review. A filename search alone cannot
prove compliance. Preserve historical evidence. Port required workflows
before their next use and compare inputs, exit codes, coverage, artifacts,
timeouts and failure records. Leave unrelated archives and frozen trees
intact. These rules grant no exception to verification or delivery gates.

Run `repository.automation` on each selected Windows graph to check
script paths, literal launchers, Ninja commands and CTest registrations.
Review dynamic commands and ignored task inputs separately.

## Documentation Governance Gate

Every task and standalone `Td` closure runs:

```bat
cmake "-DREPOSITORY_ROOT=." "-DPRODUCT=<product>" -P tools/shared/verify_documentation_governance.cmake
```

The shared structural check validates the root rules plus the selected product's
reading-set links, required files and absence of product-private rules. It also
rejects unordered Queue bullets; it does not validate packet fields, identifier
allocation, all links, or semantic consistency. Failure blocks closure.
Coordinator review separately checks those facts against the packet, Git history,
Queue/proposal dispositions and current evidence; record the result explicitly. Passing this gate proves structural consistency only;
it does not prove that Queue, history, baseline, evidence, and current runnable
source truthfully agree. Coordinator closure review must inspect the actual
changes and apply the [Documentation Rules](DOCUMENT.md) authority matrix and
its status-retention limits to every changed document.

## Milestone Closure Evidence

Before an implementation milestone closes, final evidence maps the current
source graph to roadmap exits, applicable rules, open TODO deferrals, and
current evidence. An earlier pass, clean compile, or fixture-only smoke cannot
close a changed runnable path. Supporting `etc/` checklists do not supersede
the applicable architecture, coding, source, or execution authority.

Every configured gate identifies build, execution, or static inspection.
A claimed runtime gate invokes its registered CTest cases and fails on nonzero
results; compiling a smoke executable is build coverage only. Source-shape and
inventory checks remain named static gates.

## Required release variants

Use flat `assets/` for the two Windows frontends and all selected backends.
Keep one user-owned nxvm.ini. A private change qualifies affected DLLs
with verified matching hosts. Shared changes expand to the consumer union.
Do not ship import libraries or overwrite user configuration.

| Owner | Required images | Host PE |
| --- | --- | --- |
| Shared frontend | nxvm32.exe, nxvm64.exe | x86, x64 |
| Default | default32.dll, default64.dll, defaultwhp.dll | x86 software, x64 software, x64 WHP |
| MyOB300, MyPC110 | ob30064.dll, ob300whp.dll, pc11064.dll, pc110whp.dll | x64 software, x64 WHP |
| My5160, My5170 | 516064.dll, 517064.dll | x64 software |
| MyRaidenII, MyNES | 32.dll, 64.dll after the App key | x86 software, x64 software |
| RunOS preview | runoswhp.dll | x64 WHP |

WHP is a distinct backend on x64. For a selected product and for a full
publication, verify every required suffix independently. A second x64
software executable, renamed copy, stub, silent fallback or build-tree
probe cannot satisfy WHP. Verify actual guest execution on a virtual
processor, the product's functional checkpoint and its lifecycle. Report
missing platform capabilities or incompatible guest semantics explicitly.
An engineering preview must be identified as such and does not satisfy
release acceptance.

For Shared imports and changes, follow [verification scope](#verification-scope)
through every direct and indirect consumer. The full matrix contains two EXEs and 14 DLLs
including the x64 RunOS preview.
Reject unexpected hardware variants. Software alone cannot certify a WHP
receiver.

All variants share the product's current revision, banner identity and
adjacent INI. The four-part NXVM release declared by NXVM_BACKEND_ABI
identifies the compatible host and backend set. Use 0.M.T.S for the
release milestone, task and subtask (M5 T620 S6 gives 0.5.620.6).
P identifies a commit only and never appears in the version.
Keep this tag for compatible private updates. An incompatible change to
layout or required services needs an explicit revision and a coordinated
release. Verify the proposed index before pushing any image change.
Never expose mixed incompatible images on the release branch.
Identifiers are never reused or allocated out of queue order.
Standalone documentation creates no EXE. For either suite,
an unchanged destination still requires current candidate verification.

Before S closure verify the expected file set, PE architecture, source
commit, backend, identity/banner, product kind and SHA-256 per variant.
Run the applicable cached tests. Unit targets cannot replace product
builds. Deploy, commit and push changed images in product-scoped P commits.
An unchanged verified hash needs no binary commit. Missing, stale or
unverified variants and missing or failing toolchains block S closure.
After verifying replacements
remove superseded EXEs and DLLs in the same product commit. Preserve configurations,
media, snapshots and all other unrelated files. Retain historical binaries
only in Git history.

Only the frontend consumes [common]. Load the named adjacent backend literally.
Each DLL reads its product section and ignores other products. Keep one
section per family across all supported widths and execution variants.
Each DLL fixes one profile and CPU backend. Share the release recipe and revision declaration.
Build only implemented profiles admitted as runnable. The toolchain selects
the host architecture. Task records map identifier to revision. Current alone
identifies the admitted targets and baseline. Local builds are not release
evidence. Smoke executables stay in the build tree. Design-only
work creates none. Do not bundle protected media or Microsoft binaries.

A current product artifact is a stripped Release build with no compiler debug information; this never removes an admitted runtime debugger, and Debug builds are for development and gates only.

Each PC DLL fixes its retained profile. MyOB300 reads its owner-supplied System
Card at run time. No profile subdirectory or generated replacement INI is
required. Preserve owner INI contents and media references. The PC products
retain the one task revision. Original default-386 hardware is the NXVM App.

## Build Tree Hygiene

Reusable build data lives under `build/.ccache/` and `build/.ninja/`.
Only those two real directories may exist directly under `build/`.
Resolve disposable paths from ignored root `temp.ini` using the ntvdm64
layout (`[temp]`, absolute `Path`, positive `MaxMB`). Only the local
`temp.ini` sets the budget for the dedicated NXVM root. Reject missing,
redirected, foreign or over-budget workspaces. Route tool temporaries,
candidate assets, test files, logs, diagnostics and generated packages
there. Preserve published assets, source inputs, reviewed receipts and
verified external tools separately from disposable work. RunOS VHDs
remain in their approved media directory. At each S boundary, wait for
owned processes, retain necessary proofs and remove owned scratch. Verify
usage and report anything still in use or of unknown ownership. Optional
ccache uses the repository cache, `build/.ccache/tmp` and a5G maximum, fixed
in generated compiler commands even for direct `cmake --build`. Disabled
configurations clear old launchers. Never delete or relocate a user's global
cache; explicitly select the repository cache when querying statistics.

Root CMake owns Ninja directory validation and cache routing through
`cmake/BuildEnvironment.cmake`. Stable compiler/architecture/configuration
trees live below `.ninja`, for example `gcc-x64-release` and `gcc-x86-release`.
Enabling/disabling ccache does not create a second tree. Other genuinely
distinct configurations may have stable names there, never M/T/S/P-keyed
copies. Reconfigure old trees at the new location; never move their absolute
CMake metadata. Objects, libraries, generated compiler inputs, CMake metadata
and Ninja dependency logs stay in their owning build tree. Preserve valid
cache state across commits and task switches.

Misplaced output blocks the next build.
Each active packet names its temporary directory, owner, time/size/no-progress
budgets and cleanup. Do not hide task logs, probes, screenshots, copied media
or research in any of these directories. Reusable tooling belongs in tracked tools/test.

### Stable scratch paths and handle lifetime

For every App and Shared build, test, diagnostic and delivery round, default
to `<temp>/current/` for disposable output. Reuse the same directory and
filenames across rounds and retries. Use stable subpaths for incompatible
configurations, owners and concurrent slots, for example
`<temp>/current/runos/x64/slot-0/`. Reuse a slot once its previous users
have exited. Avoid new directories keyed by task, timestamp, attempt or
random ID. Record exceptions for required isolation, tool constraints,
product media rules or immutable evidence. Keep persistent build trees,
caches and published files at their established locations.

Before reuse, verify ownership and preserve required evidence. Truncate
or replace spent outputs in place. Remove stale files that could affect
discovery or be mistaken for fresh results. Never share a writable slot
between live jobs or clear the entire shared scratch root.

Limit Windows handle and memory pressure during long sessions. Close
owned files, streams, pipes, mappings and process handles as soon as their
last consumer finishes, including on error paths. Reap owned children.
Path reuse alone cannot release handles. After evidence transfer, remove
spent temporary files at the earliest safe stage boundary using the scoped
cleanup procedure below. Do not wait for S or T closure. Report locked
paths and their owners, then retry cleanup after release. Do not create
a succession of new paths to work around a locked file.

Every build, test, diagnostic or delivery round owns its temporary files
across all Apps and Shared. Before starting, identify the exact scratch
paths, owner and byte budget. Check free space against peak simultaneous
copies and other active reservations. Reuse an approved read-only source
only when the test contract allows it. Keep required isolation and Direct
write tests on private copies.

On success, failure, timeout or cancellation, stop and wait for owned
children and close handles. Capture results, hashes and necessary failure
evidence first. Use the cleanup owner below to remove this round's spent
fixture copies, generated disks, probes, captures and temporary scripts
before retry, handoff or completion. After interruption reconcile leftovers
before restarting. Never sweep another run, a shared input, user media,
published artifacts, required receipts or persistent caches.

Recheck owned paths and record removed counts, bytes and remaining paths
in the round result. For each necessary carryover record its owner, size,
reason and cleanup trigger. Recheck at that trigger and reconcile at S exit.
Report cleanup failures alongside the original result. Unexplained residue
blocks round closure. Scope checks to owned paths in a shared workspace.

Keep generated test disks, captures and runtime copies outside persistent
cache directories. Preserve compiler and Ninja state. A misplaced runtime
file remains disposable only after proving its producer, exact location and
lack of build or test consumers. Require a scoped cleanup-tool operation
and reviewed bytes before removing such files. If the tool cannot safely
select them, record the blocker and fix that boundary separately. Never
clear a cache to clean up a test.

Never kill unrelated work for cleanup or delete the entire build root.

`node tools/shared/clear_build.js` is the one cleanup safety owner: explicit
workspace-relative targets, preview by default, `--apply` to remove. It checks every
target before any deletion, rejects links/junctions, traversal, Git data and
persistent cache paths, and requires exact reviewed hashes for sensitive
config/media/research/archive files. A hash pins reviewed bytes, not their
ownership/disposability; the caller must establish that separately.
`--tasks-exited` is an acknowledgement, not process detection: the caller must
actually verify no task uses the targets.
Unknown ownership stops deletion. An old Git checkout requires independent
origin/status/local-commit review, not a blanket generated-file exemption.
Supply each reviewed digest with `--reviewed SHA256=workspace-relative-file`.
Use `--require-clean` to require no disposable children after a reviewed batch.
Cleanup tests invoke the real tool; configuration tests invoke real CMake.
Documentation checks inspect documentation only, not duplicate cleanup policy
or preset parsers. Tooling-only governance does not refresh unaffected product
binaries or require real-device tests. Product artifacts remain under assets
according to their separate retention/identity contract.

Runnable evidence records the emitted identity/banner and version. Changing
identity, version, or cutover state requires an approved subtask and regression
evidence. For a legacy coupled system, record a runnable full-source baseline
before subtractive refactoring; an isolated import gains neither behavior nor
weaker source, asset, licensing, or test rules. Differential debugging is a
bounded experiment: record both implementations, inputs, event schema,
checkpoints, masks, instruction/time/no-progress budgets, and cleanup owner; it
is neither a runtime dependency nor a substitute for focused owned tests.

## Recorder Trace Containment

Raw instruction recording is ignored and potentially unbounded. A subtask must
declare a unique ignored output path, wall-clock/no-progress/byte budgets,
process-tree cleanup owner, and retained checkpoints before launch. Byte budget
is hard: recorder stops before it, or the harness monitors growth and kills the
whole launched process tree on first excess; timeout alone is insufficient.

Use a fresh name beneath the configured temporary root, reserve twice the
byte budget before launch, and never reuse an earlier trace path. After any
outcome, wait for exit, verify its handle is closed, record final
size/checkpoint, and delete raw trace unless the approved subtask retains it
for immediate diagnosis. Block the next run while an owned process or trace
remains. A legacy recorder without an in-process cap is diagnostic-only through
this harness; its raw output is never fixture, baseline, release artifact, or
committed evidence.

Do not advance a milestone merely because individual code exists. The roadmap
owns milestone goal, scope, and exit conditions; its active subtask owns exact
commands, expected markers, budgets, and stop conditions. `breakdown.md` is an
index only and cannot close a milestone.
When a release cadence is established, an owner-designated implementation
milestone creates an immutable snapshot branch from a verified `main` commit
before its successor begins. Design and research work has no default snapshot
obligation, though the owner may require one for a specific approved
deliverable.

Escalate to the owner if a license choice, protected asset, incompatible source
license, undocumented Windows mechanism, or change to the direct-launch product
boundary becomes necessary.

## Verification tiers

Ordinary builds, Small and Full suites and formal publication use the
same non-PGO compiler policy. Retain supported Release IPO/LTO. Never
train, import counters, reuse profiled candidates or publish experiment
outputs on those paths. Run profile-guided comparisons only with the
standalone workload in a separate experiment tree. Treat old product
profile caches as stale and regenerate affected outputs before delivery.

### Delivery cadence

- **P implements.** Follow the coding and architecture standards throughout.
  Inspect the change, fix known defects immediately and select the smallest
  sufficient checks. Preserve the complete delivery and independent review
  requirements. No routine benchmark, complexity report or eight-item
  checklist per P, helper or development round.
- **S verifies functionality.** Demonstrate the stage outcome, correctness
  and integration with the full suite under the exit rules below. Record failures,
  fixes and residual obligations. Do not require a separate quality or
  performance audit. Timing needed to prove a feature such as a bounded
  stop, or to diagnose a concrete failure, remains part of that proof.
- **T audits the result.** Once the required behavior exists, perform one
  [task audit](#task-audit) on the cumulative scope, including performance.
  Combine final S and T checks on identical inputs. Revalidate affected
  evidence after any fixes. Preserve functional, release and milestone gates.

### Verification scope

Trace source, ABI, generated inputs, fixtures, configuration and execution
through all direct and indirect consumers. Record impact by product, host,
backend and machine profile, expected lanes, deadlines and exclusions.
The five PC Apps remain separate verification targets. Record expected
coverage and escalation triggers, then reconcile against the actual diff.
Use this analysis for implementation checks, target selection and extra
acceptance. Uncertain impact requires full integration. Preserve independent
package, firmware, real guest, storage, ROM, native desktop, input, audio,
MIDI and hardware requirements. Document unsupported combinations with
configuration evidence. A missing prerequisite blocks that run.

Use the actual change since the accepted baseline, including staged,
unstaged, untracked, deleted and renamed inputs. Use the cumulative diff
for S and T closure. Record the baseline and affected set in the evidence.
Exclude assets from test scope. Verify installed images independently.
An assets-only change does not require a product delivery. App test-only
changes qualify candidates without replacing installed images.
When every changed input is private to one App, build its complete cached
graph, publish only its required variants, and run its full units and
mandatory checks. For example, private RunOS changes select only the
RunOS x64 WHP preview, RunOS units, link and governance checks, and the
tier's RunOS integrations. Keep unrelated Apps' releases byte-identical.
Never refresh unrelated timestamps or stage their receivers.

For a shared change take the union of all transitive consumers and the
changed packages' independent tests. Include all Apps if all consume the
change. For mixed work use the union across paths. Repository-wide tools,
unknown reach, missing baseline or explicit whole-repository acceptance
require the complete matrix. Do not infer narrower coverage from the last
commit, clean status, product name or a requested integration subset.
Extend the scope before acceptance if an additional consumer appears.
Unrelated concurrent changes must stay out of the delivery and its Git
allowlist. Stop on overlapping ownership.

### Outward deployment

For each App and Shared task start at the changed owners. Follow actual
build, link, data and test edges toward consumers, never recursively
qualify a dependency just because a consumer links it. Use the
[Windows entries](../../tools/README.md#shared-and-app-layers) and record
the baseline, selected components, consumers, variants and exclusions.
Separate production build, test support, unit, integration and release
targets. A focused component or App command is not proof for omitted
consumers. A stack or whole matrix is for an explicit baseline, changed
global inputs or unresolved reach.

Reuse valid inner artifacts in place. Do not recompile, relink, execute
their tests, refresh their stamps or publish their binaries for an outer
change. Do not force a fresh configure tree or regenerate changing inputs
to achieve isolation. Missing or incompatible objects require only the
necessary prerequisite build. Changed headers, generated data, compile
definitions, flags, tools, host width, backend or test fixtures invalidate
the affected identities. Record why the scope grew. A missing object alone
does not require testing an unchanged owner. Failure recovery retains
original evidence and coverage constraints.

Release time belongs to the outer product. Pass it into composition,
refresh only the requested products and verify the installed stamps.
If a frozen dependency forces a rebuild, record the blocker and obtain
a coordinated upstream update. Never mask it with object edits, stale
timestamps, local forks or changes to frozen files.

### Canonical qualification

Use one canonical production and test graph per supported Windows ABI.
Component and App selections request targets and owner inventories in that
graph. Give each source one producer per effective compilation contract,
each link one output owner and each test one registration and execution per
distinct obligation. Share discovery across consumers. Never count a cache
hit as eliminating a scheduled action. Report per-source actions, links,
owner inventories, case origins, execution and recovery counts. Identify
real ABI, instrumentation, backend, fixture, lifecycle and release
proof distinctions. Neither a second directory nor a second inventory
alone creates a second obligation.

Independent package checks mean component-owned tests in the canonical
graph and a separate packaging contract check on changes to standalone
entry points, dependency declarations, packaging or toolchain contracts.
Keep isolated configuration and build capability. Check isolation by
configuring and inspecting the affected package graph without a parent
or sibling build. Exercise a distinct compile, link or runtime contract
when one actually differs. Do not routinely rebuild or execute a copy
of the same corpus. Preserve the frozen inputs and negative checks.
An explicit package qualification must remain available.

Use the same standard entry and environment on failure recovery.
Before repeating unrelated work report any mismatch invalidating the
whole run. Never silently turn a targeted recovery into a full run.

### RunOS integration boundary

Task headings do not restrict other Apps. Select by actual inputs and
consumers. Keep resource leases for shared workspaces, desktops and
publication. A selected RunOS full suite requires its complete guest
suite. A historical restricted receipt cannot qualify another owner.

### Isolated Windows tests

Except for the RunOS choice below, run every automated Windows test
batch on a fresh private desktop using
the repository launcher. This includes build foundation self-tests,
discovery, gates, L0 through L3, individual cases, diagnostics, negative
probes, retries and resumed work, including direct commands outside the
suite entries. Launch test children there or on another private desktop.
Hidden windows, a separate console or a process supervisor alone do not
provide desktop isolation.

Never switch the user's desktop, steal focus, read or inject interactive
input, capture the user's screen, change their clipboard or cursor state,
or expose windows, prompts or test audio to the user. Direct interaction
at test-owned resources only. If isolation cannot be established or is
lost, stop the affected run and report failure. Never fall back to the
interactive desktop or require the user to stop working. Preserve process
tree supervision, deadlines, resource leases and cleanup on every exit.
Verify the launch path and include parent and child desktop identity
checks in launcher acceptance.

**RunOS exception.** RunOS tests and their test children may use either
a private desktop or the user's interactive desktop. Select the desktop
before launch. Interactive RunOS tests may present their own windows and
accept input directed to them. Keep unrelated user activity untouched.
Shared checks and other products in the same run remain isolated. A
failed private launch never authorizes an automatic switch. Preserve
supervision, deadlines, resource leases and cleanup in either mode.

### Verification depth

Use two suites, small and full. Build foundation owns required setup and
all self-tests of the build, test and delivery mechanisms across every
layer. Audit by the behavior under test, including nested checks in tools,
fixtures and gates. This covers Git handoff, impact selection, publication,
workspace, toolchain, process and desktop isolation, registration, scheduling, coverage and receipt validation.

Keep synthetic tests of the checkers themselves out of routine suites,
including standalone runs. Validate changed rules with targeted positive
and negative evidence. Invoke package checks directly for shared inputs.
Run applicable infrastructure tests once per distinct contract in the current
invocation. Preserve real width-specific, link and runtime checks.
Include package-local self-tests when running that package independently.
Account for them under build foundation without duplicating execution or
requiring a parent repository. Only actual prerequisites block startup.
Independent checks may overlap other work. Every required failure blocks
acceptance. Report foundation coverage and elapsed time separately and
reconcile the full inventory including embedded checks.

L0 owns shared AB units including the host.
L1 owns CD units. Public packages support independent and joint execution
with declared dependencies. L2 owns private App units.
L3 owns integrations outside public packages, including actual host
interaction and backend composition. Run package gates with their owners
and repository governance once per applicable delivery. Keep existing package proofs,
ABI checks and service inspections. Independent layer requests are
diagnostic and cannot stand in for delivery. Report selection, results
and measured times separately without adding overlapping wall times.
L2, L3 and either suite accept one or more product targets or the whole
product set. A full repository request includes every layer. An explicit
delivery must cover the entire known change impact or fail before writes.
Keep cross-owner parallelism and resource leases.

Fix the affected set before choosing a tier. For this same set only the
integration selection varies. Local diagnostic subsets never count as a
delivery. The [entry owners](ARCHITECTURE.md#windows-entry-ownership)
and [test contract](CODING.md#windows-qualification) apply to every tier.

| Delivery | Integration selection |
| --- | --- |
| Small suite (small) | None. |
| Full suite (full, default) | Every supported integration, including owner-managed media and hardware checks. |

1. Build the complete cached Release graph for affected products, widths,
   backends, profiles, independent components, tests and helpers. Reuse
   Ninja and repository ccache. One writer per tree, eight total slots.
   Default to eight for build, test and delivery. Smaller diagnostic budgets
   are allowed. Share the ceiling across widths. Apply the
   [isolated Windows test rules](#isolated-windows-tests) at every entry.
   Never touch sources or flush caches to force freshness. Each release
   requires a fresh App entry object, a timestamp within that build,
   and recorded candidate hash, revision, PE, backend and banner.
   Prove that two unchanged cached builds refresh the owning object,
   reuse ordinary objects and advance the embedded identity when
   commissioning a timestamp path, after a change to that mechanism,
   its entry source, target wiring, toolchain or configuration, or if
   the matching proof is missing. Retain both hashes and times with the
   mechanism inputs and link the proof when reusing it. An unchanged
   verified mechanism needs one fresh link per selected variant.
   No prior executable substitutes for a new release.
2. Publish [every required variant](#required-release-variants) of each
   affected product, including RunOS when selected. Preflight the whole
   set, allowlisted paths and verified inputs before writing. Stage and
   journal replacements with recoverable originals. Preserve other writers,
   INIs, firmware, media and snapshots. Restore missing receivers. Report
   completed and pending destinations, rollback and recovery limits.
   Recheck installed SHA-256 and embedded identity against each candidate.
   No rebuild between publication and tests.
3. Run all units for affected Apps and components, all applicable checks and the
   selected integrations. Match actual passes to the plan. Preserve partial
   results, failures, retries and unresolved publication state. Any failure
   blocks later stages. Standalone testing does not authorize publication.
4. With explicit Git authorization, review the actual diff against the
   task allowlist, including additions, deletions and both rename paths.
   Check staged names and bytes, reject mixed ownership, recheck inputs and
   receiver hashes, and commit only the reviewed tree with the expected
   parent. Never stage the whole workspace. Verify the resulting tree.
5. Check the actual remote baseline, push the exact commit to its intended
   ref and read the full remote ID back. Repeat by owner for separate P
   commits. Technical qualification alone cannot complete delivery.

Use a fresh managed run-* evidence directory per invocation. Record commands, tool
versions, Git baseline, source and build input digests, product matrix,
timings, stage outcomes, exits, candidate and receiver identities and
test evidence. Staged continuation must revalidate successful predecessor
receipts and current inputs. Changed reviewed content requires new review.
Only identical final inputs can reuse coincident evidence. Follow
[build hygiene](#build-tree-hygiene) after compact evidence transfer.

P checks may be focused. S closes with full-suite functional proof. Numeric T
closure requires the full suite on the cumulative final candidate and the audit
below. Standalone Td requires governance and actual-change review only.
Existing owner-approved exceptions stay scoped to their recorded work.

### Task audit

At numbered T closure review the complete T diff against its starting revision, including tests,
build wiring and all rounds. In the existing evidence record give each
of the [eight gates](CODING.md#eight-review-gates) its own verdict, evidence
location, finding and correction or justified inapplicability. Reconcile
planned and executed counts, failed or skipped cases, timing and remaining
risk. A blanket pass, missing evidence or unresolved violation blocks
closure. After a correction re-establish full-suite coverage on final inputs
and update the audit. Self-review complements coordinator review.
Explicitly address performance, cyclomatic complexity, component and file
boundaries, simplification, internal and external dependencies, source/test
correspondence, execution efficiency and architectural and code symmetry in that same review.

## Test ownership and execution

Before running, expand CTest selections with --show-only=json-v1 and inspect nested
scripts, fixtures and build dependencies. Map each required check to one
invocation. Combine overlapping selections and remove duplicate registrations
or direct calls already included by a wrapper.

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

## Task performance

At T closure measure the smallest repeatable workload exercising each
affected performance-sensitive path on the integrated result. Reuse valid
measurements from required functional work. Run dedicated benchmarks
only when needed by the T outcome or an observed issue. Do not add
speculative infrastructure before the behavior exists.
Declare the baseline, correctness marker, work units, repeat count, noise
rule, time budget and regression limits first. Use identical inputs and
host settings, warm up, alternate order and run serially without competing
builds or tests. Separate instrumented diagnostics from release timings.

Record configuration, wall and host CPU time, a path-specific metric,
sample count, failures, median, spread, relevant tail latency and change
from baseline. Keep raw evidence. A first working path establishes its
baseline. Label incomparable work explicitly. For non-runtime changes
measure the affected build, tool or check and explain the exclusion.
Never treat missing data as zero. Preserve product-specific requirements.
Incorrect results, unexplained regressions or inconclusive required
comparisons block acceptance.
