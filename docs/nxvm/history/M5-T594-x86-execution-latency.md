# M5 T594: Shared x86 execution architecture and latency

Owner admission: 2026-12-04, former queue candidate 5, after T593 stage closure.
Baseline: f08d8a031, with published production through 50860418a.

[Proposal](../proposals/m5-x86-execution-latency.md) defines scope and planned
receivers; [Current](../states/CURRENT.md) owns active status.

## S1 research

The [architecture ledger](../etc/evidence/t594-s1-execution-architecture.md)
records static findings, rejected shortcuts and estimated implementation scopes.
No production, test, manifest, INI or EXE changes belong to this research batch.
Historical performance numbers are explicitly not a new measurement.

The executor inspected the current execution, timing, memory/port, timeline,
board-deadline and adapter paths and reconciled the held T593 candidates.
Coordinator actual-change review confirmed the six documentation paths,
unchanged remaining queue order, next task allocation and no runtime changes.
NXVM documentation governance and `git diff --check` passed on 2026-12-04.
The research delivery leaves S1 open for owner review; it does not admit the
speculative public contracts described as constraints in the ledger.
