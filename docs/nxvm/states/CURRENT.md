# M5 T594 - Shared x86 execution architecture and latency

S28 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; no implementation S is currently active.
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

Coordinator acceptance reviews the pushed actual source/test/artifact/document
changes, source hashes, preserved failure boundaries, complete qualification,
provenance and cleanup. No manual owner decision is pending. The next S requires
its own active packet before research implementation starts.
