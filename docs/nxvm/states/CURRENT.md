# M5 T594 - Shared x86 execution architecture and latency

S44 implementation is qualified and published; coordinator acceptance follows
the complete pushed delivery. T594 remains open; S45 is planned for MyPC110
boot-to-pen-calibration latency per owner direction.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S44; one session switches between coordinator and executor roles. |
| Admission And Approval | Owner's standing automatic admission, implementation, acceptance and closure authorization, retained at 74b4f0b62. Scope includes the researched CPU simplification and all affected artifact consumers; no new public contract. |
| Objective | Implement S43's four redundant entry-clear removals, preserve instruction-local producers, and qualify the real receiving build before publication. Resolve material receiving regressions with evidence, not diagnostic padding. |
| Non-goals | No mouse gain adjustment, guest timing change, architectural checkpoint removal, new state/API/runner, production padding, arbitrary alignment tuning, Lib/Emulator change or unrelated cleanup. |
| Reference Baseline | Clean pushed 74b4f0b62; S42 production/publications and S43 exact patch, source hashes, six-subject inventory, 132 fixture executions and layout controls. Read t594-s43-scratch-lifetime.md/json; S31 owns the reusable no-PGO actual-product comparison method. |
| Candidate Proposal | T594 proposal and S43 selected design. This receives only its four-field batch; whole-task Windows performance remains open. |
| Files And ABI Surface | Shared: src/x86-core/cpu/cpu_instructions.c, existing test/x86-core ALU/CMPS/SCAS cases and two manifests. NXVM: task evidence and twelve PC EXEs; MyNES: two EXEs; MyRaidenII: two EXEs. All eight consumers are nxvm, my5160, my5170, mydeskpro386, mypc110, myob300, mynes, myraidenii. Expected source -4, existing tests about +8, four content hashes in two manifests; no ABI/layout change. One target per pushed P. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT; NXVM design ARCHITECTURE/CODING/UI and source-policy. Preserve faults, REP, timing, observations, input ownership and single execution path. Skills supplement these authorities. |
| Verification | Before release compare baseline/candidate real MyOB300 builds with both profiled units compiled without PGO, stable Ninja recipes and identical copied media. Record Windows desktop checkpoint, CPU/wall/cycle observations and pause/resume/exit; investigate material regression. Strengthen existing scratch contamination cases, run both-width focused tests, cached complete unit/integration suites, manifests/dependencies/docs/LF/diff gates. Train source-matched release PGO separately; publish and verify sixteen EXEs by PE width/version/hash. |
| Expected Markers | Same guest outputs/checkpoints and unchanged timing contracts; both-width registered suites pass with no silently skipped failures; sixteen artifacts match final publication receipts; owner-input hashes unchanged. No universal speedup claim from a single pair. |
| Asset Needs | Existing owner-provided MyOB300 System Card, disk and CMOS via current integration declarations, copied only into build/t594-s44 observer directories. Never modify masters, user INI/CMOS, ROMs or snapshots. |
| Reporting Requirements | Report confirmed source/test diff, receiving results including unfavorable observations, complete qualification, publication identities, actual review, pushed commits and limitations. |
| Stop Conditions | Stop publication on semantic/tick or repeatable material receiving regression; diagnose rather than discard or hide it. No public interface or unrelated component expansion. Long jobs run hidden; individual tool compilation 300 seconds, desktop observer 300 seconds, suites use existing budgets; inspect progress after each stage. |
| Exit Criteria | Exact selected source and necessary existing tests integrated; required cached qualification and sixteen verified publications complete; actual diff reviewed, evidence archived, native jobs exited, owned scratch cleaned, scoped P commits immediately pushed and final workspace clean. Automatic coordinator acceptance then closes S44, not T594. |
| Original Owner Request | Improve generic x86-core/x86-nxvm execution and Windows usability, admit justified reductions and investigate adverse results. Do not substitute an OB300-specific mouse multiplier. |
| Similar-Issue Sweep | Reconfirm all six S43 scratch subjects and every narrowed-write/timing/observation consumer. Retain local CMPS/SCAS initialization, undefined-mask and opcode clearing, restart snapshots and all profile differences. Any new out-of-scope defect is recorded with its owner rather than patched into this batch. |
