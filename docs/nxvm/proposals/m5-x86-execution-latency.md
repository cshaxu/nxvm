# M5 candidate for shared x86 execution latency

This candidate receives the open performance work from
[T593 stage closure](../history/M5-T593-ob300-performance.md).
[Queue](../states/QUEUE.md) owns order. Start with the P46 qualification
recorded in the [T593 evidence](../etc/evidence/t593-s6-decoded-execution.md).

Compare fixed guest instruction counts, ticks and outcomes while
separating host thread CPU time from wall time. Measure CPU execution,
routed memory and event scheduling through the existing execution
path. Protect device event order, fetches, faults and timing grades.
Use short equivalent probes to isolate and rank shared changes before
running the full guest workload on each selected batch.

The combined 8042/RTC candidate and DMA transaction candidate stayed
outside the release. Revisit each independently when it addresses a
measured cost.

Apply the original [guest budgets](../etc/evidence/t591-s4-ob300-dos-baseline.md),
including a one-second DIR-to-prompt result on each host width, with
real-guest boot and native interaction evidence. Record RDP and
Windows observations separately from DOS. Shared production changes
require sixteen receivers and full dual-width unit and integration
qualification. The withdrawn standalone ROM Windows candidate
requires a separate owner decision to resume.
