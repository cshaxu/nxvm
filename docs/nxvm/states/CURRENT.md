# M5 T594 - Shared x86 execution architecture and latency

S51 is coordinator-accepted after pushed research 925f4137c. No active S packet.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).

| Progress | Evidence and boundary |
| --- | --- |
| S50 implementation/publication retained | Source ed77e8b65; sixteen released EXEs and 1,528 dual-width unit/integration cases qualified. |
| S51 actual PC110 startup research accepted | [Evidence](../etc/evidence/t594-s51-integrated-startup.md). Current x64 actual pen prompt 67.671s versus expanded-training candidate 71.454s; reject candidate. All 1,513 source/test/asset hashes unchanged. |

Next admission targets the Core execution/pending-retirement handoff. Establish
its finite stop/reset/debug/READY/refresh/fault/budget/event boundary ledger
before removing repeated dispatch. Compare identical no-PGO guest work and
state/tick/order, then receive at the real PC110 pen-location prompt. No
firmware bypass, second clock, product fast path or unproven boundary skipping.
The remaining latency is not solved; S51 is evidence, not an acceleration release.
