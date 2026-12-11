# M5 T594 - Shared x86 execution architecture and latency

S45 is accepted and closed at pushed research delivery `d3bbb9f2e`.
T594 remains open; no S packet is active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Task | Retained progress |
| --- | --- |
| T594 S45 | Actual MyPC110 pen-location endpoint identified; selected lazy asynchronous access-timing isolation in X86 Core. No-PGO x64 real pair 95.350 to 87.594 seconds, identical visual endpoint and successful lifecycle/input checks. Eight focused dual-width regressions and fixed-work equivalence pass. [Research and exact implementation receiver](../etc/evidence/t594-s45-pc110-design.md). |

Production and all sixteen published artifacts remain the unchanged S44
baseline. The prototype is not a release and no new full-suite qualification is
claimed. The next planned S46 integrates the selected CPU mechanism, strengthens
only missing existing-fixture assertions, performs full required qualification
and publishes sixteen EXEs. No owner decision is pending; standing automatic
admission applies. The overall performance goal is not complete.
