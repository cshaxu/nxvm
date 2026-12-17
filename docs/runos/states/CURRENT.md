# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S5 P1 after a54a874ee. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Owner read and accepted the SP2 OEM terms and authorized F8 in this guest. |
| Objective | Advance original SP2 Standard PC text Setup through file copy and first restart on a fresh Direct clone. |
| Non-goals | No guest patches, firmware changes, DMA, APIC or desktop acceptance in S5. |
| Reference Baseline | a54a874ee and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | runos App validation, preview and docs. Local isolated desktop controller. No Shared ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | F8, original FAT16 partition, source preservation, copy and reboot. |
| Asset Needs | Main owns build/t8s5, 12 GiB, 5 min no progress, 30 min per trial. Direct on fresh clone only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Confirm text copy and first restart, disk bounds, source and preview hash. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Compare both HAL paths, distinguish keyboard, display and machine halt. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
