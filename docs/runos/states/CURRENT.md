# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T11 S5 accepted at P3. T11 closed. IDE pending. |
| Admission And Approval | Owner approved display after T10 and before IDE. Owner approved impact-based delivery at P2. Windows only, no frozen edits. |
| Objective | Qualify linear frame damage, transfer cost and final T11 delivery. |
| Non-goals | No external driver source, host install, signing bypass, acceleration or disk controller change. |
| Reference Baseline | S4 def0b57f3, 0.1.0016, SP2 S19, SoftPC 05ced949. |
| Candidate Proposal | [Linear display](../history/M1-T11-display.md). |
| Files And ABI Surface | RunOS guest source, matched tests, build and host display contract. No public Core ABI changes. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | Private Windows RunOS impact, cached build, preview, all units, links, governance and integrations, real guest verification, frozen and Git checks. |
| Expected Markers | Idle, sparse and full frames, VGA return, 800x600 guest display, paired cost. |
| Asset Needs | Local build/t11s5, isolated Overlay clone, 12 GiB, two hours per lane, 120 s per boot, five minutes without progress. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Accept only measured gains, preserve frames and close seven T checks. |
| Original Owner Request | Complete PCI, then high performance display, then bus master IDE and LBA48. |
| Similar-Issue Sweep | Check boot VGA, palette, linear ownership, address width and driver binding. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
