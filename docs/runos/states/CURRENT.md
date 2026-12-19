# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continue M1 T13 S6 after S5 acceptance. |
| Admission And Approval | Owner directed continuous M1 execution starting with bounded VGA access. |
| Objective | Verify the bounded WHP release across VGA, linear boot and guest lifecycle. Complete the T13 review if all gates pass. |
| Non-goals | No guest or ROM edits, product-specific Core decisions, frozen changes or timing shortcuts. |
| Reference Baseline | T13 S5 P5 8fb66eb8c, delivered preview c6301f86e. |
| Candidate Proposal | [VGA access](../proposals/m1-vga-access.md#t13-bounded-mmio-and-graphical-boot) |
| Files And ABI Surface | RunOS, Shared x86-core-whp and tests. No ABI change. Include x86-nxvm and selected NXVM, MyOB300, MyPC110, My5160, My5170 and MyDeskPro386 receivers. |
| Applicable Rules | RunOS guide, Execution, Documentation, Contributing and seven gates for mixed scope. |
| Verification | Pair the two Overlay profiles. Check animation, login, authenticated desktop, power-off, reset, independent workloads, delivery and regression evidence. |
| Expected Markers | R11 review, seven gates, release pin and T14 timing handoff. |
| Asset Needs | Use build/t13s6 until stage delivery. Preserve original media and receipts. |
| Reporting Requirements | Record findings, edits, scope and remote. |
| Stop Conditions | Conflicting ownership, missing acceptance or invalid evidence. |
| Exit Criteria | Admit, deliver by ownership, record verification and hand off remaining T checks. |
| Original Owner Request | Use existing evidence and complete VGA performance including continuous MMIO. |
| Similar-Issue Sweep | Compare graphical, non-graphical and independent planar work. Inspect event boundaries. S6 observed 56.182 to 73.049 ms for a paged scalar loop and 91.007 to 104.269 ms for read-modify-write. Exclude unsupported successors before register and translation work. Compare against actual indexed copies, truncated windows, ordinary misses and changed code. Keep full proof before effects. |

## Status

M1 T13 active. [S5 observations](../history/M1-T13-vga.md#s5-acceptance) delivered. S6 next.

M1 Td S5 closed after c2e36158c. The owner superseded the manual
stop after NXVM T601. Admit one M1 task at a time in [queue](QUEUE.md)
order after the preceding exit. No change to acceptance, product,
preview or ABI. Four documentation gates and RunOS checks.

M1 Td S4 closed after P1 2df270fc2. Audited the seven side-session
drafts against T12 S8, the [queue](QUEUE.md#m1-candidates-after-t12)
and shared governance. Restored the missing T12 task row. The four
[performance candidates](../proposals/m1-vga-access.md#candidate-sequence)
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
