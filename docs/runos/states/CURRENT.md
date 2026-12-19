# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T12 S7 after S6 P7 691e4ff58 and T601 delivery 3540884c3. |
| Admission And Approval | Owner renewed T12 first after repository work. Shared non-frozen components approved. |
| Objective | Opt-in extended ATA task file. Qualify high addressing without changing historical profiles. |
| Non-goals | No SP2 large-disk promise, frozen edits, Linux, T13 or graphics changes. |
| Reference Baseline | 3540884c3, S4 DMA and S6 installed Overlay. |
| Candidate Proposal | [Storage](../history/M1-T12-ide.md#s7-extended-addressing). |
| Files And ABI Surface | Shared x86-nxvm HDC configuration and diagnostics with corresponding tests. RunOS board, disk and tests. Rebuild affected receivers together. Machine ABI unchanged. |
| Applicable Rules | RunOS task reading set, shared ownership, execution, source, coding and documentation rules. |
| Verification | Windows Large over actual affected owners. Retain legacy profiles, SP2 Overlay and P57. |
| Expected Markers | IDENTIFY, HOB, zero count, EXT PIO and DMA, flush, address carry and range failure. |
| Asset Needs | Coordinator build/t12ext and transient sparse fixed media only, up to 3 GiB allocated, 290 GB free. No asset replacement except preview. Preserve receipts. |
| Reporting Requirements | Report scope, tests, manual preview, disposition and remote. |
| Stop Conditions | Missing tests, stale active paths, wrong scope, media drift, unexplained output. |
| Exit Criteria | Complete delivered graph, checked artifacts, docs and cleanup. |
| Original Owner Request | Complete T12 before T13. |
| Similar-Issue Sweep | Check task file, mode, geometry, sector arithmetic, PRDs, reset and backends. |

## Status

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
T12 S4 accepted at 82ac2bf69. S5 completed installed Overlay. S6 closed. S7 resumes after T601.

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
| T12 S6 | [Layout and title correction](../history/M1-T12-ide.md#s6-acceptance) through 9deeaefcc. |
| T12 S5 | [Installed Overlay](../history/M1-T12-ide.md#s5-p3-acceptance) at bf8d87b8d, same 0.1.0017 preview. |
| T12 S4 | [PCI IDE DMA](../history/M1-T12-ide.md#p3-through-p8-acceptance) through a6e49b774, preview 0.1.0017. Extended addressing and T review pending. |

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
