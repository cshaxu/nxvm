# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T4 S2. |
| Admission And Approval | Owner approved continuous M0 after T3. |
| Objective | Exercise 8042, PS/2 IRQ1/12 and A20. Show measured console speed and IRQ rates. |
| Non-goals | No DMA qualification until S3, no external firmware, disk or Shared changes. |
| Reference Baseline | 4c2430f09 |
| Candidate Proposal | [PC Board](../proposals/m0-pc-board.md). |
| Files And ABI Surface | A owns app-runos/src/board/pc.c pc.h and input.c input.h. B owns boot.c and boot.h. Main owns integration, tests, docs, preview and Git. C independently reviews. No public ABI. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Scoped Large. Input reaches guest and A20 memory effects survive reset. Check speed units and pause exclusion. |
| Expected Markers | Make/break, aux and A20 results via monitor. Guest/host seconds and IRQ rates. |
| Asset Needs | Main owns build/.ninja/runos. Serial, 60 s cases. 5 min idle and 30 min total per run. |
| Reporting Requirements | Review, verify published binary, archive evidence and push. |
| Stop Conditions | Broken control, stale IRQ, missing public access or frozen diff. |
| Exit Criteria | Manual keyboard and time readout in published preview. |
| Original Owner Request | Publish each S and finish M0. |
| Similar-Issue Sweep | Inspect Board defaults, no FDC, IRQ masks, calendar and clock ownership. |
