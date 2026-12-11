# M5 T594 - Shared x86 execution architecture and latency

S29 is coordinator-accepted and closed. T594 remains open; S30 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| Research baseline | Pushed 7c44fbd6c contains the completed bounded S29 manual/opcode reuse audit, design patch and experiment receipts. No production or release changes. |
| Selected implementation | Bit-scan/result reuse and instruction-local descriptor reuse through direct far transfers, gates and tasks; research estimate +138/-269, net -131 across two CPU files. |
| Timing boundary | Cold no-cache TSS16 duplicate descriptor charges become 34 rather than 40; manual aggregate and existing cache/failure matrix support this correction. It is separate from host throughput. |
| Current artifacts | All sixteen final S30 EXEs are published, with verified deployed hashes and PE widths. Both widths pass 716 unit and 48 integration tests. Product versions remain PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. No tracked non-EXE asset changed. |
| S29 qualification | Both-width finite and focused no-PGO experiments pass; existing CPU cache matrix passes. Docs/LF/diff pass, 493 scratch files / 101,383,542 bytes cleaned after exit verification. |
| Remaining objective | Generic execution latency and Windows desktop responsiveness remain open. No new S30 desktop-latency measurement is claimed. Scoped delivery and coordinator acceptance remain. |
| S30 implementation progress | Combined design installed in two CPU files; existing three tests extended and two manifests updated. Production C +142/-261 (net -119), test C +51/-4 (net +47). Both widths pass focused tests, fixed-work no-PGO comparison, final PGO training, aggregate builds and full unit/integration suites. Final sixteen publication after two indentation-only review corrections also passes. |
| S30 build boundary | Initial build correctly rejected stale S28 PGO counters. Original mismatch evidence retained; no-PGO receiving and final PGO qualification passed. Final publication is verified against Shared source/test commit 3ef403e6c. All owned processes exited and 71 scratch files / 8,706,089 bytes were cleaned; scoped delivery is being finalized. |

## S30 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S30 after accepted S29; one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing authorization to implement clean generic optimizations, automatically accept subsequent S tasks, and publish all sixteen EXEs for Shared changes. |
| Objective | Implement the complete selected S29 bit-scan and descriptor-reuse design, reducing duplicated host work while preserving architectural state, fault/publication order and correctly modeled guest timing. |
| Non-goals | No new public API, persistent cache, alternative executor, App-specific CPU shortcut, Lib/Emulator change, speculative pipeline model or unrelated source cleanup. |
| Reference Baseline | Pushed research 7c44fbd6c and unchanged S28 source/release baseline. Archived t594-s29-reuse-design.patch is the reviewed implementation design, not previously installed code. |
| Candidate Proposal | T594 S30; S29 audit and experiment/cleanup receipts under docs/nxvm/etc/evidence. |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_instructions.c and cpu_timing_model.c, necessary existing test/x86-core CPU fixtures/tests and corresponding manifests; NXVM records. Publish affected assets for NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII, using target-scoped commits. No public ABI change. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, coding and architecture governance skills, NXVM design architecture/layout/UX, source policy and current artifact/build rules. |
| Verification | First inspect actual combined patch and preserve source boundaries. Extend existing tests minimally for accepted descriptor reads and cold TSS16 timing; reuse cache/fault matrix. Run no-PGO matched fixed-work baseline/candidate on x64/x86 with state/tick checks; report intended timing correction separately. Use stable cached Ninja x64/x86 graphs for full unit and integration qualification; build/deploy/hash/PE-check all sixteen EXEs, preserve non-EXE assets. Run manifests, dependencies, types, LF, docs and diff checks. |
| Expected Markers | Single descriptor owner within each instruction; no cross-instruction descriptor cache; zero bit-scan semantics unchanged; required distinct descriptors and writes preserved; complete qualification with failures retained and resolved, sixteen matching releases, no whole-tree perfection or unmeasured desktop gain claim. |
| Asset Needs | Existing external ROM/media and owner INI/snapshot remain untouched. Owned scratch build/t594-s30, cap 2 GiB; individual compile 300 seconds, focused test 180 seconds, full test uses registered budgets, background batch inspected on progress with 30-minute no-progress limit. Stable build/.ninja and build/.ccache remain reusable. Long tasks hidden/background. |
| Reporting Requirements | Report actual production/test diff, preserved boundaries, timing and throughput evidence separately, original failures, sixteen deployment hashes, qualification scope, unverified desktop/RDP boundaries and pushed commit IDs. |
| Stop Conditions | Do not silently alter fault ordering, discard failures, weaken tests, add public state or modify unrelated user assets. New out-of-scope shared owner changes require coordinator review; preserve unrelated work. |
| Exit Criteria | Selected combined design implemented and actual-change reviewed; no unresolved correctness/timing regression; required cached double-width tests and sixteen artifacts complete; manifests/docs/current/history updated; scoped commits pushed and tree/scratch clean; coordinator automatic acceptance. |
| Original Owner Request | Audit supported opcodes against Intel manuals for missed optimizations after visible Windows icon improvement; implement clean reductions without depending solely on one DIR symptom or PGO. |
| Similar-Issue Sweep | Direct/gated CALL/JMP, RETF/IRET and task entry/return, 286/386/486/AMD, preview/Debug and cold/partial cache paths; bit-scan zero/width/alias/timing consumers; preserve NEC/FPU and board/device observation boundaries. |
