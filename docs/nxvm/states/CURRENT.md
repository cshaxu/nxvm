# M5 T594 - Shared x86 execution architecture and latency

S22 is closed at 783caae8f. S23 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S23 - Plain-RAM prefetch and parity arithmetic research

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S23. |
| Admission And Approval | Owner's continuing generic optimization and automatic S acceptance authorization; coordinator admits bounded research from S22. No production change admitted yet. |
| Objective | Determine whether the existing prefetch-span owner can safely batch ordinary live RAM without parity side effects, and whether its existing byte parity calculation can lose its data-dependent loop. Focus actual CPU/Core work behind desktop execution. |
| Non-goals | No new fast executor, callback/API, persistent state, trace omission, wider guest bus, timing downgrade, App-name branch, Lib/Emulator change or product/INI/media change. Do not confuse the board parity port with installed parity memory. |
| Reference Baseline | S22 closure 783caae8f and release 5a4eb74cf; S12 live-prefetch proof, S21 transaction ownership review, current memory and CPU guards. |
| Candidate Proposal | S23 row. Two bounded memory-owner candidates: widen existing RAM span admission only when no parity side effect exists; replace the private byte parity loop with exact constant-work bit arithmetic. |
| Files And ABI Surface | Research src/x86-core/machine/memory.c, cpu_bus.c, CPU prefetch guards and board parity installation; reuse test/x86-core/machine immutable-ROM, device-registration and inspection fixtures. Scratch only initially. Estimated production one file, roughly +3 to +7/-4 lines; test plan extends existing fixtures, no new test framework or ABI. |
| Applicable Rules | Read Execution, Documentation, Architecture and Coding rules, NXVM guide/architecture/layout, source policy, queue and roadmap. Preserve one owner, observation/failure boundaries, guest lane accounting and fixed-work no-PGO evidence. Sequential coordinator/executor review; no new external source imported. |
| Verification | Trace actual MyOB300 configuration to installed parity/cache-control facts. Prove span rejection for parity, trace, hold/lock, special/reset/SMM, decode and cross-page cases; preserve byte values, counters, final access and ticks. Compare actual component calls and existing CPU execution fixture on x86/x64 without PGO. Exhaust all 256 parity inputs and preserve fault delivery. Native receiving only if a candidate is selected and appropriate. |
| Expected Markers | Concrete eligibility and ownership proof, exact candidate diff, both-width equivalence and actual-path cost, select/reject disposition without turning hypotheses into measured desktop speed claims. |
| Asset Needs | Own build/t594-s23, at most 1 GiB and 32 MiB logs; hidden background compiler budget 180 seconds, fixed probes 60 seconds, optional native receiver 300 seconds. Reuse stable Ninja/ccache and approved input copies; archive and clean owned scratch or explicitly transfer to immediate implementation. |
| Reporting Requirements | Distinguish generic opportunity from actual OB300 applicability, source work reduction from throughput, and synthetic/native evidence. Source/tests/sixteen assets stay at S22 until a separate implementation admission. |
| Stop Conditions | Changed guest values/order/ticks, partial destination mutation on declined span, lost parity fault or unsafe transaction collapse; refine at the owner or reject the concrete candidate, never bypass behavior. |
| Exit Criteria | Reviewed designs and candidate decisions with fixed-work proof and exact receiving plan; unchanged production/test/artifact hashes, documented evidence, scoped pushed research, clean tree and bounded scratch disposition; automatic S closure, T open. |
| Original Owner Request | Windows desktop icon rendering remains worst; continue meaningful generic execution improvements automatically, retain worthwhile simplifications and investigate regressions. |
| Similar-Issue Sweep | Live/observe RAM, immutable ROM, opted-in devices, parity-backed memory, aliases/A20/decode, external-cycle/cache-control callbacks, instruction/data/SMM/reset provenance, single/word/odd lane accounting and parity read/write owners. |
