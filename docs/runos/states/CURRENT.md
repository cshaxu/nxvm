# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S18 P1 after 0a3ccb6a1. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Standing owner approval for non-frozen Shared changes. |
| Objective | Identify the installed SP2 HAL and loaded storage, display and input drivers on a diagnostic boot copy. |
| Non-goals | No product or master image change. Do not count a logged boot as an unmodified cold trial. |
| Reference Baseline | 0a3ccb6a1 and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | RunOS evidence and local scratch, no ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | New boot log, loaded driver names, PE identity, disk integrity and limitations. |
| Asset Needs | Main owns build/t8s18, 15 GiB, 5 min without activity, 30 min per trial. Disposable VHD only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Separate installed files from runtime evidence and verify the published preview. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Check input, display, RTC, capacity and media errors including post-Setup logs. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
