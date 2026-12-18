# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | runos M1 T12 S4 closed through P8. T12 retained for LBA48 after handoff. |
| Admission And Approval | Owner authorized Shared outside the eight and IDE DMA. Only actual consumers, Windows only. |
| Objective | Qualify default transfer mode on the DMA-equipped profile and perform matched guest measurements. |
| Non-goals | No impersonation, firmware replacements, edits to installed original or LBA48 claims. |
| Reference Baseline | T12 S3 8b97f5293, SP2 linear Overlay and fixed DOS fixture, SoftPC 05ced949. |
| Candidate Proposal | [PCI IDE](../history/M1-T12-ide.md). |
| Files And ABI Surface | Shared x86-nxvm ATA reset and chip test, manifests. RunOS persistence checks. Full Windows receivers by owner. No Core ABI change. |
| Applicable Rules | RunOS guide reading set, architecture, coding, source policy, execution and documentation. |
| Verification | [S4 acceptance](../history/M1-T12-ide.md#p3-through-p8-acceptance). Windows 2734 passed. Frozen eight unchanged. |
| Expected Markers | Observed OS commands and count, payload and cold reopen checks, relative wall/CPU and exit counts. |
| Asset Needs | build/t12s4, 10 GiB, Overlay, 120 s per boot. Two hours per Windows lane. |
| Reporting Requirements | Brief each S. Verify and publish the manual preview per S. T audit at exit. |
| Stop Conditions | Changed boot binding, unsupported capability advertised, lost IRQ, stale mapping or frozen drift. |
| Exit Criteria | Report actual driver behavior, retain blockers, publish verified preview. Separate shared capability fixes. |
| Original Owner Request | Complete PCI, then high performance display, then bus master IDE and LBA48. |
| Similar-Issue Sweep | Check masked and device ranges, direction, table wrap, aliases and incomplete transfers. |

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
