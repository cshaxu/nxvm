# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M0 T2 S3. |
| Admission And Approval | Owner approved lifecycle completion under S195. |
| Objective | Exercise active reset, resume and stop on a recreated VP. Qualify T2 on the integrated path. |
| Non-goals | No guest OS, Board implementation, private WHP integration, changes to Shared or release artifacts. |
| Reference Baseline | f0fbd24a2 and cumulative T2 from 9a8a82da4. |
| Candidate Proposal | [Lifecycle](../proposals/m0-execution-and-lifecycle.md). |
| Files And ABI Surface | runos only. A owns test/integration/machine/busy.c under app-runos. B and C read-only. Main owns control test, driver integration, docs, build and Git. |
| Applicable Rules | Guide, architecture, shared execution S195, coding, documentation, contributing. |
| Verification | Large RunOS x64 Release functional suite once. T audit uses exclusive control fixture with one warmup then 20 samples per workload, alternating order. Stop and pause under 1 s, settled drift under 50 ms, median idle under 10% of one CPU. Retain failures. |
| Expected Markers | Generation changes on reset. No paused progress, missed beat, stale stop or spin. |
| Asset Needs | Main owns build/.ninja/runos. 60 s functional cases, 120 s audit, one process at a time, 5 min idle and 20 min total. No blind retries. |
| Reporting Requirements | Join before build. T-level seven gates, functional proof, observations, limitations and push. |
| Stop Conditions | Scope conflict, timing failure, lost wake, unbounded shutdown. |
| Exit Criteria | Cumulative Large, lifecycle qualification and archive. |
| Original Owner Request | Continue the queue after moving audits to T closure. |
| Similar-Issue Sweep | Remove routine benchmark loops from default checks. Inspect shared timing boundaries and callback lifetime. |
