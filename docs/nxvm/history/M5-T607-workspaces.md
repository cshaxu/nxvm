# M5 T607 stable workspaces

## S1 admission

Owner handoff after Td S209. Preserve T25 S8 as paused at P4.
The portable import used T606 in Git and was reclassified as T605 S5.
Do not recycle its subjects. The [proposal](M5-T607-workspaces-proposal.md)
orders work within one joint delivery. P1 admission, then separate Shared
and affected App commits, release owners and NXVM audit. Reserve
build/current by owner and slot. Keep run evidence immutable. Stop on
conflict or unexpected files. Use existing Windows timeouts, four test
slots and a 275 GiB free floor. No blanket cleanup or extra benchmark.

### M5 T607 S1 stable workspaces

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T605 closure. Git T606 is the retired S5 alias per [correction](../history/M5-T605-app-workloads.md#s6-workload-repairs). |
| Admission And Approval | Owner transferred the first queue proposal after Td S209 a14339fcb. Windows only, one coordinated acceptance, no comparison runs. |
| Objective | Reuse owned scratch at fixed paths and enforce verified cleanup without losing recovery evidence. |
| Non-goals | No product semantics, ABI, frozen tree, cache purge or coverage changes. |
| Reference Baseline | a14339fcb and [task record](../history/M5-T607-workspaces.md). |
| Candidate Proposal | [Stable workspaces](../history/M5-T607-workspaces-proposal.md). |
| Files And ABI Surface | Shared Windows tools, staging, test support and affected App fixtures. No runtime ABI. |
| Applicable Rules | [Guide](../README.md), contributing, execution, architecture, coding, document and affected App reading sets. |
| Verification | Focused lease, failure, handle, stale slot and replay checks. One Windows delivery full, both ABIs and all required integrations. |
| Expected Markers | Stable paths, no overlap, retain failed logs and candidate proofs, no unexplained residue. |
| Asset Needs | Existing media only. Preserve 275 GiB free, persistent caches and the pinned eight trees. |
| Reporting Requirements | Paths, bytes, handle observations, cleanup time, failures, verification receipt and remote. |
| Stop Conditions | Unsafe ownership, lost evidence, overlap, insufficient space, regression or uncertified cleanup. |
| Exit Criteria | Proposal acceptance demonstrated, 17 releases and preview verified, seven gates and remote reviewed. |
| Original Owner Request | Implement the queued repository-wide stable workspace and cleanup gate. |
| Similar-Issue Sweep | Scheduler, standalone commands, CTest, CMake, media helpers, release staging, supervisor and recovery. |

## S1 closure

P1 1b41f9739 admitted this task. Shared P2 5485804a0 owns slot
lifetime, staging, schedule and cleanup checks. NXVM P3 7a38d2fc1,
MyNES P4 4942bde58, MyRaidenII P5 03e06d3d5 and runos P6 c53f17c87
migrated their fixtures and delivered the 17 releases and preview.
Each review and push matched master. P6 established the accepted baseline.
P7 archives this record. RunOS remains paused.

### Delivery and residuals

The first attempt run-334e1dca-57b9-4e8c-99fb-53b12dfd97b8 stopped
on competing headless-run claims. Give each specialized ABI gate its
own leased root. Resume run-985f3899-575f-4b41-adc3-c2399093ce63
rejected changed shared inputs before tests. Keep both diagnostic
receipts under delivery retention. No comparison or timeout change.

Windows full run-2b0d97a6-5872-48cd-9784-68149907ef26 took 329.275 s
with four jobs, 12.642 s build, 0.440 s publication and 303.713 s
tests. Selection covered 1558 entries, 1476 scheduled expectations in
172 CTest batches plus two width gates. All 174 releases reused 74
distinct roots under build/current. Verified each after completion.
Cleanup summed to 765 ms. Main process handles sampled every 18 s
were 237, 237, 238, 238, 238. This sample does not establish a system
handle trend. The probe exited and released its scratch.

Shared retains 72 CTest descriptors (5851 bytes) until graph retirement,
36 staged product and digest files (26018156 bytes) until replacement
or product retirement, and empty slot directories for reuse. No busy
markers or test payloads remained. Delivery owns immutable run proofs
until superseded under recovery policy. Leave unrelated legacy runs,
Ninja, ccache and all five RunOS disks untouched. Free space 277.02 GiB.

### Seven checks

Use one lease boundary for ownership checks. Fixtures consume Shared
without reverse imports. Common staging replaces per-run copies.
Keep claim, close, inspect and recovery separate for readable failure
paths. Exercise collision, unknown contents, failure, timeout, cancel,
dead closed lease and replay in test/tools alongside real supervisor
checks. Preserve coverage and the original error on cleanup failure.
Reuse the joint timing above. No product source, frozen tree or ABI
change. RunOS fixture delta +19/-9 lines. No guest benchmark required.
