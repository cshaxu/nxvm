# M5 T594 - Shared x86 execution architecture and latency

S23 research is coordinator-accepted. S24 is active; S22 remains the published baseline.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S24 - Qualify ordinary RAM prefetch and parity simplification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S24. |
| Admission And Approval | Owner's continuing generic optimization and automatic S acceptance authorization. Coordinator accepts S23 evidence and admits its combined patch; all sixteen product artifacts are affected by the required Shared release policy. |
| Objective | Reduce repeated ordinary RAM prefetch dispatch and byte parity work at the existing memory owner; validate Windows complete-icon receiving without claiming synthetic gains are desktop gains. |
| Non-goals | No new fast executor, callback/API, persistent state, trace omission, wider guest bus, timing downgrade, App-name branch, Lib/Emulator change or product/INI/media change. Do not confuse the board parity port with installed parity memory. |
| Reference Baseline | S22 release 5a4eb74cf and S23 admitted research 70dc441ff; [selected proof and exact patch](../etc/evidence/t594-s23-ram-prefetch-research.md). |
| Candidate Proposal | S24 row; exact S23 combined patch, no additional candidate or execution route. |
| Files And ABI Surface | Shared src/x86-core/machine/memory.c, its existing span comment in memory.h and cpu/cpu_interface.h; existing test/x86-core Machine parity and immutable-ROM fixtures plus affected manifests. Production/comments estimate +8/-6 net +2; tests +35 to +65/-3 to -8. No ABI change. Formal release refreshes sixteen EXEs for NXVM, MyNES and MyRaidenII, with their existing version identities; no App source/INI/media changes. |
| Applicable Rules | Read Execution, Documentation, Architecture and Coding rules, NXVM guide/architecture/layout, source policy, queue and roadmap. Preserve one owner, observation/failure boundaries, guest lane accounting and fixed-work no-PGO evidence. Sequential coordinator/executor review; no new external source imported. |
| Verification | Both-width focused Core/CPU prefetch, memory, parity, device and inspection tests; retain S23 no-PGO fixed outcomes. Native MyOB300 Windows complete-icon checkpoint and pause/resume/exit, wall versus process CPU separated. Refresh affected memory PGO counters with existing tooling. Cached full dual-width unit/integration qualification and sixteen PE/version/deployment checks; manifests, dependencies, diff and documentation checks. Explicitly report missing native/RDP boundaries. |
| Expected Markers | No guest data/tick/order change; no parity/trace/cache-control side-effect bypass; published coherent sixteen artifacts, precise test counts and limits, no claim of completed desktop-performance target. |
| Asset Needs | Own build/t594-s24 and transferred build/t594-s23; 2 GiB scratch, 32 MiB logs. Hidden bounded compile/probes 180/60 seconds, native receiver 330 seconds (285-second frame observation plus existing lifecycle cleanup), aggregate budgets follow existing release runner. Stable Ninja/ccache only. Archive and clean owned scratch after process exit; protect original media and older input fixtures. |
| Reporting Requirements | Report actual source/test diff and retained owners, performance variation including unfavorable runs, published commits, full qualification and unperformed desktop checks. Separate no-PGO research from PGO user release. |
| Stop Conditions | Changed guest values/order/ticks, partial destination mutation on declined span, lost parity fault or unsafe transaction collapse; refine at the owner or reject the concrete candidate, never bypass behavior. |
| Exit Criteria | Reviewed exact implementation and regressions, complete required cached qualification/publication, archived results and cleanup, scoped commits pushed, clean worktree; automatic S acceptance under owner authorization, T stays open. |
| Original Owner Request | Windows desktop icon rendering remains worst; continue meaningful generic execution improvements automatically, retain worthwhile simplifications and investigate regressions. |
| Similar-Issue Sweep | Live/observe RAM, immutable ROM, opted-in devices, parity-backed memory, aliases/A20/decode, external-cycle/cache-control callbacks, instruction/data/SMM/reset provenance, single/word/odd lane accounting and parity read/write owners. |
