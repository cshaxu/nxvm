# runos documentation guide

Develop in the NXVM main worktree on master. RunOS retains its own
M/T/S/P sequence and [product plan](states/QUEUE.md). The original
runnt branch is historical.

## Task Reading Set

Read [Current](states/CURRENT.md), the active brief if present,
[Execution](../rules/EXECUTION.md) and [Contributing](../../CONTRIBUTING.md)
before changes. Use [Documentation](../rules/DOCUMENT.md) for governance,
[Queue](states/QUEUE.md) and [Roadmap](design/ROADMAP.md) for admission,
and [TODO](states/TODO.md) for unplanned debt.

For product work read [Goal](design/GOAL.md), [Architecture](design/ARCHITECTURE.md),
[Code quality and layout](design/CODING.md), [UI](design/UI.md), [shared architecture](../rules/ARCHITECTURE.md)
and [coding rules](../rules/CODING.md). Read the [source policy](etc/operations/policy/source-policy.md)
before research, media or imports.

Read the [seven review gates](../rules/CODING.md#seven-review-gates),
[verification tiers](../rules/EXECUTION.md#verification-tiers) and
[performance plan](design/PERFORMANCE.md) for task acceptance. Review
[hardware research](etc/hardware.md), [shared dependencies](etc/components.md)
and the [reuse proposal](proposals/shared-reuse.md) before selecting a Board.

## Product records

[App checks](../../app-runos/README.md) · [Supporting records](etc/README.md) ·
[Proposals](proposals/README.md) · [History](history/README.md)

## Preview delivery

Every implementation round publishes a directly runnable x64 WHP preview
at [assets/runos/runos.exe](../../assets/runos/runos.exe) with the current
[manual steps](../../app-runos/README.md). Verify the deployed binary,
identity, architecture, dependencies, functionality and SHA-256 before
acceptance. Track replacements in Git. Record the unchanged verified hash
if inputs are unchanged. Never substitute a test harness. This preview
is separate from the 19 formal artifacts. Keep the task audit at T closure.
