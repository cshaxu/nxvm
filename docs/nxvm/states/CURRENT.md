# M5 T594 - Shared x86 execution architecture and latency

S32 is coordinator-accepted and closed. T594 remains open; S33 is active.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md) |
[Latest release qualification](../etc/evidence/t594-s32-live-write-release.md)

[Active S33 audit](../etc/evidence/t594-s33-opcode-deep-audit.md): dispatch
reconciliation and nineteen grouped-owner responsibility mapping are recorded.
Narrow IDIV and scalar PUSH designs have passed isolated screens and are
selected for bounded implementation receivers; production remains unchanged.
The BA decode candidate has a documented cold-fetch timing difference to
resolve. The complete form-specific and manual review remains in progress.

| Progress | Evidence and boundary |
| --- | --- |
| S32 delivery | Pushed a9dc58cd6; Shared 490704541, MyNES c357bb655, MyRaidenII bdd803893. Production +5/-3, existing test +39/-4. No API/state/helper added. |
| Qualification | Both widths pass six focused regressions, 716 unit tests and 48 integration tests, including five desktop contracts and native MIDI. Sixteen final artifacts have verified hashes, PE widths and versions. |
| Acceptance | Coordinator actual-diff review, verification receipts, final deployed identity, previewed cleanup, remote equality and clean worktree satisfied S32's packet under standing automatic acceptance. |
| Cleanup | Only build/t594-s32 removed: 28 files / 877,637 bytes. Stable Ninja/ccache and user inputs preserved. |
| Current artifacts | PC 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. Eight Apps retain their x64/x86 pairs. |
| Remaining objective | Generic execution latency and Windows responsiveness remain open. S32 proves route-search elimination, not a newly measured desktop gain. S33 deepens the existing opcode audit. |

## S33 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S33 after accepted S32; one-session coordinator/executor roles. |
| Admission And Approval | Coordinator admission 2026-12-10 under the owner's renewed opcode/manual audit request and standing automatic optimization admission/acceptance. Research only; no production or artifact change. |
| Objective | Deepen S29's complete dispatch inventory into explicit form/mechanism evidence, identifying avoidable host work without removing architecturally required guest behavior; deliver implementation-ready screened designs. |
| Non-goals | No second inventory, new executor, production patch, timing downgrade, whole-ISA certification from lexical scanning, repeated real boot per opcode, external source import or artifact refresh. |
| Reference Baseline | Pushed S32 delivery a9dc58cd6 and Shared 490704541; S29 512-slot mechanism CSV, S30 implemented reuse, S31 exact-code desktop attribution and prior candidate dispositions. |
| Candidate Proposal | T594 S33 and its five completion criteria in m5-x86-execution-latency.md. |
| Files And ABI Surface | Read src/test x86-core and relevant x86-nxvm callers. Only NXVM research/task documents may change. Scratch experiments under build/t594-s33; no public ABI or production/test source change. |
| Applicable Rules | NXVM guide and CONTRIBUTING; shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT; NXVM design architecture/layout and source/research policy; coding/architecture governance skills. |
| Verification | Reconcile 512 dispatch rows and grouped forms against current handlers, profile/width/prefix/address distinctions and local Intel manual sections. Reuse existing regression owners. Screen selected concrete designs with matched no-PGO fixed work, final state and guest ticks where experiments are necessary; archive unfavorable results. Docs/LF/diff checks and actual-change review qualify research, not a production release. |
| Expected Markers | Every researched mechanism has an evidenced implemented/retain/reject/receiver disposition. Selected changes name exact files, diff estimate, fault/publication/invalidation boundaries and regression plan. Existing segment/TLB/prefetch/descriptor reuse is not counted as new work. |
| Asset Needs | Read-only canonical external Intel manuals, with source hashes retained. Stable Ninja/ccache only. Owned build/t594-s33 cap 2 GiB, probes 300 seconds, experiment builds 900 seconds, no-progress 10 minutes; hidden background long jobs. Preserve all sixteen EXEs and user inputs. |
| Reporting Requirements | Explain actual missed work versus required hardware semantics; separate structural simplification from measured gain. Report complete inventory disposition, exact authority, concrete minimal designs, tests reused, unresolved evidence and cleanup. |
| Stop Conditions | Do not infer permission to remove observable accesses, faults or guest time from hardware optimization prose. No production implementation before research review and a receiver packet. No new shared contracts or unreviewed external derivation. |
| Exit Criteria | Current inventory and form distinctions reconciled; manual/implementation evidence and candidate decisions complete for the admitted research universe; selected designs ready for bounded implementation, negative evidence retained, scratch archived/cleaned, docs checked, research committed/pushed and coordinator accepted. No claim that all future performance opportunities are exhausted. |
| Original Owner Request | Audit opcode implementations against Intel manuals for missed optimization, pursuing generic Windows execution efficiency rather than only DIR or cursor symptoms; automatically continue qualified optimization tasks. |
| Similar-Issue Sweep | Follow common decode, address, flags, timing and checkpoint owners across instruction families and variants. Preserve prior rejection evidence; reopen only with a changed design or diagnosed regression. Identify necessary semantic differences instead of unifying by superficial resemblance. |
