# M5 T594 - Shared x86 execution architecture and latency

S14 closed and pushed at fbb8e9400. S15 is active; T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S15 - Direct-index memory page proofs

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S15. |
| Admission And Approval | Coordinator admits the S14-selected design under the owner's continued generic optimization and 2026-12-10 automatic acceptance authorization. Targets: Shared source/test, NXVM governance and six PC artifact pairs, receiving MyNES and MyRaidenII artifact pairs. No product-private source changes. |
| Objective | Replace the two-entry FIFO proof lookup with a bounded single-index lookup; reduce repeated memory classification without changing guest memory transactions or device acceptance. |
| Non-goals | No guest data cache, new memory path, public API, App special case, clock change, Lib/Emulator modification or claim that desktop latency is solved. |
| Reference Baseline | Governance fbb8e9400; S13 release 6ee8347e5 and Shared dd10ef8e2. S14 evidence retains both positive and negative native comparisons. |
| Candidate Proposal | S15 row and S14 protected-memory research. Use one private sixteen-slot dimension, full-key match, unchanged classifier and conservative write admission; remove FIFO shifting. |
| Files And ABI Surface | src/x86-core/machine/{memory.h,memory.c,memory_interface.c}; existing memory-device test and affected manifests. Estimated production +14/-19; test +10 to 25/-0. Private layout grows 56 bytes, no public ABI. All sixteen EXEs rebuilt; per-target commits. |
| Applicable Rules | Single memory owner and inward dependencies; Lib Types vocabulary; original exception, parity, MMIO, alias and query semantics; no compatibility switch. Actual diff review, LF/manifests, background-only execution and source policy apply. |
| Verification | First dual-width focused Core memory tests and no-PGO fixed-work replay; test collision/full-key and invalidation beyond slots zero/one. Then cached full Release/publication and x64/x86 unit plus integration qualification; actual published icon receiving. Reuse stable Ninja/ccache. |
| Expected Markers | Identical read results, existing fault/query markers, collision and invalidation assertions, current manifest hashes, full test receipts, sixteen PE/identity/hash receipts, remote commit equality. |
| Asset Needs | S15 owns build/t594-s15 and transferred S14 bounded probes/reference images for qualification only. No source media changes; disposable copies of approved external inputs. Native probe 330 seconds, fixed replay 60 seconds, logs 64 MiB and scratch 2 GiB budget; archive summaries then use reviewed cleanup tool. |
| Reporting Requirements | Actual source/test diff, retained semantic paths, no-PGO algorithm evidence separate from release measurements, all verification and any unverified physical input/RDP boundary. Preserve negative observations. |
| Stop Conditions | Changed guest result/ticks, lost invalidation or dynamic provider call, foreign workspace changes, missing current artifact, or a new public contract need. Never publish known functional failure as an optimization. |
| Exit Criteria | Actual code-quality review, dual-width required tests, sixteen verified published EXEs, scoped commits pushed and clean worktree, coordinator automatic acceptance. T594 latency target remains open for further improvement. |
| Original Owner Request | Improve general x86 execution; prioritize slow Windows desktop icon population; include genuine complexity/code reductions, investigate regressions, and automatically close verified optimization S batches. |
| Similar-Issue Sweep | Review all existing allocation/reset/finalize/removal/decode/reindex invalidators and read/write/ROM/live/prefetch paths. Keep derived route masks separate because they prove different facts. |
