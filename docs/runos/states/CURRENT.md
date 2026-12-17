# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M1 T9 S1 P1 after T8 closure 7f02647ab. |
| Admission And Approval | Owner explicitly admits T9 and prioritizes performance. Prior approval covers non-frozen Shared under separate attribution. |
| Objective | Attribute the SP2 preparation wait through logon and select the first measurable execution or scheduling fix. |
| Non-goals | No guest changes, new hardware, replacement drivers, parallel backend or relaxation of timing and input checks. |
| Reference Baseline | [T8 S20 and S21](../history/M1-T8-sp2.md#s20-guest-restart), 0.1.0012, S19 cc0036107c38 and SoftPC 0ff23afa. |
| Candidate Proposal | [WHP execution and scheduling](../history/M1-T9-execution.md). |
| Files And ABI Surface | S1 local diagnostic link, release comparison and RunOS evidence only. No shipped ABI change. |
| Applicable Rules | RunOS reading set, shared architecture, coding, documentation, source policy and execution rules. |
| Verification | Serial isolated WHP x64 Overlay trial, release control, App Large both links, preview and image hashes, frozen trees, governance and remote Git. |
| Expected Markers | Menu, network preparation, logon. Separate VP exits, host CPU, guest clock and capture cost. |
| Asset Needs | Main owns build/t9s1, 12 GiB, 10 minutes per run, stop after 5 minutes without activity. Independent private copies only. |
| Reporting Requirements | Brief each S, report milestones and publish a manual preview at each exit. Seven gates at T closure. |
| Stop Conditions | Unexplained time loss, missed IRQs, unbounded stop, changed base, frozen drift or unstable evidence blocks optimization. |
| Exit Criteria | Identify a discriminating next experiment with evidence. Do not infer release gains from diagnostics. |
| Original Owner Request | Admit T9. Performance is the most serious issue. |
| Similar-Issue Sweep | Compare boot, preparation, logon idle and shutdown. Check timer, device, input and display work before moving ownership. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
