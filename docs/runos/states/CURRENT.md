# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S17 P1 after 5cdbc8f2a. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Standing owner approval for non-frozen Shared changes. |
| Objective | Seed RunOS RTC once per machine creation and check automatic startup and logon on an independent S16 copy. |
| Non-goals | No binary patches, firmware changes, new devices or independent cold acceptance in S17. |
| Reference Baseline | 5cdbc8f2a and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | RunOS composition, board, corresponding tests, docs and preview. No Shared change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | CMOS date, weekday and century, DOS boot, automatic SP2 startup and valid desktop date. |
| Asset Needs | Main owns build/t8s17, 15 GiB, 5 min without activity, 30 min per trial. Disposable VHD only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Verify RTC initialization, record automatic startup outcome and publish the preview. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Check input, display, RTC, capacity and media errors including post-Setup logs. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
