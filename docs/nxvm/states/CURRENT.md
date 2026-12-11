# M5 T594 - Shared x86 execution architecture and latency

S38 is accepted and closed at `0b5772c81`. S39 investigation is active;
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md) |
[Current release](../etc/evidence/t594-s38-handoff-reuse.md)

## S39 active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation M5 T594 S39; one-session coordinator and executor. |
| Admission And Approval | Coordinator admission 2026-12-10 under standing performance-investigation authorization and the owner's latest report of smooth but sluggish OB300 pointer travel and slow Windows program launch. S38 fully closed first. |
| Objective | Prioritize generic Windows execution throughput and program-launch bottlenecks using the released S38 baseline, following the owner's clarification that sluggish pointer travel is another machine-speed symptom. Keep input-route accounting bounded; do not turn mouse sensitivity calibration into the main task. Produce a concrete owner-local fix design supported by evidence. |
| Non-goals | No blind mouse multiplier, guest sensitivity change, App-specific CPU shortcut, new Shared API, guest clock downgrade, PGO/source-gain conflation or new test framework. This research does not change production or refresh EXEs. |
| Reference Baseline | S38 closure 0b5772c81 with all sixteen artifact hashes and both-width qualification. S35 retained desktop observer/checkpoints; original OB300 mouse evidence and current host-to-driver path. |
| Candidate Proposal | First measure current desktop checkpoint with existing observer and identical copied inputs. Trace Window motion scaling, OEM counters/IRQ and original guest driver consumption. Separate fixed total input displacement from time-to-settle; use keyboard launch as an independent program-start path. Resolve causes before choosing changes. |
| Files And ABI Surface | Read Lib/Emulator/X86 Core/X86 NXVM/App mouse and execution owners; write NXVM task evidence and, only if necessary, minimally extend existing test/app-myob300/integration/desktop_probe.py for bounded observations. No production or public ABI change. Estimated narrative 150-300 lines plus compact measured receipts; instrumentation size depends on actual observation gap and must be justified. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/UI/source policy and coding/architecture governance skills. One event route, unchanged ownership, source policy for external media, no copied third-party code. |
| Verification | Hash exact EXE/INI/card/disk/CMOS and compare S35 inputs. Private-desktop release observation with fixed visual endpoints, wall/process CPU time and original inputs unchanged. Distinguish injected events from physical Win32/RDP input. If observation code changes, verify only its actual affected behavior; research gates include docs/LF/whitespace and unchanged production/assets. |
| Expected Markers | Reproducible displacement and latency accounting or explicit bounded unresolved evidence; separate program-launch stage timings and CPU contribution; concrete smallest design/owner and preservation tests. Never infer whole-machine speed from cursor alone. |
| Asset Needs | Existing external OB300 System Card and disk, copied into owned build/t594-s39; overlays only, original INI/CMOS untouched. Scratch cap 512 MiB. Each observation max 300 seconds plus 30-second teardown; no-progress budget bounded by checkpoint and native process evidence. Hidden background jobs/private desktop only; no desktop switching. |
| Reporting Requirements | Source facts versus measured facts; gain versus timing; native input versus injected route coverage; exact input hashes, observed images/endpoints, design/diff estimate, remaining unknowns. Commit/push completed evidence and clean scratch/workspace. |
| Stop Conditions | Preserve original media and inputs. Stop an observation for original-input mutation, unexpected child exit or exceeded fixed budget. Do not treat missing hardware calibration as a reason for unbounded research; clearly label compatibility assumptions. No Shared modification within this research packet. |
| Exit Criteria | Complete bounded measurements and source-path accounting; selected or rejected designs with evidence and receiving plan; actual-change review, research gates, pushed scoped records and scratch cleanup. Production baseline and sixteen artifacts unchanged. |
| Original Owner Request | Mouse motion is smooth but feels slow/hard to drag after entering OB300 Windows, and program startup remains slow. Investigate generic execution efficiency without masking it through pointer or App-specific shortcuts. |
| Similar-Issue Sweep | Relative/absolute host motion, window scale/remainder, accumulated motion and button order, OEM counter wrap/IRQ acknowledgement, paused/running admission; desktop startup versus program launch and idle CPU versus active drawing. |
