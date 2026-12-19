# RunOS status

## M1 Td S6 governance

Identifier Mode: Governance after S5 at owner direction.
Insert bounded MMIO, linear display and Windows 2000 power qualification before XP. Suspend XP staging at T19 S1 P2.
Review the queue, proposal boundaries and execution rules against f6fb5f4e6.
Documentation only. No code, ABI, media or artifact change. P1 admission,
P2 plan and review. Require four documentation gates, RunOS check,
diff and remote verification. Stop on lost scope or conflicting ownership.

Closed after 3bd3fbdb1. Reviewed T13, T16, T18, retained media scope,
[queue](QUEUE.md) and roadmap. Four documentation gates, RunOS check and
diff required for delivery. No numeric admission or preview change.

## M1 Td S7 governance

Identifier Mode: Governance after S6. At d0580feaf the owner required
RunOS-only integration during every RunOS task including Shared changes.
P1 admit, Shared P2 execution rule, runos P3 queue and review. Scope:
documentation only. Keep all affected builds, units, checks and releases,
frozen trees and RunOS guest coverage. No ABI or release change. Review
execution tiers, delivery receipts and queue. Require four documentation
gates, RunOS check, diff and remote. Stop on lost scope. Implementation
belongs to the first technical delivery.

Closed after 9c7c8d697. Reviewed affected builds, integration selection and
receipt separation. Four product checks, RunOS governance and diff passed.

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective M1 T20 S8 after S7 at 350393e0d. No successor. |
| Admission And Approval | Owner reopens the missing general execution path. One combined implementation and RunOS Large after code complete. |
| Objective | Common opcode and operand descriptors, all Base computations in WHP, real SP2 VGA continuation including mutable RAM and segment addressing. |
| Non-goals | No full software CPU, new Machine ABI, speculative device access, historical timing or frozen edits. |
| Reference Baseline | [S7](../history/M1-T20-vga-execution.md#s7-acceptance), S2/S4 traces and S7 preview. |
| Candidate Proposal | [CPU reuse](../design/CPU-SEMANTICS.md). |
| Files And ABI Surface | Base CPU, Soft decode, WHP executor, matching tests, manifests, dependency gates and RunOS preview. |
| Applicable Rules | RunOS guide, plans, source policy, Execution, Contributing, Document, Architecture, Coding and performance. |
| Verification | Direct tests, one RunOS Windows Large, live WHP trace, SP2 overlay, pins, digest, remote. |
| Expected Markers | Bounded execution, ordered effects, hardware handback, unchanged checkpoints and honest measurements. |
| Asset Needs | Coordinator clears build/t20s8 probes and frames after exit. Keep logs and compact data. No disk copies. |
| Reporting Requirements | Coverage, limits, exits, boot, costs, failures and commits. |
| Stop Conditions | Replay, late interrupt, lost state, missing proof, unrelated publication. |
| Exit Criteria | Combined scoped release, seven gates, demonstrated real Win2K work reduction and measured cost and reviewed handoff. |
| Original Owner Request | All three S7 gaps. Do not close without a real Win2K benefit. |
| Similar-Issue Sweep | Faults, cancellation, code and translation invalidation, control, page and register edges. |

P1 admission, Shared group, dependency gates as needed, preview, evidence.

## Status

T20 S8 active. Direct framebuffer performance remains queued.

M1 Td S5 closed after c2e36158c. The owner superseded the manual
stop after NXVM T601. Admit one M1 task at a time in [queue](QUEUE.md)
order after the preceding exit. No change to acceptance, product,
preview or ABI. Four documentation gates and RunOS checks.

M1 Td S4 closed after P1 2df270fc2. Audited the seven side-session
drafts against T12 S8, the [queue](QUEUE.md#m1-candidates-after-t12)
and shared governance. Restored the missing T12 task row. The four
[performance candidates](../history/M1-T16-display-proposal.md#candidate-sequence)
precede the original five. Labels are provisional. Manual admission applied at that time. No implementation, ABI, guest media or preview change.

Checked all 22 [diagnostic rows](../etc/m1-vga-access.md#abcd-priority-study),
recomputed A through D post-linear CPU means from the table and
checked R1 through R11 against their receiving stages. No archive
rerun. The sampled window cannot establish login, desktop idle or
release speed. Keep elapsed-time boundaries, the original T12 targets,
divergence and wake regression blockers. Four documentation gates,
RunOS structure, local links, frozen tree, staged scope and whitespace
checks. Coordinator retires build/rtd4 after remote verification.

M1 T12 closed. M1 remains open.
See [combined review](../history/M1-T12-ide.md#s8-acceptance).

M1 Td S3 closed. After P1 a7c5232a6 reviewed the five files in
c09643fa and the approved performance supplement against S6, DMA,
milestone order and manual admission. Updated the [queue](QUEUE.md)
and corrected the obsolete fixed IDE description. Four documentation
gates, structure, link and scope checks. No runtime or artifact edits.
Coordinator retires draft copies and build/m1tds3 after remote proof.


M1 Td S1 closed after 00660c09c. Reviewed tracked template removal,
guide, queue, [three roles](../etc/operations/policy/source-policy.md#local-test-disks)
and actual ignored files. Read-only inventory confirmed three VHDs,
local installed Overlay and no tracked disks. All four documentation
gates, RunOS links and diff passed. No runtime, media or release edits.
T12 S4 accepted at 82ac2bf69. S5 completed installed Overlay. S6 closed. S7 delivered after T601.

| Task | Accepted result |
| --- | --- |
| T20 S7 | [S7 bounded execution](../history/M1-T20-vga-execution.md#s7-acceptance) closed. |
| T20 S6 | [S6 four groups](../history/M1-T20-vga-execution.md#s6-acceptance) closed. |
| T20 S5 | [Post-ALU inventory](../design/CPU-SEMANTICS.md#s5-post-alu-inventory) four groups approved. |
| T20 S4 | [Complete ALU](../design/CPU-SEMANTICS.md) closed. |
| T20 S3 | [Reuse review](../history/M1-T20-vga-execution.md#s3-reuse-review) delivered for decision. |
| T20 S2 | [Ordered MMIO](../history/M1-T20-vga-execution.md) closed after S2. |
| T20 S1 | [Delivery selection and VGA ledger](../history/M1-T20-vga-execution.md) closed. |
| T19 | [Inventory closed](../history/M1-T19-inventory.md). All XP qualification transferred. |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
| T12 | [Combined IDE acceptance](../history/M1-T12-ide.md#s8-acceptance) closed at 4ed8afb62. Preview 0.1.0018. |
| T12 S7 | [Extended addressing](../history/M1-T12-ide.md#s7-acceptance) through 579ce6dcc. Preview 0.1.0018. |
| T12 S6 | [Layout and title correction](../history/M1-T12-ide.md#s6-acceptance) through 9deeaefcc. |
| T12 S5 | [Installed Overlay](../history/M1-T12-ide.md#s5-p3-acceptance) at bf8d87b8d, same 0.1.0017 preview. |
| T12 S4 | [PCI IDE DMA](../history/M1-T12-ide.md#p3-through-p8-acceptance) through a6e49b774, preview 0.1.0017. |

### M1 Td S2 closure

P1 983f09a10 admitted governance after M1 Td S1 and T12 S5.
Shared P2 c8d87c67f aligned ownership, matching tests and integration
paths. P3 records the product mapping and technical handoff. Reviewed
the eight peer App roots, shared rules, Queue, root CMake, header checks,
impact tests and preview revision reader. Current links still target
the working tree. Four product governance checks, RunOS structure and
links, diff and target review passed. No implementation, ABI, asset,
historical evidence, frozen tree or T12 acceptance changed.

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
