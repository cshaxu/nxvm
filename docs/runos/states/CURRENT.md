# RunOS status

No active packet. Owner pause after T8. No next task admitted.
[Manual preview](../../../assets/runos/runos.exe) · [Instructions](../../../app-runos/README.md#windows-2000-professional-sp2-oem-preview).

## Reviewed packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T8 S21 P1 after 8d4a49ae9. |
| Admission And Approval | Owner approved continuous M1 and supplied SP2 OEM instead of SP4. Standing owner approval for non-frozen Shared changes. |
| Objective | Audit cumulative T8, measure controls, verify boot reads and close for owner pause. |
| Non-goals | No product or master image change, no independent installation. |
| Reference Baseline | 8d4a49ae9 and SoftPC 0ff23afa frozen trees. |
| Candidate Proposal | [SP2 desktop](../proposals/m1-preinstalled.md) and [coverage](../history/M1-T8-sp2.md). |
| Files And ABI Surface | RunOS evidence and local scratch, no ABI change. |
| Applicable Rules | Guide reading set, source policy, shared architecture, coding, execution and documentation rules. |
| Verification | App Large x64 WHP, both links, registered RunOS tests, PE, firmware and disk hashes, isolated preview and diagnostic comparison. Frozen trees, governance and Git. |
| Expected Markers | BIOS and IDE reads, bounded controls, matched workloads and seven findings. |
| Asset Needs | Main owns build/t8s21, 15 GiB, 5 min without activity, 30 min per trial. Disposable VHD only. Preserve private media. |
| Reporting Requirements | Main owns integration, preview and push. Brief each S. Seven gates and performance at T closure. |
| Stop Conditions | Media mismatch, unresolved ownership or frozen drift. |
| Exit Criteria | Reconcile Large, verify release and close T8. |
| Original Owner Request | Finish T8 and pause before the next task. |
| Similar-Issue Sweep | Check input, display, RTC, capacity and media errors including post-Setup logs. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |

At T closure compare 27be1b077 and the final preview serially on the
same host. Warm pair then five alternating pairs on T7 DOS qualify and
mode 13h graphics. Use original guest assertions. Median, range, maximum
and nearest-rank p95. Flag range above 25% of median, adverse median
above both 15% and 10 ms. One confirmation block for flagged comparisons,
retain failures and explain noise. Keep 10 s guest work and 1 s control
limits, 90 s per harness. Separate trials cover different workloads.

First working SP2 path. One warm then three identical cold Overlay trials
to the network dialog on the S19 image with automatic menu selection,
wall and CPU from Enter, 120 s limit each. Allow one confirmation for
range above 25%. Keep S20 Direct restart, first-login and DOS markers
separate. No speedup claim. Trace BIOS reads and VP exits on a separate
instrumented launch. No firmware edits. Windows controls covering both
installation routes remain reserved for the queued installation task.
Reconcile cumulative Shared and App Large against S10, S17 and final inputs.
Stop after T8 closure. No new task admission.
