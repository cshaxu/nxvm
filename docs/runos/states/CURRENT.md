# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S7 P1 after 1bb5d2338. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Standing owner approval for non-frozen Shared changes. |
| Objective | Capture and present generic VGA mode 12h on the SP2 post-copy boot. |
| Non-goals | No guest patches, firmware changes, DMA, APIC or desktop acceptance in S7. |
| Reference Baseline | 1bb5d2338 and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | Shared x86-nxvm chips/video and tests, manifests. NXVM, MyNES, MyRaidenII receiver releases only. runos preview, version, tests and docs. No Shared ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | Shared Large Windows x86/x64, units, x64 integration, specialized gates, standalone, strict, static, PGO, 19 artifacts and three WHP checks. App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | 640x480 pixels, DAC, screen transitions and actual client capture. |
| Asset Needs | Main owns build/t8s7 and standard Ninja roots, 40 GiB, 5 min idle without activity, 2 h per gate. Overlay on private copy only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Visible mode 12h and verified releases. Keep later boot progress separate. |
| Original Owner Request | Use the available SP2 source and finish M1 with hand-testable releases. |
| Similar-Issue Sweep | Check full and unchanged snapshots, conversion, legacy EGA and C&T isolation. First splash had smeared glyphs. Include generic VGA read-mode 1 compare mask and latch tests in the same video path. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
