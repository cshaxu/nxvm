# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M1 T12 S5 from S4 82ac2bf69 after NXVM ff22eee36. |
| Admission And Approval | Owner approved replacing the old raster with installed Overlay login and retiring the old disk only after proof. |
| Objective | One installed disk for hand and automated tests without full copies. |
| Non-goals | No guest, driver, Direct semantics, LBA or Shared edits. |
| Reference Baseline | T11 S5 login and T12 S4 DMA. |
| Candidate Proposal | [S5](../history/M1-T12-ide.md#s5-installed-overlay). |
| Files And ABI Surface | RunOS product integration, records and preview. No ABI. |
| Applicable Rules | Execution, source policy, test matching, owner scope and build hygiene. |
| Verification | RunOS full impact, original T11 digest, pause and exit, before and after disk hashes, freeze comparison. |
| Expected Markers | 800x600 login, Overlay, clean exit and no private SP2 copy. |
| Asset Needs | Main session build/t12s5 and unique receipts, 2 GiB, 290 GB free, 30 min and 5 min stall. |
| Reporting Requirements | Brief, test counts, preview, disk accounting and push. |
| Stop Conditions | Digest change, missing raster, broader impact or process leak. |
| Exit Criteria | Gate passes, then remove verified retired media and spent scratch. |
| Original Owner Request | Keep three assets and reuse installed.vhd through Overlay. |
| Similar-Issue Sweep | Keep writable DOS tests isolated. Check prior paths and local INI. |

## Status

M1 Td S1 closed after 00660c09c. Reviewed tracked template removal,
guide, queue, [three roles](../etc/operations/policy/source-policy.md#local-test-disks)
and actual ignored files. Read-only inventory confirmed three VHDs,
local installed Overlay and no tracked disks. All four documentation
gates, RunOS links and diff passed. No runtime, media or release edits.
T12 S4 accepted at 82ac2bf69. S5 owns media consolidation.

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 | [Interactive DOS](../history/M1-T7-interactive-dos.md) through S4 P1 735784835. |
| T8 | [Preinstalled Windows 2000 SP2 OEM desktop](../history/M1-T8-sp2.md) through S21 P2 ed41b24b0. |
| T9 | [Execution and scheduling](../history/M1-T9-execution.md) through S5 P7 4cf9261f8. Preview 0.1.0014. |
| T10 | [PCI resources](../history/M1-T10-pci.md) through S3 P3 ec94926e2. Preview 0.1.0015. |
| T11 | [Linear display](../history/M1-T11-display.md) through S5 P2 c5c948f10. Preview 0.1.0016. |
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
