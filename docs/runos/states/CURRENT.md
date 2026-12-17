# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S6 P1 after 4a1064beb. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Owner read and accepted the SP2 OEM terms and authorized F8 in this guest. |
| Objective | Locate the black screen after NTLDR on the post-copy SP2 disk. |
| Non-goals | No guest patches, firmware changes, DMA, APIC or desktop acceptance in S6. |
| Reference Baseline | 4a1064beb and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | runos App validation, preview and docs. Local isolated desktop controller. No Shared ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | Professional loader, execution samples, device traffic, guest progress or stop. |
| Asset Needs | Main owns build/t8s6, 12 GiB, 5 min no progress, 30 min per trial. Overlay on private copy only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Reproduce and localize the first boot blocker, verify release and unchanged checkpoint. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Compare cold and automatic boot, distinguish missing paint from execution stall. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
