# M5 T594 - Shared x86 execution architecture and latency

S24 is coordinator-accepted and closed under the owner's automatic optimization
acceptance. T594 remains open; S25 is admitted for bounded desktop execution research.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[Task history](../history/M5-T594-x86-execution-latency.md)

| Progress | Evidence and boundary |
| --- | --- |
| Latest release | 5664dfa91; Shared c55e150b3, MyNES 7a0ba2ca0, MyRaidenII 6993f5108. All pushed; clean worktree before closure governance. |
| Implemented | Proven ordinary RAM prefetch reuses the existing span owner without parity side effects; byte parity uses exact fixed work. Production/comments +9/-7 net +2; tests +34/-3 net +31; no API/state or App/Lib/Emulator source change. |
| Qualification | x64/x86 each pass 716 unit and 48 integration tests, nine focused memory/bus tests and one immutable-ROM fixture. Sixteen EXEs published with PE/version/deployment hashes; [release](../etc/evidence/t594-s24-ram-prefetch-release.md). |
| Performance evidence | S23 no-PGO CPU work preserves instruction/tick/results. One matched native x64 icon phase falls from 16.062 to 14.094 s wall and 14.875 to 13.594 s process CPU; both complete the same icon checkpoint and pause/resume/exit. This is not a statistical or universal gain. |
| Remaining objective | Windows desktop icon population and general execution latency remain open. Physical RDP and native x86 Windows receiving were not repeated. Further optimization requires the next bounded packet. |
| Scratch | S23/S24 processes exited; 295 files and 39,475,910 bytes removed with formal cleanup. Stable caches, original media/CMOS and older inputs retained; [cleanup](../etc/evidence/t594-s24-cleanup.json). |

## S25 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation: M5 T594 S25, immediately after closed S24; one-session coordinator/executor roles. |
| Admission And Approval | Owner's standing automatic optimization admission/acceptance and latest desktop-icon priority; coordinator admission on 2026-12-10. Research only; no new Shared contract or product behavior is authorized by this packet. |
| Objective | Reconcile current CPU boundary checkpoint consumers and timing-selector side effects with remaining Windows icon-phase cost; decide concrete generic reductions with equivalence obligations before implementation. |
| Non-goals | No production/test/build/artifact edits, timing downgrade, guest shortcut, App special case, frame throttling, new API/state or PGO-only performance claim. Do not reopen completed RAM/RTC/CT-VGA work without new evidence. |
| Reference Baseline | Clean 894b30a83; S24 Shared c55e150b3 and sixteen-artifact release 5664dfa91. Earlier S16 sampling is historical attribution, not a fresh profile. |
| Candidate Proposal | [T594 proposal](../proposals/m5-x86-execution-latency.md), S25; [candidate ledger](../etc/evidence/t594-candidate-disposition.md). |
| Files And ABI Surface | Tracked changes limited to NXVM packet, proposal, history, evidence and evidence index. Read src/test x86-core and x86-nxvm plus actual consumers. Scratch experiments under build/t594-s25 only; no ABI changes. |
| Applicable Rules | Guide Task Reading Set; shared EXECUTION, ARCHITECTURE, CODING, DOCUMENT; NXVM architecture, source layout, roadmap, queue, source/research policy; coding/architecture governance skills. Prove sole owner, exact fault/tick semantics, no outward dependencies and explicit evidence limitations. |
| Verification | Inventory actual checkpoint and timing mutations/consumers; compare candidate/reference exact no-PGO generated work and fixed-work behavior on x64/x86 if a candidate survives static proof. Any native sampling pins executable/symbol identity, owns copied media and distinguishes sampling from latency. Documentation gate, link/diff review and clean pushed delivery. Research does not require rebuilding unchanged EXEs. |
| Expected Markers | Complete candidate disposition with retained semantics, source references, finite equivalence checks and measured-work boundaries; no unproved desktop gain. All changed documentation passes structural review and git diff --check. |
| Asset Needs | Existing approved external OB300 inputs only if native attribution is needed; copy and hash originals, never modify or commit them. Scratch owner is this session; 1 GiB cap, each experiment at most 600 seconds and 120 seconds without progress unless a recorded native phase has a bounded 330-second deadline. Hidden background jobs only; preserve caches. |
| Reporting Requirements | Initial scope, substantive findings, candidate selection/rejection and exact estimated implementation diff; final evidence records actual documentation delta, untouched production/artifacts, untested boundaries and cleanup. |
| Stop Conditions | Stop a candidate on contract ambiguity or mismatched final state/tick; investigate rather than suppress regressions. Revise packet before any production implementation. No external source import or Shared API expansion. |
| Exit Criteria | Account for the full checkpoint/timing candidate batch, select only fully designed reductions or reject with evidence; update candidate ledger and exact next receiver, archive results/hashes, stop owned jobs, clean scratch or explicitly transfer the exact selected inputs to S26, review actual diff, commit/push and coordinator-close. T594 desktop performance remains open. |
| Original Owner Request | Improve general x86 execution efficiency; current worst experience is Windows desktop icon population. Automatically continue qualified optimizations, prefer simpler mechanisms and reduced work, and preserve all products. |
| Similar-Issue Sweep | Include ordinary instructions, repeats, preview, fault/task restart, asynchronous entry and diagnostic callbacks; distinguish actual consumers and side effects rather than treating every copied state or rejected evaluator as redundant. |
