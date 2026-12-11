# M5 T594 - Shared x86 execution architecture and latency

S41 research is accepted and closed at `0e6f16ba2`; S42 implementation is active.
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md)

## S42 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S42; one-session coordinator and executor. |
| Admission And Approval | Coordinator admission 2026-12-11 after S41's reviewed, pushed, clean delivery. Standing owner authorization covers justified generic performance reductions and automatic acceptance of completed optimization batches. |
| Objective | Integrate S41's single crossing-transfer helper and non-paged preparation bypass, preserving CPU-visible behavior while removing duplicate transfer setup and reducing ordinary transfer frames. |
| Non-goals | No mouse scaling, App-specific CPU branch, new cache, public API, timing downgrade, separate executor or performance claim based only on PGO. Do not integrate the superseded extraction-only experiment. |
| Reference Baseline | 0e6f16ba2; S40 production and sixteen publications remain the baseline. S41's exact patch, candidate source hash, fixtures, fixed-work results and limitations are in its research receipt. |
| Candidate Proposal | Apply the frozen +59/-71 CPU design. Keep both page validations before either commit, physical transfer order, exception checks, legacy lanes, preview/provenance and 486 timing. Non-paged crossing spans use linear addresses and zero attributes without two unused page records. Retain validation-only access as a distinct responsibility. |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_instructions.c and manifest; minimal existing test/x86-core/cpu/cpu_tlb_smoke.c regression and manifest. No public ABI or persistent state. Consumers: NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII; update all sixteen prescribed publications with separate target commits. Other production packages remain unchanged. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout and source policy; existing coding/architecture governance skills. CPU owns translation and faults; Core owns routes. No outside code/media import. |
| Verification | Check applied source against S41's candidate identity. Extend one existing translation fixture for non-paged crossing reads/writes and counts; reuse paging/fault/bus tests. Complete cached x64/x86 build, all registered unit/integration suites, source-matched release PGO and sixteen publication identities through original Ninja trees. Verify owner inputs, manifests, dependencies, LF/docs and actual diff. Push every scoped commit immediately. |
| Expected Markers | Complete registered test sets pass without silent omission; sixteen PE width/version/hash identities match publication receipts. No guest state, tick, fault or callback-order difference. Research results remain bounded and separate from release qualification. |
| Asset Needs | Existing stable build/.ninja/gcc-x64-release and gcc-x86-release plus build/.ccache. Owned scratch build/t594-s42, cap 512 MiB; no protected media copy. Hidden budgets: build 1800 seconds, full suite 1800 seconds, PGO 600 seconds, aggregate publication 900 seconds (S40 needed 507 seconds). Investigate 180 seconds without output; verify native state before restart. |
| Reporting Requirements | Actual source/test/manifest diff, retained/deleted paths, sixteen receipts, exact suite counts and unverified desktop boundaries. Separate structural reduction from measured throughput; no Windows launch or pointer improvement claim without actual evidence. |
| Stop Conditions | Investigate unexpected source identity, guest/fault/tick/order change, ownership violation, required test failure, publication mismatch or owner-input mutation. No new public contracts or unrelated production changes. |
| Exit Criteria | Exact design and minimal regression integrated; complete cached dual-width qualification and sixteen publication checks pass; actual review, scoped commits/push, scratch archival/cleanup and clean worktree. Coordinator may accept under standing approval; T594 remains open. |
| Original Owner Request | Windows machine execution remains slow. Integrate sound generic code/work/structure reductions without material regression; investigate adverse results instead of abandoning useful simplification. Do not assume an OB300-specific mouse multiplier. |
| Similar-Issue Sweep | Ordinary/cross-page reads and writes, validation/commit/transfer order, second-page faults, live TLB invalidation, preview, legacy lanes, MMIO and 486 accounting. No speculative bypass for validation-only or callback-sensitive paths. |
