# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T4 S3. |
| Admission And Approval | Owner approved continuous M0 after T3. |
| Objective | Exercise DMA arbitration and close AT board validation. |
| Non-goals | No external firmware, disk, public ABI or Shared edits. |
| Reference Baseline | dd307ee63 and cumulative T4 from 764f205ed. |
| Candidate Proposal | [PC Board](../proposals/m0-pc-board.md). |
| Files And ABI Surface | A reads DMA owner. B writes boot.c/h only. Main owns integration, tests, measurements, docs, Git and assets/runos. C reviews independently. |
| Applicable Rules | Guide, architecture, execution, documentation, coding, source policy and contributing. |
| Verification | Scoped Large and T-level seven gates. Repeat DMA copy across reboot, validate controls and IRQ markers. Exclusive deployed console after warmup, three runs, active 3 s each, report process CPU, latency from request to ack, guest drift. Keep failures. |
| Expected Markers | DMA memory, keyboard, mouse, IRQ0/8, A20, time and clean exit. |
| Asset Needs | Main owns build/.ninja/runos. Serial, 60 s cases. 5 min idle and 30 min total per run. |
| Reporting Requirements | Review, verify published binary, archive evidence and push. |
| Stop Conditions | Broken control, stale IRQ, missing public access or frozen diff. |
| Exit Criteria | Published console, measured Board behavior, T4 review and archive. |
| Original Owner Request | Publish each S and finish M0. |
| Similar-Issue Sweep | Inspect Board defaults, no FDC, IRQ masks, calendar and clock ownership. |
