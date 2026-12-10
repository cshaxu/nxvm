# M5 T594 - Shared x86 execution architecture and latency

S21 is closed; S22 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

## S22 - Packed CT-VGA write implementation and release

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S22. |
| Admission And Approval | Owner continuing generic optimization approval and automatic acceptance; coordinator accepts S21 research and admits its exact V2 replacement. Shared production and NXVM/MyNES/MyRaidenII artifact scopes authorized by the existing sixteen-EXE requirement. |
| Objective | Eliminate repeated four-plane CT-VGA write arithmetic while retaining guest values, ordering and actual desktop behavior. |
| Non-goals | No Lib/Emulator or CPU change, API, persistent state, alternate scalar path, timing downgrade, App special case, media/INI edit or lowered video cadence. |
| Reference Baseline | S21 V2 source and receipt; S19 published artifacts. S21 research file records reference pause failure, local single-plane costs and native receiving limits. |
| Candidate Proposal | S22 row of current T594 proposal; exact V2 only. |
| Files And ABI Surface | src/x86-nxvm/chips/ct-vga/ct_vga.c and its manifest; NXVM task evidence; sixteen assets across eight Apps. Production +29/-15 net +14, one replaced private helper and 64-byte immutable table; no ABI change. Existing permanent tests unchanged. |
| Applicable Rules | Single mechanism owner, inward dependencies, Lib Types vocabulary, no duplicated state; actual-diff review, no-PGO research before release PGO, stable Ninja/ccache, scoped commits and clean pushed tree. Read shared execution/architecture/coding/document rules and NXVM architecture/layout/source policy. |
| Verification | Exact selected-source hash; both widths existing CT-VGA tests, complete cached unit/integration groups, all sixteen publish targets and deployed hash/PE/version checks. Reuse compatible unchanged CPU/memory PGO counters. S21 native V2 proves complete icons and pause/resume/exit separately from synthetic proof. |
| Expected Markers | No failed tests concealed, all sixteen coherent artifacts, correct manifests and clean scope, explicit measured limitations; no whole-desktop speed claim from local benchmarks. |
| Asset Needs | Own build/t594-s22 and transferred build/t594-s21, at most 2 GiB and 32 MiB logs per stage; hidden background builds/tests at most 900 seconds each, publication 1200 seconds. Keep stable .ninja/.ccache; archive then safe cleanup after actual process exit. No new media needed. |
| Reporting Requirements | Actual source/test/manifest/artifact diff, full test results, native versus synthetic evidence, remaining desktop limitation and pushed commits. |
| Stop Conditions | Semantic mismatch, test failure or unaccounted source drift; investigate at the owner without weakening assertions or adding bypasses. |
| Exit Criteria | Reviewed exact source replacement, complete double-width qualification, sixteen deployed artifacts, manifests/docs checks, scoped commits pushed, clean worktree, archived and cleaned owned scratch; automatic S closure with T open. |
| Original Owner Request | Windows desktop icon rendering is worst; incrementally keep justified simplification, investigate regressions, automatically close optimization S tasks and continue. |
| Similar-Issue Sweep | All four write modes, zero/single/all plane masks, chain/odd-even/bank/latch semantics; retain distinct generic EGA semantics and transaction owners reviewed in S21. |
