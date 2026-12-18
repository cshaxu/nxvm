# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T12 S2 accepted at P7. S3 pending. |
| Admission And Approval | Owner authorized Shared outside the eight and IDE DMA. Only actual consumers, Windows only. |
| Objective | Add opt-in ATA DMA command sequencing and a stopped Board operation. |
| Non-goals | No RunOS DMA announcement, PCI BAR4 or LBA48 in this S. No changes to original PIO timings. |
| Reference Baseline | T12 S1 fa500b346, T11 SP2 S19, SoftPC 05ced949. |
| Candidate Proposal | [PCI IDE](../history/M1-T12-ide.md). |
| Files And ABI Surface | Shared x86-nxvm chips/hdc and board-base, matched tests and manifests. Affected Windows receivers by owner. No Core ABI edits. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | HDC protocol and board tests, independent components, full affected delivery, RunOS guest and formal receiver checks, PGO, frozen and Git. |
| Expected Markers | IDENTIFY, transfer mode, deferred media transfer, IRQ, error and SRST, legacy PIO unchanged. |
| Asset Needs | Local build/t12s2, existing provisioned Windows assets, Overlay clones, two hours per lane, 120 s per boot. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Checked ATA DMA sequencing in shared fixtures, disabled by default. Publish affected products and RunOS manual preview. |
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
