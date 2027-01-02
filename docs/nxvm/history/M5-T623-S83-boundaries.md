# M5 T623 S83 Shared boundary cleanup

## Admission

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after [S82](../history/M5-T623-S82-softpc.md) at 9cc2abee2f. |
| Admission And Approval | Owner requested cleanup and authorized commits and fast-forward pushes to master. |
| Original Owner Request | Remove residual duplicate duties and clean owned outputs. |
| Objective | Use Lib for package dependency calculations. Retain all four configured link properties, inactive branches, host aliases and backend grants. |
| Non-goals | No public tree edits, product behavior changes, Linux build or other session cleanup. |
| Reference Baseline | S82 on SoftPC d354397c. |
| Candidate Proposal | Derive outward edges from package grants, verify both boundary entry modes and inspect disposable output ownership. |
| Files And ABI Surface | Shared test registration and boundary verification, NXVM records. No ABI change. |
| Applicable Rules | [Guide](../README.md), [execution](../../rules/EXECUTION.md), [architecture](../../rules/ARCHITECTURE.md), [coding](../../rules/CODING.md). |
| Verification | Positive and negative dependency probes, full Windows all, manifests and remote comparison. |
| Expected Markers | No missing checks or cases, unchanged AB identities. |
| Asset Needs | Existing Windows qualification inputs. |
| Reporting Requirements | Timing, eight checks, retained files and delivery identities. |
| Stop Conditions | Missing coverage, overlapping changes or unknown cleanup ownership. |
| Exit Criteria | Verified handoff and clean Git state. Keep T623 open. |
| Similar Issue Sweep | Six AB and five CD owners, scripts and configured consumers. |

## Review

1. Windows full all run-789ae852-12b5-497e-bbb6-86b783343985 published
   run-e5a7492a-4ad7-4433-bb24-703b4a7ba0e1. The 1560-case selection was
   byte-identical to S82. No old binary or separate control workload.
2. The consumer check lost one executable-specific branch. Its remaining
   decisions distinguish AB, CD, their alias families and the Machine
   backend. The configured callback gained one decision for library
   properties. Native and outward checks still apply to all four link
   properties. No C function or runtime path changed.
3. Each package supplies its test layers. Lib computes the excluded
   owners and validates configured CD libraries. The repository supplies
   the product catalog, target families and backend exceptions.
4. Three CMake files +14/-12. Removed duplicate list subtraction and
   hand-maintained product enumeration, including the previous omission
   of RunOS. Kept inactive branch checks and the local fixture traversal.
5. A first diagnostic tried a component DAG for exe-nxvm. It has no such
   file. Its own verifier checks exact expanded links. The script now
   uses Lib to check literal host links against the host layer policy.
6. A temporary probe checked 230 allowed and rejected edges across ten
   library packages and a rejected outward host link. Both script modes,
   component headers and the x64 aggregate configuration passed.
7. Eight slots. Build 36.398 s. No performance gain claimed for this
   maintenance change. Reused build cache and existing qualification
   tools. No extra guest benchmark.
8. The same package grants feed script and configured checks. The six
   source/test pairs still match SoftPC d354397c. No sibling write,
   ABI change, Linux build or extra compatibility mechanism.

## Handoff

P1 20092b9cb3, P2 0ed157338c. Full acceptance 1560/1560 in 210.400 s
including 160.662 s tests and 0.416 s publication. All 189 batches ran
without retry. The prior reset failure did not recur. No reset fix claimed.
Foundation 25, L0 270, L1 856, L2 210, L3 182, gates 17.
Verified 16 published files across NXVM 94b1280e4d, MyNES ffa5aaaae7,
MyRaidenII 4f05d005ba and runos 700759bbf3.

Removed the S83 diagnostic graph, probe and temporary folders. The
shared global finish scans every current owner and cannot remove
independent T48 work. Retained managed outputs and evidence. The T48
inventory of 130 paths, sizes and timestamps was unchanged.
S83 closed. T623 remains open.
