# M5 T594 - Shared x86 execution architecture and latency

S51 closed at 14b2d755b. S52 research is delivered for coordinator review;
local timing reuse is selected for S53 implementation. T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).
[Research evidence](../etc/evidence/t594-s52-retirement-handoff.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S52, single-session coordinator then executor. |
| Admission And Approval | Owner standing automatic S admission/acceptance and direction to optimize actual MyPC110 startup to the pen-location prompt. Previous S51 is verified research progress, not goal completion. |
| Objective | Prove which repeated Core execution-to-retirement work is removable and qualify a minimal generic candidate against the real boundary contract. |
| Non-goals | No permanent production/test/assets modification during research; no skipped stop/reset/debug/READY/refresh boundary, PC110 exception, timing downgrade, second clock or persistent CPU mirror. No PGO tuning. |
| Reference Baseline | Clean pushed 14b2d755b, unchanged S50 source/publication and S51 native sampling. S51 rejects expanded training; current x64 prompt 67.671s is a single observation, not a speedup guarantee. |
| Candidate Proposal | Enumerate entry/post-execution/resumed-wait control and time states. First test reusing the existing copied timing result within one run instead of recapturing it for event_ticks on each pending-retirement pass. Verify every CPU timing mutation and callback boundary; reject if reset/event/debug can invalidate the local snapshot. Separately decide whether any loop edge can be removed without moving observable checks. |
| Files And ABI Surface | NXVM packet/proposal/history/evidence and disposable build/t594-s52. Read x86-core CPU timing/machine and corresponding tests, x86-nxvm attachments and MyPC110 receiving. Scratch candidate machine.c only initially; no public API/state/layout or persistent source change. |
| Applicable Rules | NXVM guide reading set, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy; architecture/coding governance skills. CPU owns timing; Core owns pending retirement and elapsed publication. |
| Verification | Static writer/callback inventory and finite boundary ledger; existing Machine fixtures compiled against baseline/candidate for both widths; fixed-work no-PGO state/tick/output comparisons, capture-operation counts and bounded throughput. Native PC110 comparison only for a justified candidate. Preserve tracked src/test/assets hashes. Docs/LF/diff review. |
| Expected Markers | Identical state, retirement counts, ticks, event order and partial-budget behavior. Fewer captures or a demonstrated control-flow reduction without extra persistent state. Actual receiving, if run, ends at 640x475 CRC 68a22286 with normal pause/resume/exit. |
| Asset Needs | Existing products and copied owner media only for any qualified receiving. No new release in research; selected source change transfers to a fully qualified implementation S. |
| Reporting Requirements | Exact candidate diff, finite invariants/fixtures, measured work reduction versus throughput, accepted/rejected dispositions and a concrete implementation receiver; no local proof promoted to complete startup qualification. |
| Stop Conditions | Owned build/t594-s52 only; hidden jobs, poll same live PID. 600s bounded build/probe stages and 300s actual endpoint budget. Preserve stable Ninja/ccache and profiles. Archive necessary evidence then preview-first cleanup after exit. |
| Exit Criteria | Complete finite boundary/writer review, candidate correctness/work evidence or justified rejection, unchanged tracked production/test/assets, archived receipts and cleanup, scoped pushed research and coordinator review. |
| Original Owner Request | Optimize generic x86 execution and now prioritize PC110 startup to its genuine pen-location prompt; integrate justified simplifications without guest shortcuts or hiding regressions. |
| Similar-Issue Sweep | Inspect timing captures at observation/qualification and instruction/event-only waits, reset/shutdown/debug callbacks, CPU bus advance and attachment callbacks. Distinguish legitimate retained reads from duplicate same-round copies. |
