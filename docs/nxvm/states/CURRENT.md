# M5 T594 - Shared x86 execution architecture and latency

S37 is accepted and closed at `ce7b60717`. S38 implementation is active;
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md) |
[Research](../etc/evidence/t594-s37-instruction-handoff-research.md)

## S38 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S38; one-session coordinator and executor. |
| Admission And Approval | Coordinator admission 2026-12-10 under standing owner authorization to integrate useful generic performance reductions and automatically qualify subsequent S tasks. Receive the two S37 reviewed designs only. |
| Objective | Remove over-general common-width Debug-value copies and repeated retirement timing captures while preserving all guest-visible behavior and diagnostic facts. |
| Non-goals | No ISA/timing downgrade, App special case, new API/state/cache, checkpoint removal, timing-selector opcode bypass or new test framework. |
| Reference Baseline | S37 acceptance ce7b60717, S36 production/release hashes, S37 exact patches and no-PGO screens. |
| Candidate Proposal | CPU record helper uses constant 1/2/4-byte copies and retains its original fallback. Machine private retirement helper receives existing formula_inputs; instruction entry retains its separate capture. |
| Files And ABI Surface | Shared src/x86-core/cpu/cpu_instructions.c and machine/retirement_observation_interface.c, production manifest; NXVM task evidence; receiving assets for NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII. Expected production +15/-8, net +7. No public ABI or test-source change expected. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/source policy and coding/architecture governance skills. One owner, inward dependencies, Lib Types, no duplicate memory or timing route. |
| Verification | Verify actual diff equals screened designs, source manifest and dependency gates. Reuse existing Debug/address/context, retirement/timing/V30 fixtures and full cached x64/x86 builds, unit and integration registrations. Refresh affected PGO counters separately from S37 no-PGO comparison. Validate all sixteen deployed EXE identities, PE widths, versions and publication hashes; preserve owner inputs. |
| Expected Markers | All registered tests pass without skipped required cases; unchanged guest semantics in receiving tests. Sixteen products reflect final source. No desktop-speedup claim without a new desktop measurement. |
| Asset Needs | Stable build/.ninja/gcc-x64-release and gcc-x86-release with build/.ccache. Owned temporary build/t594-s38, cap 512 MiB. Build stages 600 seconds, aggregate suite 1200 seconds, publisher 1800 seconds; no-progress observation 120 seconds with native process checks, not automatic restart. Hidden background work only. |
| Reporting Requirements | Actual production/test/doc diff; selected and retained paths; no-PGO evidence separate from release PGO; test names/counts/failures/skips; artifacts and owner-input hashes; remaining unverified desktop boundaries. Scoped commits immediately pushed, clean final workspace. |
| Stop Conditions | Investigate changed guest states/ticks, lost Debug values, repeatable regression, profile mismatch or failed qualification. Preserve existing inputs and unrelated changes; do not invent compatibility paths. |
| Exit Criteria | Actual-change coordinator review, both-width full qualification, sixteen verified deployed artifacts, manifests/docs/LF gates, scoped pushed commits and cleaned task scratch/workspace. Standing automatic acceptance applies only after these facts are established. |
| Original Owner Request | Improve generic instruction execution through sound architecture and reduced computation, not DIR-only tuning or PGO-masked claims; integrate useful screened reductions. |
| Similar-Issue Sweep | All recorded widths including descriptor and segment fragments; access capacity/watchpoints; observer off/on, entry versus retirement phases, REP, physical eligibility and NEC observation. Preserve timing evaluator state retirement and full exception checkpoint. |
