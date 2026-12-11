# M5 T594 - Shared x86 execution architecture and latency

S31 is coordinator-accepted and closed. T594 remains open; S32 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md) |
[Latest research](../etc/evidence/t594-s31-desktop-reassessment.md) |
[Latest release qualification](../etc/evidence/t594-s30-opcode-reuse.md)

| Progress | Evidence and boundary |
| --- | --- |
| S30 release | Accepted and closed. Shared source/test 3ef403e6c; sixteen qualified artifacts at delivery 5564b528b. Both widths passed 716 unit and 48 integration tests. |
| S31 research | Accepted at pushed 7d9afeac2 under standing automatic-acceptance authorization. Both unchanged releases pass complete-icon receiving and pause/resume/exit; exact-text sampling and matched no-PGO pairs are archived. |
| Performance boundary | Matched complete-icon CPU ms: x64 59156 to 56890, x86 76750 to 72531. The x64 icon-only interval is 374 ms higher; single pairs do not prove a uniform or stable speedup. No physical RDP claim. |
| Selected next change | Reuse an existing read-proven live device-page route during writes. Both scratch widths preserve one million device queries/writes while removing one million candidate-route lookups. Production design +5/-3, no API/state/helper. |
| Cleanup and unchanged scope | S31 touched research documents only. All sixteen artifact hashes, original inputs and stable PGO settings remain unchanged. Formal cleanup removed 159 owned files / 300,058,886 bytes. |
| Current artifacts | PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. Eight Apps retain their x64/x86 pairs. |
| Remaining objective | Generic execution latency and Windows responsiveness remain open. S32's +5/-3 implementation is reviewed; both widths pass six focused regressions, 716 unit tests and 48 integration tests. Sixteen final artifacts are verified; scoped delivery and acceptance remain. See the [qualification](../etc/evidence/t594-s32-live-write-release.md). |

## S32 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S32 after accepted S31; one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's standing authorization to implement useful generic reductions and automatically accept subsequent optimization S tasks. Shared X86 Core and its test are in scope; all eight Apps receive rebuilt artifacts. |
| Objective | Implement S31's one-function live-page write reuse through the existing span resolver, preserving every live query, failure and side-effect boundary; qualify and publish the integrated result. |
| Non-goals | No new cache, helper, state, API, device acceptance memo, second memory path, timing downgrade, Lib/Emulator/App source change, or claim of a desktop percentage from the short write probe. |
| Reference Baseline | Pushed S31 research 7d9afeac2; unchanged Shared baseline 3ef403e6c and S30 artifacts. The archived t594-s31-write-proof-design.patch applies to current memory.c. |
| Candidate Proposal | T594 S32 in m5-x86-execution-latency.md; detailed design and positive/negative results in t594-s31-desktop-reassessment.md and its JSON receipt. |
| Files And ABI Surface | Shared src/x86-core/machine/memory.c (+5/-3 estimate), existing test/x86-core/machine/machine_memory_device_registration_smoke.c (about +20-40), their manifests; NXVM task/evidence documents and sixteen EXEs in assets. No public ABI, new state or interface. MyNES/MyRaidenII artifacts use separate target commits. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM design architecture/layout/UI, source policy, coding/architecture governance skills, and consumer guides for artifact publication. |
| Verification | Extend existing warm-write registration cases for dynamic query failure/decline, invalid input and range/decode invalidation. Run both widths' affected memory/ROM/prefetch regressions and corpus checks. Reuse S31 fixed-work evidence unless implementation materially differs. Retrain release PGO separately, cached-build all products, run full dual-width unit/integration suites, publish and hash/PE-verify all sixteen EXEs. Review actual diff, manifests, docs/LF/whitespace; verify remote and clean tracked worktree. |
| Expected Markers | Warm LIVE writes use the existing known-provider entry; every device query still occurs with WRITE access. RAM/ROM, cold writes, partial claims, snoops, parity, observers and invalidation retain their existing behavior. Full release receipts identify exact source and artifacts. |
| Asset Needs | Stable build/.ninja/gcc-x64-release and gcc-x86-release plus build/.ccache. Owned build/t594-s32 scratch capped at 2 GiB; individual probes 300 seconds, test timeouts unchanged, build/publication 1800 seconds, no-progress budget 10 minutes. Hidden/background long jobs only. Preserve INI, disks, CMOS, snapshots and external originals. |
| Reporting Requirements | Separate structural work reduction from measured throughput. Report production/test actual deltas, positive and negative validation, sixteen hashes, PGO provenance, commit scopes, unverified RDP boundaries and cleanup. |
| Stop Conditions | Do not suppress errors or bypass live queries. Scope changes, new public contracts or unproven ownership require design review before implementation. An unexplained new regression blocks qualification, not evidence retention; never restart a live job solely because a tool observation times out. |
| Exit Criteria | Selected production and minimal test changes are installed and reviewed, double-width component/full qualification and sixteen-artifact release pass, manifests and governance pass, owned processes exit and scratch is archived/cleaned, scoped commits reach origin and coordinator acceptance is recorded. T594 remains open for subsequent latency reassessment. |
| Original Owner Request | Pursue useful structural/algorithmic optimization incrementally after opcode auditing, retain unfavorable evidence, avoid endless candidates and automatically continue qualified optimization S tasks. |
| Similar-Issue Sweep | Compare read/write/prefetch/query consumers of the existing page proof. Preserve ROM versus LIVE meaning, boolean guards, same-page checks, dynamic provider fallback, aliases/raw/CPU-only exclusions and all range/reset/decode invalidation owners. |
