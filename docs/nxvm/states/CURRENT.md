# M5 T594 - Shared x86 execution architecture and latency

S45 is closed at 2c0aef9ac. S46 is delivered for coordinator review after integration, qualification and
publication of its selected CPU event-timing optimization. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S46; one session switches coordinator/executor roles. S45 P2 is 2c0aef9ac, with no intervening S. |
| Admission And Approval | Owner's MyPC110 boot-to-pen-location objective and standing automatic optimization admission/acceptance; selected S45 evidence supports this cohesive shared CPU change. Existing authority covers X86 Core; all eight product publications are declared below. |
| Objective | Integrate lazy isolation of retired 486SX instruction access timing at actual asynchronous entry, reducing quiet-boundary copying while retaining exact execution, event ordering and timing. |
| Non-goals | No guest polling skip, firmware patch, clock/timing downgrade, architectural checkpoint removal, alternate executor, Lib/Emulator changes, product special case, unrelated optimization or new test framework. |
| Reference Baseline | Clean pushed 2c0aef9ac; S44 production/publication and S45 no-PGO real pair plus exact prototype. Read t594-s45-pc110-design.md and paired receipt. |
| Candidate Proposal | T594 S46 consumes the complete S45 quiet/eventful retirement scope: quiet IF/shadow, IRQ, NMI, SMI, debug, HALT, special cycle, fault and stop outcomes; historical scheduler candidates remain outside this batch. |
| Files And ABI Surface | src/x86-core/cpu/cpu_instructions.c, necessary assertions in existing test/x86-core CPU fixtures and two manifests. No public ABI or persistent state. Expected source +25 to +40/-15 to -25; existing tests +20 to +60/-0 to -10. NXVM task records and sixteen EXEs across NXVM/MyNES/MyRaidenII targets. |
| Applicable Rules | NXVM guide; CONTRIBUTING; shared EXECUTION, CODING, ARCHITECTURE, DOCUMENT; NXVM architecture/layout/UI and source policy; coding/architecture governance skills. One event admission path and one access owner, inward dependency, Types vocabulary, LF and scoped P commits. |
| Verification | Reuse original Ninja/ccache x64/x86 Release graphs. Focused existing CPU tests first, then full cached builds, all repository unit and external integration tests both widths. Publish/verify all sixteen EXEs, current identities/PE widths/hash and unchanged owner inputs. Actual PC110 endpoint receiving on both widths uses copied inputs, private desktop, pause/resume/exit. S45 is the no-PGO comparison; release PGO receiving is separate and not a direct speedup comparison. |
| Expected Markers | Event order, single quiet IRQ query, retired access preservation and failure cleanup; existing timing/bus/debug/SMM/HALT and legacy profile outcomes. Real pen-location CRC 68a22286, full client 640x475, no synthesized calibration. No skipped/failed required tests. |
| Asset Needs | All eight products' current authorized external inputs; MyPC110 current DSTN/TFT CMOS and PersonaWare master/slave copies. Preserve every owner INI/CMOS/media/snapshot. Six PC versions 0.5.0594, MyNES 0.0.0044, MyRaidenII 0.0.0007; MyPC110 retains unversioned filenames. |
| Reporting Requirements | Report actual source/test diff and live retained scopes, full test/build/artifact results, no-PGO versus release evidence, same-issue sweep and unresolved boundaries. Each P has one actual target and is immediately pushed. |
| Stop Conditions | Hidden background native jobs only; observe same process to completion. build/t594-s46 owns scripts/logs/copies; compilation 300 seconds per step, real endpoint 300 seconds per width, full-suite budgets from existing registration. Budget is containment, not success. Investigate event/timing differences before accepting a fast path. |
| Exit Criteria | Actual-diff and rule review, required dual-width tests and sixteen deployed verified artifacts, owner input identity proof, evidence archive, owned-process exit and preview-first scratch cleanup, pushed scoped delivery and coordinator closure P, clean workspace. T594 remains open. |
| Original Owner Request | Improve MyPC110 from startup to the pen-location waiting prompt after finishing the previous batch; pursue general reductions in execution work, not further scattered OB300 changes. |
| Similar-Issue Sweep | Inspect both ExecInt callers and every _e_begin_access/_e_end_access scope. Preserve nested exception/entry isolation, architectural oldcpu checkpoint, instruction reset, HALT fresh queries and special-cycle accounting; remove only unconditional quiet retirement copying. |

## S46 delivery

[Evidence](../etc/evidence/t594-s46-event-access.md): each width passes all
716 unit and 48 integration cases; sixteen deployed EXEs pass identity, width
and hash verification. Eleven owner INI/CMOS inputs are unchanged. Real released
PC110 reaches the pen-location prompt in 75.168 seconds x64 and 98.920 seconds
x86, with pause/resume/exit and unchanged input checks. These PGO receiving
times are distinct from S45's no-PGO source comparison. Source/test C/H diff is
+68/-17 (net +51), of which production is net +13. No public API or persistent
state added. Owned scratch is cleaned; stable caches retained. T594 remains open.
