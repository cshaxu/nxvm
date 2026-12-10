# M5 T594 - Shared x86 execution architecture and latency

S17 is coordinator-accepted and closed after release c7148d142 under the owner's
automatic optimization acceptance. No S packet is currently active. T594 remains
open: Windows desktop latency is not solved.

[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md) |
[S17 evidence](../etc/evidence/t594-s17-primary-timing-classification.md)

The private classifier reduction is integrated, all sixteen EXEs are published
and pushed, and each width passes 716 unit and 48 integration tests. The native
pair has lower icon-interval CPU/cycles but higher cumulative wall time; no
uniform desktop speedup is claimed. Further generic CPU/memory/device cost
research needs its next bounded packet. Lib/Emulator and App source remain
unchanged. Research scratch was reviewed and cleaned after process exit.
