# M5 T594 S3 - Chip-local repeated-work reductions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: owner-accepted S2 is closed; S3 is the next unused subtask in open T594. |
| Admission And Approval | Owner accepted S2 and requested continuation on 2026-12-04. One session performs coordinator and executor roles sequentially. Targets: Shared X86 NXVM chips/tests; NXVM governance and six PC artifact pairs; MyNES and MyRaidenII receiving artifact pairs only. |
| Objective | Implement ledger A9: reuse 8042 endpoint observations within unchanged phases; avoid idle BAT consumption attempts; simplify RTC IRQ cause/enables and periodic deadline arithmetic while preserving full-width results. |
| Non-goals | No Lib, Emulator, X86 Debug, X86 IBM PC, X86 Core or App source change; no public API, persistent cache/state, new timing model, machine shortcut or transaction relocation. No INI, media, ROM, snapshot or sibling-repository changes. |
| Reference Baseline | Accepted S2 through 9cee73cb2, Shared production 9e4b3ba9f; both widths passed 717 unit and 48 integration tests. Six PC pairs remain 0594, MyNES 0044 and MyRaidenII 0007. |
| Candidate Proposal | [Execution latency](../proposals/m5-x86-execution-latency.md), [fixed chip design](../etc/evidence/t594-s1-research-design.md#selected-chip-designs), [ledger](../etc/evidence/t594-s1-execution-architecture.md) batch A9. |
| Files And ABI Surface | src/x86-nxvm/chips/kbc8042/controller.c and chips/rtc146818/rtc.c; existing controller_contract_smoke.c and rtc_contract_smoke.c in matching test owners; two manifests. Expected production +68/-75, net -7; existing fixture extensions approximately +50-100/-0-10. No public ABI/layout change or new test target. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/DOCUMENT/ARCHITECTURE/CODING, NXVM design ARCHITECTURE/CODING/ROADMAP, source policy; architecture-governance and coding-governance skills. Preserve one chip owner/path, callback mutation boundaries, Lib vocabulary, LF and target-separated P commits. No external source or new release input. |
| Verification | Extend existing tests only where S1 proof is not durable: endpoint/BAT counts and response ordering, wide RTC phase/deadline boundaries. Reuse existing IRQ truth table, calendar, transport/translation and board-wiring tests. Run focused x64/x86 suites, full build-unit-tests and CTest unit suites, then run-integration-tests. Build/publish all sixteen products with the existing all-products entry, stable Ninja trees and ccache. Core PGO sources are unchanged; reuse validated profiles. Reconcile normal integration post-build deployment before final PE/version/debug-section/hash checks. Verify manifests, dependency/Types gates, documentation and git diff --check. |
| Expected Markers | Required builds/tests exit zero with no failures/skips; sixteen current Release EXEs with fixed versions and verified hashes; non-EXE assets unchanged; reviewed target-separated commits pushed and clean worktree. Do not infer a product percentage speedup from semantic/count tests. |
| Asset Needs | Existing external BYOB inputs only. build/t594-s3 belongs to S3, <=4 GiB; each build <=3600 seconds, unit <=1200, integration <=1800, no-progress <=600 using actual child/test progress rather than only buffered Ninja output. Hidden persistent pollable jobs; existing .ninja/.ccache retained. Small S1 chip replay inputs transfer to S3; S2 logs are archived and may be cleaned after verified process exit. |
| Reporting Requirements | Report bounded design and estimated diff before implementation; report final actual source/test counts, retained paths, full gate results, final artifact hashes and pushed commits. Distinguish automatic integration from manual desktop/RDP and throughput acceptance. |
| Stop Conditions | Public-contract expansion, observable ordering change, unsupported lifetime assumption or reproducible material regression requires coordinator review; no warning/test suppression or model downgrade. Routine in-scope choices need no further owner approval. |
| Exit Criteria | Complete A9 implementation and same-path review, required dual-width focused/full qualification and sixteen releases, indexed evidence and actual-diff review, clean pushed target-scoped delivery; return for owner acceptance before S closure. |
| Original Owner Request | Improve generic x86 execution through proven reduced work and simple ownership. Owner accepted S2 and requested the next step; no speculative mechanism or per-model fix. |
| Similar-Issue Sweep | Inspect every 8042 endpoint observation across enqueue/IRQ/keyboard mutation, preserve delayed-response/BAT phase priority and one-byte admission; preserve RTC PF without PIE, all enable/cause combinations, reset/rate transitions and 64-bit overflow fallback. Other ledger dispositions retain their S1 reasons. |

| Task | Status |
| --- | --- |
| T594 S3 | Active: bounded 8042/RTC implementation from accepted S1 design. S4 remains the receiving throughput/architecture review. |
| T594 S2 | Owner accepted and closed on 2026-12-04. [Review](../etc/evidence/t594-s2-core-reductions.md), [verification and sixteen hashes](../etc/evidence/t594-s2-verification.json), [history](../history/M5-T594-x86-execution-latency.md). No measured product-speedup claim. |
| T593 | Stage-closed through 50860418a. [Closure](../history/M5-T593-ob300-performance.md); inherited guest latency remains a T594 obligation. |

[Prior status records](../history/M5-T593-prior-current-records.md)
