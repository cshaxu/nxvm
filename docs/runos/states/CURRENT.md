# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T11 S1 accepted at P2. S2 pending. |
| Admission And Approval | Owner approved display after T10 and before IDE. Owner approved impact-based delivery at P2. Windows only, no frozen edits. |
| Objective | Identify a viable SP2 driver and interface on the actual installation before device work. |
| Non-goals | No driver installation, third-party import, product change or hardware claim in S1. |
| Reference Baseline | T10 69a2f3316, 0.1.0015, SP2 S19, SoftPC 05ced949. |
| Candidate Proposal | [Linear display](../history/M1-T11-display.md). |
| Files And ABI Surface | RunOS evidence and local read-only inventory only. No ABI change. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | Windows Medium per queue. Private implementation selects RunOS cached build, x64 WHP preview, all RunOS units and integrations, link and governance checks, live DOS and SP2, frozen IDs, Git and remote. Reconcile cumulative impact before exit and expand per queue. |
| Expected Markers | Boot switches, installed files, driver requirements, provenance and reproducible route. |
| Asset Needs | Local build/t11s1, isolated Overlay clone, 12 GiB, two hours per lane, 120 s per boot, five minutes without progress. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Select a testable driver route or document the precise blocker. Recheck unchanged preview identity. |
| Original Owner Request | Complete PCI, then high performance display, then bus master IDE and LBA48. |
| Similar-Issue Sweep | Check boot VGA, palette, linear ownership, address width and driver binding. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
