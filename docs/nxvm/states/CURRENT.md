# M5 T594 S55 — Script and tooling migration

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of open T594, after accepted S54; single-session coordinator and executor. |
| Admission And Approval | Owner directed S55 script cleanup and migration and resumed work on 2026-12-11; priority overrides the previously planned handshake S55, which remains future work. |
| Objective | Audit tracked scripts and callers, remove confirmed unused entries and migrate other non-CMD/CMake/JS scripts to CMD, then CMake, then JS as required; preserve behavior and independent builds. |
| Non-goals | No product source or protected media changes; no new publication transaction or recovery, unverified removal, sibling-workspace dependency, or implicit download during ordinary builds. |
| Reference Baseline | cb1d0d4b6; clean worktree; win16style T41 S1–S2 at 4b879c08 is read-only reference. |
| Candidate Proposal | Owner-directed tooling migration including bounded process supervision; owner explicitly directs existing direct-copy publication and excludes new transaction or recovery machinery. |
| Files And ABI Surface | Declared targets: Shared owns repository build/publication/cleanup, shared tool helpers, root governance and component build helpers; NXVM owns PC-family gates, CPU timing tools, MyOB300 observer and task evidence; MyNES owns standalone/performance tooling and its native measurement fixture; MyRaidenII owns inventory/startup tooling. The cross-target mechanism is replacement of script runtimes and duplicate publication paths, consumed by all eight products. Product native code and ABI remain unchanged. |
| Applicable Rules | Execution, architecture, coding, documentation, NXVM architecture, source layout and source policy; preserve input ownership, script contracts, source provenance and single implementation. |
| Verification | Shared: cleanup/configuration/publication contracts, supervisor tree cases, PGO comparison; NXVM: static gates, CPU catalog/ledger comparisons and native MyOB300 observation; MyNES: standalone matrix and paired performance evidence; MyRaidenII: 18 inventory cases and three startup modes. All targets: script/caller inventory, complete dual-width repository units/integration, governance, sixteen artifact hashes and actual-diff review. |
| Expected Markers | Every non-CMD/CMake/JS script has a verified disposition; remaining JS rationale and callers are recorded; direct-copy publication retains its existing behavior. |
| Asset Needs | Stable build caches, verified headless-run v2.0.0 in ignored tool cache or verified offline copy; bounded owned scratch under build/t594-s55, 4 GiB, 2 hours and 10-minute no-progress budget; preserve owner inputs. |
| Reporting Requirements | Full disposition table, before/after callers and tests, failures and unrun checks, exact released artifact hashes, cleanup and actual remote review. |
| Stop Conditions | Unresolved concurrent ownership, unverified third-party provenance, unsupported equivalence, destructive publication or required regression failure. |
| Exit Criteria | Approved scope implemented and verified, target-scoped commits pushed, owned scratch removed and S55 accepted; T594 remains open. |
| Original Owner Request | Clear and migrate non-CMD/CMake/JS scripts, prefer delete then CMD then CMake then JS; full build/test/release tooling migration and verification. |
| Similar-Issue Sweep | Inspect all tracked scripts, CI, CMake callers and duplicate/retired paths; classify native tools separately from native product code and system-behavior fixtures. |

## Retained T594 progress

S54 is coordinator-accepted and closed; owner directed S55 tooling work while T594 remains open.

| Progress | Retained baseline |
| --- | --- |
| Accepted delivery | S54 source ff08c2611; complete NXVM delivery 279cc5c33, with MyNES f6339d267 and MyRaidenII a30fc02a8 receiver commits. |
| Change | Documented Board DOR readback capability, enabled by PC110; legacy routing and CPU timing retained. Production +9/-2, tests +12/-0. |
| Qualification | Cached x64/x86 builds; 716 unit and 48 integration cases per width pass (1,528 total, zero skips). One initial test-only assertion corrected and selectively rerun; retained evidence is explicit. |
| Publication | Sixteen verified Release EXEs: six PC Apps 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007. Original inputs and existing PGO profiles unchanged. |
| Native receiving | Released PC110 reaches pen prompt CRC 68a22286 in x64 41.586s / x86 55.841s, then pauses/resumes/exits normally. Single observations, not manual RDP or completed pen calibration. |
| Cleanup | S54's 783 owned temporary files removed after exit/archive/preview; stable caches and unrelated pre-existing directories preserved. Delivery hashes and clean pushed workspace verified. |
| Next planned work | Enhanced SMC command handshake, not admitted; its former proposed S55 identifier was superseded by this S. Thirteen command-ready timeout loops remain; overall startup latency is not declared solved. |

[Delivery and limits](../etc/evidence/t594-s54-dor-readback-delivery.md).
[Proposal](../proposals/m5-x86-execution-latency.md).

## S55 execution evidence

[Tooling migration and dispositions](../etc/evidence/t594-s55-tooling-migration.md)
records verified migrations, native observation fixtures, regression runs,
publication digest checks, and the remaining final acceptance work.
[Initial script and caller index](../etc/evidence/t594-s55-script-inventory.tsv)
records the tracked baseline before disposition.
[Complete dispositions](../etc/evidence/t594-s55-script-dispositions.tsv)
records old/current entries, reasons, callers and verification.

Delivery allocation is Shared P1, MyNES P2, MyRaidenII P3 and NXVM P4,
followed by a separate NXVM coordinator acceptance P after actual-change
review. These are the target-scoped parts of one qualified cross-target
delivery, not separately admitted subtasks. T594 remains open.
