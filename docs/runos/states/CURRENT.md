# RunOS status

No active S. M1 T8 remains open. [S4](../history/M1-T8-sp2.md)
accepted ee9e11406. [Preview](../../../assets/runos/runos.exe) 0.1.0008.
Next candidate S5 P1 continues Standard PC text Setup on a fresh
Direct clone after the owner resolves the license decision.
Retain independent desktop and installation verification.

## Reviewed packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S4 P1 after 2dd6c1c2b. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Prepare the disk inside RunOS. |
| Objective | Install fixed legacy PCI configuration on RunOS Board for SP2 Standard PC. |
| Non-goals | No guest patches, firmware changes, DMA, APIC or installation acceptance in S4. |
| Reference Baseline | 27be1b077 and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | runos App board, session, driver, revision, build, tests, preview and docs. No Shared ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | BIOS disk boot, F5 selection, Host, IDE and ISA config readback, reset, original DOS, F5 Standard PC Welcome and Enter. |
| Asset Needs | Main owns build/nt8preview, build/t8s4, 8 GiB, 90 s per boot, 5 min idle, 30 min total. Overlay on checkpoint clone. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Verified executable reaches interactive Setup. Preserve disk and keyboard behavior on DOS. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Compare both HAL paths, distinguish keyboard, display and machine halt. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
