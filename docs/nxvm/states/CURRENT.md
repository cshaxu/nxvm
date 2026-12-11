# M5 T594 - Shared x86 execution architecture and latency

S28 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; S29 research is delivered for coordinator actual-change review.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| S28 delivery | Shared e9d2108e0, MyNES dc808b4e5, MyRaidenII 96e5e1b21 and NXVM 1b18bc05f, all pushed. CPU-owned TLB now serves 386/AM386SXLV; no new API, state or App-specific path. |
| Current release | Sixteen x64/x86 EXEs rebuilt, deployed and hash/PE verified. PC 0.5.0594, MyNES 0.0.0044 and MyRaidenII 0.0.0007 identities remain. Forty non-EXE assets unchanged. |
| Qualification | X86 full 716/716 unit pass; x64 cumulative 714 initial passes plus both repaired Board fixture repeats. Both widths pass all 48 integration tests and final-source Core 196/196. Initial failures remain archived. |
| Performance | Matched no-PGO native icon CPU 16.140 to 13.359 seconds; separate final PGO release 14.219 to 11.500 seconds. Both final pairs reach complete icons and pass pause/resume/exit. No physical RDP/native x86 Windows timing claim. |
| Review | [Evidence](../etc/evidence/t594-s28-386-translation.md) and [receipt](../etc/evidence/t594-s28-386-translation.json) retain actual diff, sources, original adverse outcomes and limitations. Production C +59/-54 net +5; tests +206/-58 net +148. |
| Cleanup | All owned processes exited; formal preview/apply removed 225 files / 58,400,110 bytes. Original media, retained older receiver inputs and stable caches remain. [Cleanup receipt](../etc/evidence/t594-s28-cleanup.json). |
| Next planned | S29: Intel-manual mechanism audit reconciled against supported opcode/profile/mode/width/addressing coverage, looking for missed reuse and duplicated host work. Research/design before grouped implementation, not a task per opcode. |
| Remaining objective | General execution latency and Windows desktop responsiveness remain open. The owner reports noticeable improvement; no claim that all performance opportunities or instruction semantics are exhausted. |
| S29 research progress | [Active audit](../etc/evidence/t594-s29-manual-reuse-audit.md) maps 512 dispatch slots to 19 mechanism families. Scratch no-PGO dual-width experiments validate bit-scan/result reuse (-54 draft lines) and direct far-transfer descriptor reuse (-68 draft lines); production and sixteen releases remain unchanged. |
| S29 remaining | Gate/task drafts, the existing cache matrix and actual TSS read counts now pass both widths; the cold TSS16 penalty difference is traced to duplicate descriptor charges (40 to manual aggregate 34). Two-file design archived (+138/-269); final research review, sixteen artifact hashes, documentation/LF/diff checks and formal cleanup pass. Pushed delivery and coordinator acceptance remain. No production or desktop qualification claim; no S29 acceptance yet. |

Coordinator acceptance reviews the pushed actual source/test/artifact/document
changes, source hashes, preserved failure boundaries, complete qualification,
provenance and cleanup. No manual owner decision is pending. The next S requires
its own active packet before research implementation starts.

## S29 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S29 after accepted S28; one-session coordinator/executor roles. |
| Admission And Approval | Owner requested systematic Intel-manual/opcode review after visible S28 improvement; standing automatic optimization S admission and acceptance. Coordinator admits research on 2026-12-10. |
| Objective | Reconcile the supported Intel opcode universe with manual-defined reuse and current CPU/Core execution owners, identifying missed architectural reuse and unnecessary host computation before implementing grouped improvements. |
| Non-goals | No production/test-corpus/build/manifest/EXE modification, speculative pipeline simulation, new executor/cache/API, timing downgrade or whole-ISA correctness certification. NEC/FPU semantics remain distinct, included only as preservation consumers. |
| Reference Baseline | Clean pushed 4b1e4b691; S28 source e9d2108e0 and sixteen qualified release hashes. |
| Candidate Proposal | T594 S29 row and this packet; create t594-s29-manual-reuse-audit.md with the frozen mechanism/opcode coverage ledger and dispositions. |
| Files And ABI Surface | NXVM CURRENT, proposal, history and bounded research evidence only. Read src/test/x86-core and x86-nxvm, earlier T594 research, archived original manuals and read-only external references where needed. Scratch experiments may compile current-source equivalents without modifying tracked source. No ABI change. |
| Applicable Rules | NXVM guide, CONTRIBUTING, EXECUTION lifecycle and convergence ledger, DOCUMENT, shared ARCHITECTURE/CODING and governance skills, NXVM architecture/layout/queue/roadmap/source policy; PDF skill for original manuals. |
| Verification | Enumerate actual primary/secondary dispatch and group forms with source hashes, profiles, widths and address/mode guards; map every supported family to the audited shared mechanisms. Trace every selected mechanism's owner and invalidators against manuals and current tests. For proposed changes, finite correctness/counterexample and matched no-PGO fixed-work probes on both widths; no repeated full release tests for unchanged production. Recheck sixteen artifact hashes, LF/docs/diff and scratch cleanup. |
| Expected Markers | Complete bounded coverage ledger with no unexplained holes; primary-manual versus L2/model distinctions; each candidate accepted-for-implementation, already-covered, rejected with reason or explicitly deferred with receiver. Concrete file/diff design, invalidation/fault boundaries and existing regression owners for selected candidates. No microbenchmark result called desktop improvement. |
| Asset Needs | Archived manuals remain external. Research output only build/t594-s29, owned by S29, cap 512 MiB; extraction 120 seconds, probe build 300 seconds, finite experiments 180 seconds each. Hidden background long tasks; stable Ninja/ccache reused, no new task build tree. Archive evidence/hashes then formal cleanup after verified process exit. |
| Reporting Requirements | Report frozen inventory, omissions and their causes, manual references, actual caller/test coverage, selected designs with diff estimates and negative evidence. Explain which mechanisms are already implemented and why per-instruction checks must remain. |
| Stop Conditions | Do not implement production or infer complete opcode correctness from text inventory. A new source/license/interface boundary or unsafe experiment requires packet review; preserve unrelated changes and original media. |
| Exit Criteria | Complete the frozen reuse-audit universe and opcode-family mapping; resolve designs now rather than handing unknown decisions to implementation. Archive experiments and limitations, unchanged sixteen releases, actual-change review, scoped pushed research delivery, clean worktree/scratch, coordinator automatic acceptance. |
| Original Owner Request | Windows desktop icon drawing remains the worst perceived phase; inspect opcode order against Intel manuals for hardware-supported optimizations missed in the emulator, retaining generic clean reductions. |
| Similar-Issue Sweep | Cross-check each reuse mechanism across Intel profiles and primary/secondary/group dispatch; distinguish mandatory access-time checks from cached descriptor/translation facts, and inspect reset, state changes, self-modifying code, Debug, DMA and fault boundaries. |
