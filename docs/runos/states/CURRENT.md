# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M0 T4 S1. |
| Admission And Approval | Owner approved continuous M0 after T3. |
| Objective | Wire public AT PIC, PIT and CMOS. Deliver an interrupt counter on the console. |
| Non-goals | No firmware imports, disk, Shared or frozen edits. DMA and input acceptance in S2. |
| Reference Baseline | 764f205ed |
| Candidate Proposal | [PC Board](../proposals/m0-pc-board.md). |
| Files And ABI Surface | A owns app-runos/src/board/pc.c and pc.h. B owns app-runos/src/board/boot.c and boot.h. Main owns integration, tests, docs, assets/runos and Git. C read-only. No public ABI. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Scoped Large x64 Release. Check counter advances across reset and report RTC memory. |
| Expected Markers | IRQ0, CMOS 0700h, p/r/b/r/q. |
| Asset Needs | Main owns build/.ninja/runos. Serial, 60 s cases. 5 min idle and 30 min total per run. |
| Reporting Requirements | Review, verify published binary, archive evidence and push. |
| Stop Conditions | Broken control, stale IRQ, missing public access or frozen diff. |
| Exit Criteria | Real AT timer in published v0.0.0004. |
| Original Owner Request | Publish each S and finish M0. |
| Similar-Issue Sweep | Inspect Board defaults, no FDC, IRQ masks, calendar and clock ownership. |
