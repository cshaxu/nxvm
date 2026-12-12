# M5 T594 - Shared x86 execution architecture and latency

S62 closed at ecfa8e9cd. S63 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S63, single session coordinator and executor. |
| Admission And Approval | Standing owner approval for PC110 boot optimization and architectural review. |
| Objective | Locate the remaining host work from start to the pen prompt on the actual released system. |
| Non-goals | No source, product, timing, media or configuration changes. No PGO attribution. |
| Reference Baseline | Clean ecfa8e9cd and S59 5c925e5c2 release. |
| Candidate Proposal | Separate BIOS, DOS and application observations, sample host execution and inspect the largest repeated costs for direct paths. |
| Files And ABI Surface | NXVM evidence and coordination records only. |
| Applicable Rules | Guide, CONTRIBUTING, execution, coding, architecture, documentation, roadmap, queue, layout and source policy. |
| Verification | Private desktop copies on x64 and x86, separate x64 sampling, full frame CRC, input hashes, documentation, LF and diff checks. |
| Expected Markers | Pen checkpoint 640x475 CRC 68a22286 and normal pause, resume and exit. |
| Asset Needs | Private staging of released binaries, PC110 INI, both CMOS seeds and two overlay disks. |
| Reporting Requirements | Comparable endpoints, phase costs, limitations, decisions, actual diff review and remote state. |
| Stop Conditions | Owned build/t594-s63 only, 512 MiB, 180 seconds per launch plus 90 seconds supervisor cleanup. Stop on endpoint mismatch or original input change. |
| Exit Criteria | Record measured bottlenecks and disposition of architectural candidates, review, clean scratch and push. |
| Original Owner Request | Continue x86 optimization for PC110 startup, examine direct routing, decoupling, short circuits and unnecessary special cases or defenses. |
| Similar-Issue Sweep | Contrast CPU, device, scheduler, memory and presentation costs before selecting implementation work. |
