# M5 T594 - Shared x86 execution architecture and latency

S52 is coordinator-accepted after pushed research a02ae0d62. No active S packet.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Evidence and boundary |
| --- | --- |
| S50 publication retained | Source ed77e8b65; sixteen published EXEs and 1,528 dual-width unit/integration cases qualified. |
| S51 training investigation | Expanded PGO candidate rejected; integrated execution remains the optimization target. |
| S52 timing reuse selected | [Exact patch and proof](../etc/evidence/t594-s52-retirement-handoff.md). Forty existing fixture executions pass; no-PGO fixed-work results match. Captures reduced 40%; actual x64 prompt 78.659/78.256s is not a stable boot gain. Production/assets unchanged. |

S53 receives the exact +6/-2 Core machine.c local timing reuse and source
manifest update, cached full dual-width unit/integration qualification,
sixteen-product build/publication/identity checks, and actual released PC110
receiving. Preserve all owner inputs and the existing control boundaries.
No new persistent state, public API, PGO change or permanent test is required.
This selected candidate must be integrated, not returned to an indefinite list.
The overall startup latency objective remains open.
