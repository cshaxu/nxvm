# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T10 S2 accepted at P3. S3 pending. |
| Admission And Approval | Owner approved PCI before display and IDE. Owner approved impact-based delivery at P2. Windows only, no frozen edits. |
| Objective | Implement I/O and 32-bit memory BAR ownership, probing, decode, relocation and reset on bus zero. |
| Non-goals | No guest driver, new exposed function, DMA advertisement, bridges to other buses or move of fixed ATA ports. |
| Reference Baseline | S1 15c106248, 0.1.0015, SP2 S19, SoftPC 05ced949. |
| Candidate Proposal | [PCI and resources](../history/M1-T10-pci.md). |
| Files And ABI Surface | App Board, Session, driver, mirrored tests, preview and release receivers by owner. No public Core ABI change. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | Windows Medium per queue. Private implementation selects RunOS cached build, x64 WHP preview, all RunOS units and integrations, link and governance checks, live DOS and SP2, frozen IDs, Git and remote. Reconcile cumulative impact before exit and expand per queue. |
| Expected Markers | Size masks, partial writes, enable, move, stale address removal, conflicts and reset, unchanged boot identity, native keys and SP2 preparation. |
| Asset Needs | Local build/t10s2, isolated Overlay clone, 12 GiB, two hours per lane, 120 s per boot, five minutes without progress. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Test device proves live resource access through Machine, both links pass and deployed WHP preview boots. |
| Original Owner Request | Complete PCI, then high performance display, then bus master IDE and LBA48. |
| Similar-Issue Sweep | Review configuration lanes, CF9, warm and cold reset, interrupt identities, reserved ranges and alias paths. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
