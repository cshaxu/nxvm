# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Governance, RunOS M1 Td S2 after 3ab8ec569. T12 S5 remains accepted. |
| Admission And Approval | Owner approved a separate directory governance step at bea9486ee. Targets runos and Shared. No exceptions. |
| Objective | Align the RunOS source, test, CMake and tool ownership with repository App layout. |
| Non-goals | No physical moves, executable edits, release refresh or numeric allocation in Td. |
| Reference Baseline | bea9486ee, eight peer Apps and current root CMake entry. |
| Candidate Proposal | P1 runos admission, P2 Shared layout and ownership, P3 runos layout and queued implementation. |
| Files And ABI Surface | Shared DOCUMENT, EXECUTION and CODING apply to NXVM, MyNES, MyRaidenII and RunOS. RunOS design and states only. No ABI. |
| Applicable Rules | Guide reading set, documentation authority, matching tests, execution scope and separate targets. |
| Verification | Four product governance checks, RunOS structure and links, actual diff, frozen trees and remote tip. |
| Expected Markers | One destination per owner. Preserve working paths until cutover. |
| Asset Needs | No assets. Coordinator build/m1tds2 under 1 MiB, 10 min, 2 min stall, remove at exit. |
| Reporting Requirements | Brief, rule changes, review evidence and handoff before LBA48. |
| Stop Conditions | Broken live links, ownership gaps, code or artifact changes. |
| Exit Criteria | Remove permanent special case, retain T12 and queue a verified technical cutover. |
| Original Owner Request | Admit independent Td governance for the isolated app-runos root. |
| Similar-Issue Sweep | Check product guide, root registration, test layout, impact selection, candidates, header checks and release references. |

## Status

M1 Td S1 closed after 00660c09c. Reviewed tracked template removal,
guide, queue, [three roles](../etc/operations/policy/source-policy.md#local-test-disks)
and actual ignored files. Read-only inventory confirmed three VHDs,
local installed Overlay and no tracked disks. All four documentation
gates, RunOS links and diff passed. No runtime, media or release edits.
T12 S4 accepted at 82ac2bf69. S5 completed installed Overlay. Next S6 extended addressing.

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
| T12 S5 | [Installed Overlay](../history/M1-T12-ide.md#s5-p3-acceptance) at bf8d87b8d, same 0.1.0017 preview. |
| T12 S4 | [PCI IDE DMA](../history/M1-T12-ide.md#p3-through-p8-acceptance) through a6e49b774, preview 0.1.0017. Extended addressing and T review pending. |

### M5 Td S199 closure

Owner assigned both queues and the linking proposal after S4. Reviewed
[NXVM P1](../../nxvm/states/CURRENT.md#m5-td-s199-governance) ffc7d79e8
and this RunOS P2 against S198, T601 S1 and T12 S4. The [queue](QUEUE.md)
pauses T12 until the cached linking study returns the tree. Next RunOS
work is S5 extended addressing followed by S6 combined acceptance.
Checked all three drafts against their saved hashes. Confirmed 42 C
compilations and 972 link actions in the S4 build log. Four documentation
gates, RunOS checks, links and diff passed. No technical changes, new
numeric identifier, reduced coverage or throughput claim.
