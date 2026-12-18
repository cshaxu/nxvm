# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | RunOS M1 Td S1 governance after the M0 Td series. |
| Admission And Approval | Owner requested three private VHD roles and withdrawal of the example file. |
| Objective | One live INI with at most three local samples across assets. |
| Non-goals | No media, credentials, runtime, firmware or ABI change. |
| Reference Baseline | 3b1bfd0b7 following M5 Td S200. |
| Candidate Proposal | [Media policy](../etc/operations/policy/source-policy.md). |
| Files And ABI Surface | runos guide, policy, tracked example removal and status only. |
| Applicable Rules | Source policy, build hygiene, documentation and owner boundaries. |
| Verification | Check all assets, ignored samples and INI, no tracked disks, four governance checks. |
| Expected Markers | Pure DOS, clean Setup source, installed OS. No obsolete reference. |
| Asset Needs | Read-only inventory. Coordinator scratch build/t601s2 under 128 MiB through cleanup. |
| Reporting Requirements | Report disposition and Git tip. |
| Stop Conditions | Tracked media, local INI changes, conflicting samples. |
| Exit Criteria | Only local user settings remain. Preserve T12. |
| Original Owner Request | Use the existing INI as example and limit VHD tests under assets. |
| Similar-Issue Sweep | Check instructions, tests, setup and installed usage. |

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
