# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T12 S3 accepted at P3. S4 pending. |
| Admission And Approval | Owner authorized Shared outside the eight and IDE DMA. Only actual consumers, Windows only. |
| Objective | Connect BAR4, PCI bus master and deferred ATA service to the private RunOS machine. |
| Non-goals | No new controller identity, no LBA48 or guest driver assumptions. |
| Reference Baseline | T12 S2 86270af73, SP2 S19, SoftPC 05ced949. |
| Candidate Proposal | [PCI IDE](../history/M1-T12-ide.md). |
| Files And ABI Surface | RunOS board, machine, private test, product and CMake only. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | Full private RunOS delivery, native WHP, DOS, SP2 and frozen checks. |
| Expected Markers | Real BAR4 transfers, direction, status, reset, unchanged PIO boot, identify driver selection. |
| Asset Needs | build/t12s3, disposable media and Overlay, 120 s per boot. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Real DMA data and lifecycle evidence, PIO fallback, publish one RunOS receiver. |
| Original Owner Request | Complete PCI, then high performance display, then bus master IDE and LBA48. |
| Similar-Issue Sweep | Check masked and device ranges, direction, table wrap, aliases and incomplete transfers. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
