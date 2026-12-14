# runnt status

## Current work

No active implementation packet. M0 Td S1 covers Shared P1 registration
and runnt P2 migration. Local checks passed. Publication remains pending.
No numeric T, executable, guest results or asset baseline exists.
See [candidate packages](QUEUE.md) and [unplanned debt](TODO.md).

## Local review

Compared the migrated design at 0ec7131 with NXVM 362777e64. Verified
product ownership, the independent ordered queue, relative links and the
absence of a private rules tree. All four product governance checks passed.
Ninja configuration passed with the other products disabled and runnt both
on and off. The enabled run passed runnt.governance and the disabled run
registered no runnt tests. No shared runtime or peer product was modified.

## Migration scope

| Field | Required record |
| --- | --- |
| Identifier Mode | M0 Td S1, Shared P1 and runnt P2 |
| Admission And Approval | Owner requested migration to a separate NXVM worktree, product governance and self-contained app-runnt roots at 362777e64. |
| Objective | Register runnt and migrate the approved Direct Loader design. |
| Non-goals | No guest execution, software CPU integration, binary release or edits to peer apps. |
| Reference Baseline | NXVM 362777e64 and predecessor design 0ec7131. |
| Candidate Proposal | Owner selected the independent App composition. |
| Files And ABI Surface | Shared discovery, governance and opt-in build registration, docs/runnt and app-runnt. No ABI. |
| Applicable Rules | Shared execution, document, architecture and coding rules. One target per commit, product-local state, no reverse dependency. |
| Verification | Check all four product guides, configure with runnt enabled and disabled, run the runnt CTest, inspect changes and links. |
| Expected Markers | Four governance passes, runnt test present only when enabled. |
| Asset Needs | None. |
| Reporting Requirements | Report branch, local revisions, verification and untested runtime. |
| Stop Conditions | Stop for conflicting ownership or unrelated changes. |
| Exit Criteria | Local scaffold passes review. Track publication separately. |
| Original Owner Request | Move the design to NXVM as runnt with app-local source, test, CMake and tools. |
| Similar-Issue Sweep | Check peer product registration, shared checker, guide links and old product references. |
