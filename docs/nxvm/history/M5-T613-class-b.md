# M5 T613 Public class B

## S1 admission

Owner selected the [proposal](../proposals/m5-class-b.md) at 8842d231f3. See the [packet](../states/CURRENT.md#active-packet). P1 admission, P2 specifies receiving targets for the owner-approved INI and App changes. Shared implementation and tests precede separate NXVM, MyNES and MyRaidenII deliveries. Keep RunOS outside this isolated development branch.

## S1 branch verification

P3 1c7de28d6f owns the B trees and x86-nxvm adapters. P4 e35051919b
pins them, P5 9cbbbcf773 and P6 65d899c622 adapt NES and Raiden.
The local B pairs differ from SoftPC 2aba1cd4. Class A stays identical.
SoftPC adoption needs the three B pairs, a matching INI consumer review
and a guest access callback in place of its private search and transfer loops.
No edits to SoftPC, CPU packages, RunOS, tracked firmware or releases.

Windows CMake 4.4.1, tools/test.cmd component NAME unit, both widths.
Plans count shared obligations. XML counts executions, not additional coverage.

| Component | Plan | XML | Receipt |
| --- | ---: | ---: | --- |
| app-utils | 12 | 10 | run-4109a29c-dde9-4e2e-a0cc-14cd58e0a086 |
| x86-debug | 26 | 21 | run-df255fb4-dac2-43a7-b8f9-ef72e651bfdf |
| ibmpc-product | 22 | 17 | run-f41c0bb8-009e-40c7-8005-da820d5c5b26 |
| x86-nxvm | 456 | 445 | run-e1e5d49a-b117-4e5c-b1e3-de31bea77236 |

All passed. Checked ordered windows, overlap and partial bus failure,
invalid spans, drive A help and messages, malformed sections, literal
hash and semicolon and paired quotes. All seven tracked INIs already
fit the new syntax. MyNES inline comment fixture migrated.

tools/test.cmd --from app-utils unit selected all eight Apps. Initial
run-6dff3724-9562-4df1-b6fb-fc51722ead04 lacked ignored firmware.
Verified two local firmware copies by SHA-256. In
run-fd3a3c6b-6c48-49db-adc6-1c3e0f61417d runos.vhd lacked the media
junction and three x86 batches remained outstanding. Restored the
prescribed local junction. tools/test.cmd app runos unit passed in
run-4d8720ca-21fc-432a-ba97-d43ef469caf7. No temporary VHD remained.
Repeated the affected matrix to prove the incomplete plan.
Run-ad24948e-2db9-4b3d-b564-85dbc3fff2f1 passed 34 batches, 705
obligations, 688 XML cases in 50.411 s cached. Do not add these
counts to the component runs. Header checks and documentation passed.
No Linux build, publishing, integrations or master update. S1 remains
open for coordinated Large acceptance and delivery. T613 remains open.

## S1 suspended at owner-directed S2 admission

Branch proof at 28cb82cafb stands. No Large receipt or release claimed.

### M5 T613 S1 Public class B

P3 through P6 passed [branch verification](../history/M5-T613-class-b.md#s1-branch-verification). Large delivery remains open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Numeric M5 T613 S1 following closed T612 S3. |
| Admission And Approval | Owner request at 8842d231f3 approves isolated NXVM class B changes and INI migration without legacy dialects. Scope exception to SoftPC freeze for B only. |
| Objective | Share linear debug operations, INI grammar and drive A help and messages. |
| Non-goals | No class A edits, CPU changes, hardware split, sibling writes, RunOS changes or Linux products. |
| Reference Baseline | origin/master 8842d231f3, SoftPC 2aba1cd4. |
| Candidate Proposal | [Class B](../proposals/m5-class-b.md) and [record](../history/M5-T613-class-b.md). |
| Files And ABI Surface | Shared owns B src/test, x86-nxvm adapters and selection. NXVM owns five PC link inputs and pins. MyNES and MyRaidenII own their INI consumers and fixtures. In-process C interfaces only. |
| Applicable Rules | [Guide](../README.md), execution, architecture, coding, documentation and UI. Keep private headers private, manifests exact, targets optional and A unchanged. |
| Verification | Windows x86 and x64 component positives and negatives, five PC, MyNES and MyRaidenII consumer builds and units, documentation, diff and remote tree checks. Large acceptance under active RunOS boundary before final integration. |
| Expected Markers | No duplicate parser or linear algorithms. Exact fault prefix, section errors and drive A help. No frozen A drift. |
| Asset Needs | Existing tracked configuration and isolated Windows outputs. No new media. |
| Reporting Requirements | Record changed contracts, test results, omissions, drift from upstream and branch HEAD. |
| Stop Conditions | Conflicting ownership, unsafe deployment or failed gate blocks integration. |
| Exit Criteria | Reviewed implementation, required Windows receipts and clean verified delivery. Keep open pending acceptance. |
| Original Owner Request | Implement public B first from latest commit in a new NXVM S worktree. Unify debugger and permit INI updates. |
| Similar-Issue Sweep | Inspect five PC apps, NES, Raiden, RunOS and SoftPC consumers, fixtures, link isolation and error paths. |
