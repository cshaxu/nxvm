# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S9 P1 after a235c1c1b. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Standing owner approval for non-frozen Shared changes. |
| Objective | Reproduce incomplete Setup wizard drawing on the release and trace VGA writes on an equivalent diagnostic copy. |
| Non-goals | No binary patches, firmware changes, new devices or desktop acceptance in S9. |
| Reference Baseline | a235c1c1b and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | runos evidence, local diagnostics and preview. No production changes. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | Release wizard frames, graphics controller modes and write disposition. |
| Asset Needs | Main owns build/t8s9, 15 GiB, 5 min no progress, 30 min per trial. Disposable VHD only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Isolate the missing drawing path with a matched release comparison and verify the preview. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Check all planar modes, register selection and full versus partial writes. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
