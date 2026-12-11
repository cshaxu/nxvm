# M5 T594 - Shared x86 execution architecture and latency

S35 research is accepted and closed at delivery `b5e6e6e6c`. S36 is active;
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md) |
[Research](../etc/evidence/t594-s35-desktop-reassessment.md)

## S36 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S36, one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing authorization to integrate useful generic execution reductions and automatically qualify/close subsequent optimization S tasks. Shared X86 Core changes and all receiving App artifacts are explicitly in scope. |
| Objective | Remove the duplicate DMA-request observation inside an already-admitted wait slice, preserving grants, ready gating, CPU locks, wait accounting and request withdrawal after service. |
| Non-goals | No new state, public interface, thread, cache or batching interval. No guest timing reduction, keyboard snapshot caching, blanket deadline caching, App-specific fast path, Lib/Emulator change or claimed whole-desktop speedup. |
| Reference Baseline | Pushed S35 research b5e6e6e6c; production and sixteen published artifact hashes remain the S34 baseline. Selected design and dual-width reference/candidate fixture receipts are in the S35 evidence. |
| Candidate Proposal | Receive t594-s35-dma-observation-design.patch. Rename the existing private helper to express CPU HOLD support only. The wait loop reuses its proven request; the non-wait branch explicitly retains its request callback, and every subsequent service iteration re-observes. |
| Files And ABI Surface | Shared src/x86-core/machine/machine_scheduler.c, test/x86-core/machine/executor_run_smoke.c and their manifests; NXVM task records; all sixteen receiving EXEs under NXVM, MyNES and MyRaidenII targets. Production estimate +6/-6, existing fixture +2/-1, two manifest hash entries. No public ABI changes. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout and source policy; coding-governance and architecture-governance skills. One observer owner, inward dependencies, Lib Types, LF, target-scoped P commits and final deployed-artifact identity. |
| Verification | Reuse the existing dual-width executor fixture for 286/386/AM386SXLV/486, wait/no-wait, idle, READY, CPU lock, reset and withdrawal. Check idle/blocked observation counts remain one and the one-service withdrawal count becomes two. Then affected Core units and cached complete dual-width unit/integration qualification with existing budgets. Review source/manifests/dependencies and all sixteen final deployed identities. All long work hidden/background. |
| Expected Markers | CORE:LOCKED-PORT:OK and CORE-EXECUTOR-RUN:OK; unchanged grant/wait assertions with fewer request callbacks; full qualification has no unexplained failure/skip; sixteen matching version/name/PE-width/hash receipts after final publication. |
| Asset Needs | Preserve original INI, CMOS, media and unrelated sessions. Reuse stable Ninja/ccache trees. Owned scratch build/t594-s36 cap 2 GiB; compile/link 600s per native operation, test budgets from registered tests, no-progress 10m. Use existing release PGO/publisher, with no new source performance percentage claim. |
| Reporting Requirements | Actual source/test/manifest diff, work-count proof versus measured throughput, retained observation boundaries, test results and unverified scope, sixteen artifact/source hashes, target commits, verified remote push and clean worktree. |
| Stop Conditions | Stop the affected branch for an unexpected correctness failure, public-contract expansion, timing downgrade, input ownership conflict or unrelated modification. Diagnose failures rather than weakening assertions or changing guest timing. No further permission is required for the already-approved in-scope reduction. |
| Exit Criteria | Selected design installed at the existing owner; actual-diff review confirms no callback between the reused observations and all post-service checks retained. Required double-width tests, final publication and sixteen identities pass; evidence and owned cleanup complete; target commits pushed, clean workspace, coordinator acceptance. T594 remains open. |
| Original Owner Request | Improve generic x86 execution efficiency through incremental justified reductions, preserve existing behavior, avoid leaving useful screened changes indefinitely as candidates, and automatically continue after qualification. |
| Similar-Issue Sweep | Inspect both helper callers, wait/no-wait and supported/legacy profiles. Do not remove post-DMA refresh/request checks, advance callbacks or callback-invalidated device observations merely because they look repeated. |
