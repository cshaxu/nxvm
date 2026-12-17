# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M1 T8 S1 P1 after 27be1b077. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Prepare the disk inside RunOS. |
| Objective | Isolate default and Standard PC HAL stops on the T6 Setup checkpoint. |
| Non-goals | No guest patches, firmware changes, production fixes or installation acceptance in S1. |
| Reference Baseline | 27be1b077 and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | runos documentation and local diagnostic probes only. No ABI or release input change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | Menu, hardware inspection, F5 selection, final frame, VP exit and device evidence per variant. |
| Asset Needs | Main owns build/nt8preview, build/t8s1, 8 GiB, 90 s per boot, 5 min idle, 30 min total. Overlay on checkpoint clone. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Identify first divergent hardware boundary with a reproducible trace, verify manual preview, scope the next fix. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Compare both HAL paths, distinguish keyboard, display and machine halt. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
