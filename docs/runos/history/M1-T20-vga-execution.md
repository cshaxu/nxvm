# T20 VGA execution

[Proposal](../proposals/m1-vga-execution.md). Keep each operation ordered
and committed once. Use T13 evidence, no historical reruns.

| Batch | Required evidence | Status |
| --- | --- | --- |
| S1 | Automatic isolation, shared unit and release coverage, guest selection, receipt identity | Active |
| S2 | Actual instruction distribution, VP handback, bounded software execution, paging, flags and bus order | Pending |
| S2 | Pending IRQ, NMI, DMA, deadline, cancellation, mapping and code changes, fault, reset and partial progress | Pending |
| Exit | Matched workload, exits and wall time, SP2 visual checkpoint, preview, seven gates | Pending |

Do not infer product performance from a synthetic trace or waive the
event at operand 19 to obtain the longer speculative run.
