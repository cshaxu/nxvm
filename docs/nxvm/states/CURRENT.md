# M5 T594 - Shared x86 execution architecture and latency

S37 is accepted and closed after pushed research delivery `00d44bd5c`.
T594 remains open; no S is active between this acceptance and S38 admission.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[History](../history/M5-T594-x86-execution-latency.md)

## Next receiving step

S38 will implement S37's scalar Debug-value copies and private retirement
formula-input reuse. The exact designs, preservation requirements and double-width
screens are in the [research evidence](../etc/evidence/t594-s37-instruction-handoff-research.md).
Expected production diff: two existing X86 Core files, +15/-8, net +7;
no new public API, persistent state, memory path or fixture framework.
The unsafe opcode filter is rejected; entry checkpoints and non-scalar copies
remain intact. S38 requires its own packet before editing production, affected
profile retraining, cached double-width qualification and sixteen-product release.

## Current runnable baseline

S36 production and all sixteen EXEs remain unchanged at `6af91bd96`.
S37 is research only; its fixed-work gains are not a Windows desktop release claim.
All sixteen artifact and eleven owner-input hashes match the S36 receipt.
The owned research scratch has been cleaned; stable Ninja/ccache trees remain.
