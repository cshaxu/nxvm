# M5 T594 - Shared x86 execution architecture and latency

S42 is accepted and closed. S43 researches instruction scratch lifetime;
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S43. One session performs coordinator and executor roles sequentially. |
| Admission And Approval | Owner's standing authorization for automatic subsequent optimization S admission and acceptance, retained at 608a2e825; this research does not authorize unqualified production publication. |
| Objective | Resolve whether per-instruction scratch initialization performs avoidable work; freeze six subjects: bit, opr1, opr2, result, udf and opcode bytes. Trace definitions, consumers, exception/REP/preview lifetime and external observation before selecting a minimal design. |
| Non-goals | No removal of architectural checkpoints; no mouse multiplier, new executor, lazy-validity state, timing downgrade, API change, production/test-corpus or artifact mutation. No universal opcode correctness or Windows speedup claim. |
| Reference Baseline | Clean pushed 608a2e825, including S42 CPU b36fcfc1b. Sixteen qualified EXEs and owner inputs remain unchanged. S25 checkpoint and S39 Windows research are prior constraints. |
| Candidate Proposal | T594 proposal; this bounded batch refines the S1 execution architecture ledger's CPU instruction-work domain, not the whole-task completion standard. |
| Files And ABI Surface | NXVM documentation/evidence only. Read Shared x86-core CPU, timing and its tests; isolated experiments under build/t594-s43. No ABI or other product change. Expected production/test diff 0/0; evidence and packet approximately 100-180 prose lines plus bounded machine-readable receipts. |
| Applicable Rules | NXVM guide; CONTRIBUTING; shared EXECUTION, ARCHITECTURE, CODING, DOCUMENT; NXVM design ARCHITECTURE and CODING; source-policy. Preserve single execution owner, Lib vocabulary, faults, timing, observation and input ownership. No external code import. |
| Verification | Inventory all six subjects and consumer files with source hashes; inspect actual reads/writes and alias consumers, not counts alone. At most two scratch designs; if selected, matched no-PGO dual-width existing-fixture comparisons and state/tick checks, with a precise implementation receiver. Run documentation, LF and diff gates and review actual diff. |
| Expected Markers | Every frozen subject has retain/select disposition with reason; selected designs have exact source patch, required regressions and measured or structurally proven work reduction. Tests and samples are not exhaustive ISA proof. |
| Asset Needs | None. Do not access or change guest media, INI, CMOS or publications. |
| Reporting Requirements | Report concrete findings, exact selected/rejected work, production/test diff, verification limits and pushed research commit. Distinguish fewer stores from measured whole-machine improvement. |
| Stop Conditions | Stop a candidate on changed architectural/exception/timing outcome or unexplained repeatable regression; investigate rather than silently discard. Any needed public contract or expanded production scope requires a new bounded packet. Scratch budget 1 GiB, individual compile/test 300 seconds, progress review each completed experiment. |
| Exit Criteria | Resolve all six subjects into evidenced retained behavior or an implementation-ready design; archive bounded receipts and hashes, verify owned processes exited and remove scratch; complete-P commit/push followed by actual coordinator review and closure. No artifact refresh for documentation-only research. |
| Original Owner Request | Improve generic x86 execution efficiency and Windows usability; meaningful complexity/work reductions should enter, without OB300-only sensitivity workarounds or premature performance claims. |
| Similar-Issue Sweep | Search cpu_instructions, cpu, timing and all x86-core source/test consumers of the six scratch fields, including memory-copy/address aliases, macros, REP and preview. Exclude architectural oldcpu/task checkpoints because S25 already establishes their separate restart responsibility. |

S43 research is complete for coordinator review: four-field design selected,
132 fixture and 124 fixed-work executions passed, with the unpadded synthetic
regression and its layout diagnosis retained. No production or artifact change.
[Research](../etc/evidence/t594-s43-scratch-lifetime.md) and
[cleanup](../etc/evidence/t594-s43-cleanup.json) record the proof and limits.
