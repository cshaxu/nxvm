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

## S1 P2 research correction

The owner rejected P1's depth and explicitly prohibited S1 closure. The corrected
brief requires decisions, proof and implementation design within S1 rather than
assigning open research to later S tasks. Production remains at 50860418a;
P1's governance commit is 6765715991b56b6f64cb27beaa03dd8743904b56.

The executor traced lifetimes/mutators and used existing cached build trees for
36 selected tests on each width plus isolated candidate and negative experiments.
The [detailed report](../etc/evidence/t594-s1-research-design.md) records exact
semantics, counts and known limits; [JSON](../etc/evidence/t594-s1-research-results.json)
archives source/log hashes and results without machine-local paths.

Six local designs are selected. Completed observation and post-DMA refresh
mutants fail existing/extended fixtures as intended. The initial plain-write
candidate's invalid-boolean bypass is corrected. The prior transaction candidate
passes its old checks but fails a new synchronous BEGIN-state observation on
both widths and is rejected. No rejected alternative is assigned to a later S
as unfinished design. The implementation sequence is narrowed to Core S2,
chip-local S3 and final reconciliation S4.

S1 remains open for owner acceptance. No tracked src/test, manifest, INI or EXE
change, desktop/RDP run, real firmware boot or whole-repository qualification
belongs to this corrective research. Its documents do not claim that the
selected changes alone meet the inherited usability budget.

Coordinator review of the corrected evidence checked the positive and negative
results, exact source scope and unchanged release inputs. Documentation
governance and whitespace checks passed. Generated large scratch outputs are
cleaned after all owned workers exit; small replay material remains while S1 is
open. P2 is a research correction, not S1 closure or implementation admission.

## S1 P3 acceptance and S2 admission

On 2026-12-04 the owner approved execution of the completed research. A final
combined Core substitution passed nine existing fixtures per width (18/18),
without source, test or artifact changes. The sanitized S1 record now includes
that result. Coordinator reviewed P2's actual seven-document diff, all A1-A11
dispositions and the combined evidence; S1 is closed as research, not product
performance qualification. No unresolved design is transferred to implementation.

S2 is admitted for the four Core designs A1/A4/A7, with the active packet owning
the exact scope and receiving gates. S3 chip work and S4 final latency review
remain planned. S1 replay sources are retained only as S2 implementation inputs;
S2 owns their final cleanup. All research subprocesses have exited.
