# M5 T594 - Shared x86 execution architecture and latency

S61 closed at b7a6d90be. S62 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S62. One session, coordinator and executor. |
| Admission And Approval | Standing owner approval for continued x86 performance and structural simplification including X86 Core and automatic closure after qualification. |
| Objective | Remove unnecessary 486 previous-instruction prefix walks and PUSH/POP classification while retaining E.2 address dependency clocks. |
| Non-goals | No guest timing change, profile workaround, cache, second decoder, new API or change to other components. |
| Reference Baseline | Clean b7a6d90be. S52 fixed-work program and existing 486 dependency fixture. |
| Candidate Proposal | Only SP writers can yield an exemptible dependency. Only SP-only intersections can lose the one clock. Keep ordinary base dependencies and first/continuation behavior. |
| Files And ABI Surface | X86 Core cpu_instructions.c, cpu_timing_model.c, existing nominal timing cases and manifests. Approximate source +15/-18, tests +2/-0. All 16 receivers NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII. |
| Applicable Rules | Guide, CONTRIBUTING, execution, architecture, coding, document rules, NXVM layout, architecture, roadmap, queue and source policy. Preserve CPU-only instruction ownership. |
| Verification | Dual-width no-PGO S52 fixed workload, exhaustive register-mask and exemption comparison, 486 nominal and repeat regressions, train matching counters, cached publish all, specialized gates and full unit and integration suites. |
| Expected Markers | Same executed counts, ticks and EDX, preserved address penalties, all suites pass, 16 matching identities. Report source and Release separately. |
| Asset Needs | Existing approved build inputs only. No firmware, configuration or master media edits. |
| Reporting Requirements | Explain selection and exclusions, diff, measured cost, test and publication receipts, pushed review. |
| Stop Conditions | Owned build/t594-s62 under 512 MiB. Hidden background, 600s per screen, 1800s builds and 2400s suites. Investigate mismatch, preserve old caches. |
| Exit Criteria | Verified optimization, scoped pushed delivery and cleanup, independent actual review under standing authorization. T594 stays open. |
| Original Owner Request | Optimize x86 simulator execution, eliminate unnecessary work through direct paths and short circuits. |
| Similar-Issue Sweep | All opcode-history and previous write-mask users, interrupt and reset edges, mixed POP dependencies, prefix capture, earlier keyboard and device dispositions. |
