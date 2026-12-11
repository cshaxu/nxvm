# M5 T594 - Shared x86 execution architecture and latency

S44 is closed at `f6ee76add`. S45 research is delivered for coordinator review; no production repair is
published. Its selected implementation receiver is S46. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S45; one session switches coordinator/executor roles. |
| Admission And Approval | Owner explicitly redirects after S44 to MyPC110 start-to-pen-location waiting latency; standing automatic S admission/acceptance remains applicable. Baseline is pushed f6ee76add with a clean workspace. |
| Objective | Establish the actual published MyPC110 start-to-pen-calibration waiting checkpoint and phase costs, attribute the dominant avoidable execution work, and select one cohesive evidence-backed repair rather than scattered micro-optimizations. |
| Non-goals | No DIR substitute, firmware bypass, synthetic confirmation of calibration, mouse gain, guest-clock or timing-accuracy reduction, alternate executor, Lib/Emulator modification, unrelated cleanup or further MyOB300 work. No permanent production edit before its exact owner/design/diff is reviewed and admitted. |
| Reference Baseline | S44 source 27ec01b84 and sixteen publications in f32a310a1; closure f6ee76add. Both widths passed 716 unit and 48 integration cases. Current MyPC110 INI and both CMOS seeds are owner inputs, not disposable defaults. |
| Candidate Proposal | T594 S45 planned row and the execution-architecture ledger; scope is the complete finite PC110 cold-start path to the genuine pen-location waiting screen. Existing partial firmware handoff markers are diagnostic leads only. |
| Files And ABI Surface | Initial research: NXVM CURRENT/proposal and evidence; disposable build/t594-s45 observers adapted from the existing real-process desktop observer and PC110 firmware harness. Read app-mypc110 and existing x86-core/x86-nxvm execution/board paths. No public API, production, permanent test or artifact change in this research phase. Any selected implementation receives an exact file/diff packet before editing. |
| Applicable Rules | NXVM guide and Task Reading Set; CONTRIBUTING; shared EXECUTION, ARCHITECTURE, CODING, DOCUMENT; NXVM architecture/layout/UI and source-policy. Single guest executor/timeline, unchanged hardware behavior and inward component ownership. |
| Verification | Inspect the real release process with copied current inputs on a private desktop. Identify and visually verify POST/system/pen-location checkpoints, recording wall/CPU/cycle time and normal pause/resume/exit. Use bounded existing sampling/observation to attribute costs; distinguish instrumentation overhead. Source-level candidate comparisons disable PGO and preserve guest work/outcomes; release PGO is separate. Reuse S44 qualification only after unchanged source/artifact hashes are verified, never claim a new full run. |
| Expected Markers | Actual calibration-wait image and corresponding process state, not a retirement or time ceiling. Account for the complete observed start-to-checkpoint interval. Each proposed removable cost has a concrete owner, frequency/cost evidence and semantic preservation argument. |
| Asset Needs | Current embedded firmware plus owner master/slave PersonaWare disks referenced by assets/mypc110/mypc110.ini, and both adjacent CMOS files. Copy into task-owned directories; preserve master hashes and never commit media or firmware. Default DSTN first; TFT is a separate variant only when relevant to a proven mechanism. |
| Reporting Requirements | Report actual checkpoint, phase timing, dominant paths and limits; give one concrete repair design with affected files, expected diff and required regressions. If no justified repair emerges, state that explicitly instead of inventing one or claiming the performance goal complete. |
| Stop Conditions | Hidden/background native jobs only. Initial real-process observation bound 300 seconds, compilation 300 seconds; a limit is containment, not success. Inspect live process/progress before extending or stopping; no silent restart. Stop production expansion for missing ownership/semantic proof, not merely absence of a hardware timing manual. |
| Exit Criteria | Complete checkpoint/phase evidence, bounded attribution and explicit disposition of the observed dominant cost; a concrete implementation receiver or evidence-backed no-repair conclusion. Verify unchanged sources/publications/owner inputs, applicable docs/LF/diff gates; archive evidence, stop owned jobs, safely clean scratch, commit/push complete research delivery and coordinator review. T594 remains open until its actual goal is met or owner closes it. |
| Original Owner Request | After this batch, solve MyPC110 elapsed time from start until the pen-location prompt waits for the user. Do not continue treating tiny MyOB300 source reductions as the main performance outcome. |
| Similar-Issue Sweep | Distinguish fixed guest waits from excess host execution cost, initialization from repeated polling, real boot work from observation overhead, and PC110 wiring from shared mechanisms. Any proposed shared fix checks other live callers; no product-name special case or second state owner. |

## S45 delivered evidence

[Research/design](../etc/evidence/t594-s45-pc110-design.md) and its JSON retain
the real no-PGO pair, exact patch, original observer/build sources, fixed-work
proof and focused regression results. Candidate production diff is +29/-16,
not a committed source change. Eight focused executions pass; no full-suite
rerun is claimed. Both real processes preserve inputs and pass lifecycle checks.
[Cleanup](../etc/evidence/t594-s45-cleanup.json) removes 819 owned files,
89,914,992 bytes after process exit; stable caches and unrelated tasks remain.
