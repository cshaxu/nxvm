# T20 VGA execution

[Proposal](../proposals/m1-vga-execution.md). Keep each operation ordered
and committed once. Use T13 evidence, no historical reruns.

| Batch | Required evidence | Status |
| --- | --- | --- |
| S1 | Automatic isolation, shared unit and release coverage, guest selection, receipt identity | Passed |
| S2 | Actual instruction distribution, VP handback, bounded software execution, paging, flags and bus order | Pending |
| S2 | Pending IRQ, NMI, DMA, deadline, cancellation, mapping and code changes, fault, reset and partial progress | Pending |
| Exit | Matched workload, exits and wall time, SP2 visual checkpoint, preview, seven gates | Pending |

Do not infer product performance from a synthetic trace or waive the
event at operand 19 to obtain the longer speculative run.

## S1 Windows admission

| Field | Required record |
| --- | --- |
| Identifier Mode | New M1 T20 S1 after T19 d65a0693f and Td S7 abc796e7b. |
| Admission And Approval | Owner at d0580feaf directs RunOS integration isolation, bounded software execution and continuous T20 delivery. Only integration exception is Td S7. |
| Objective | Establish the automated RunOS-only integration gate before VGA changes and freeze the real workload and correctness ledger. |
| Non-goals | No unrelated guest integrations, persistent CPU, device timing change, XP, LFB policy or public ABI change. |
| Reference Baseline | abc796e7b and T13 production measurements. |
| Candidate Proposal | [VGA execution](../proposals/m1-vga-execution.md) |
| Files And ABI Surface | Shared delivery, coverage, receipt selection, matching tests and instructions. NXVM six PC releases, MyNES and MyRaidenII release pairs, runos preview and evidence. No ABI changes. |
| Applicable Rules | RunOS guide, Execution integration boundary and tiers, Documentation, Contributing, Architecture, Coding, seven gates, source policy and performance plan. |
| Verification | Windows affected units and checks, only RunOS integrations, verify receiver identities, link parity and eight trees. Use no manual integration list. |
| Expected Markers | No foreign integration in selection or results. Keep all RunOS guests, negative fixture, retry and receipt isolation. |
| Asset Needs | Coordinator build/t20s1 up to 256 MiB plus delivery receipts, 45 min, 5 min idle. Inspect space, clear temporary files after exit. Overlay only. |
| Reporting Requirements | Report test scope, evidence, clocks, hashes and actual origin/master. |
| Stop Conditions | Foreign integration, incomplete units, stale proof, changed frozen input, unsupported correctness or source. |
| Exit Criteria | Verified scoped acceptance, preview and per-owner delivery. Hand [ledger](../history/M1-T20-vga-execution.md) to S2. |
| Original Owner Request | Automate RunOS-only integration and finish bounded VGA execution. |
| Similar-Issue Sweep | One-shot, staged, recovery, explicit App and component entries, mixed edits, unknown baseline and next non-RunOS task. |

P1 admission, Shared implementation and tests, owner releases, RunOS record.


Shared 0394f093e resolves the active numeric packet before selection.
Receipt depth remains scoped even when every receiver is refreshed.
Absence of this packet restores unrestricted acceptance. Synthetic
mixed owners, misleading names and later unrestricted use covered.

Windows build 04cc4cc5 (56.412 s), publish 2a1ec5b4 (7.932 s),
test 3d3833c5 (259.823 s). 142 batches, 2439 executed plus 134
equivalent, 2573 total. 21 RunOS integrations including SP2, 166
outside omitted, none counted as passed. Eight pins and all 20
published digests verified. Per-owner commits and checks against
origin/master below. Coordinator cleared temporary products and
publication staging after exit. Keep receipts and build caches.

- 0394f093e Shared M1 T20 S1 P2: Enforce automatic RunOS-only integration at the Windows entries
- fa4faf2e6 NXVM M1 T20 S1 P3: Publish NXVM receivers with RunOS task scope
- a015d8503 MyNES M1 T20 S1 P4: Publish MyNES receivers with RunOS task scope
- 111cbc00f MyRaidenII M1 T20 S1 P5: Publish MyRaidenII receivers with RunOS task scope
- 8c5c7a821 runos M1 T20 S1 P6: Publish runos receivers with RunOS task scope
