# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T9 S3 P1 after a88f635e9. |
| Admission And Approval | Owner explicitly admits T9 and prioritizes performance. Prior approval covers non-frozen Shared under separate attribution. |
| Objective | Eliminate redundant halted queries and per-dot blanking work without changing guest time. |
| Non-goals | No guest changes, new hardware, replacement drivers, parallel backend or relaxation of timing and input checks. |
| Reference Baseline | [T8 S20 and S21](../history/M1-T8-sp2.md#s20-guest-restart), 0.1.0012, S19 cc0036107c38 and SoftPC 0ff23afa. |
| Candidate Proposal | [WHP execution and scheduling](../history/M1-T9-execution.md). |
| Files And ABI Surface | Shared x86-core-whp and x86-nxvm with mirrored tests, 19 receivers, RunOS preview and evidence. No API change. |
| Applicable Rules | RunOS reading set, shared architecture, coding, documentation, source policy and execution rules. |
| Verification | Serial isolated WHP x64 Overlay trial, release control, App Large both links, preview and image hashes, frozen trees, governance and remote Git. |
| Expected Markers | S3 promotion protocol, Shared Large both widths, integration, independent builds, product controls and hashes. |
| Asset Needs | Main owns build/t9s3, 24 GiB, 10 minutes per guest, 2 hours per build lane, stop after 5 minutes without activity. Independent private copies only. |
| Reporting Requirements | Brief each S, report milestones and publish a manual preview at each exit. Seven gates at T closure. |
| Stop Conditions | Unexplained time loss, missed IRQs, unbounded stop, changed base, frozen drift or unstable evidence blocks optimization. |
| Exit Criteria | S3 promotion protocol, Shared Large both widths, integration, independent builds, product controls and hashes. Verify preview and retain failed observations. |
| Original Owner Request | Continue through T9, fix demonstrated costs and plan hardware upgrades. |
| Similar-Issue Sweep | Compare boot, preparation, logon idle and shutdown. Check timer, device, input and display work before moving ownership. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 S1 | [SP2 interval attribution](../history/M1-T9-execution.md) through 9d1193fa4. |
| T9 S2 | [Deadline and operand attribution](../history/M1-T9-execution.md) through a88f635e9. |
