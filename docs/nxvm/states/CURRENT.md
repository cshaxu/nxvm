# M5 T594 - Shared x86 execution architecture and latency

S58 is closed at 2280b4f23. The owner explicitly resumes PC110 startup
optimization; S59 is admitted. No other NXVM S is active.
[Proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S59; one-session coordinator/executor. |
| Admission And Approval | Owner requested a new S continuing PC110 startup optimization. Standing authorization covers necessary X86-NXVM changes and automatic S delivery/acceptance. |
| Objective | Remove avoidable PC110 startup command-ready waits by correcting the documented enhanced FDC handshake, retaining the real pen-location endpoint. |
| Non-goals | No firmware interception, ignored commands, reduced BIOS wait budgets, CPU timing downgrade, unrelated optimization, new thread or second controller/parser. No full SMC/FIFO/media qualification claim. |
| Reference Baseline | Clean 2280b4f23; S58 accepted, PC110 release 5434d0882. S54 provides the initial 12h/14h command-ready trace and DOR fix. Recheck current source and actual release before performance claims. |
| Candidate Proposal | Research the full captured configuration-command batch against the SMC manual, define model selection and reset/result ownership at the existing chip, then implement the bounded proven behavior and actual PC110 binding. Intel defaults remain unchanged. |
| Files And ABI Surface | X86-NXVM FDC chip/interface, Board config/construction and matching existing tests/manifests; App-PC110 plan and wiring test. [Reviewed model contract and estimate](../etc/evidence/t594-s59-fdc-design.md): explicit chip model at existing constructor, two chip-owned registers, existing Intel default. Production +70-110/-10-20 and tests +70-110/-0-10 estimated. No Lib/Emulator/X86 Core changes. Shared receiving includes NXVM, My5160, My5170, MyDeskPro386, MyPC110, MyOB300, MyNES and MyRaidenII (sixteen EXEs). |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared execution/architecture/coding/document rules, NXVM architecture/layout/roadmap/source policy; architecture and coding governance skills. Chip owns command/register state, Board wires selected capabilities, App declares hardware. |
| Verification | Reuse existing FDC fixtures for command byte/phase/result/reset/legacy rejection; actual App wiring; existing complete cached dual-width unit/integration qualification and sixteen Release publications if source changes. Native deployed PC110 baseline/candidate same pen frame and lifecycle; source-level performance excludes PGO and release receiving is separate. |
| Expected Markers | Captured command parameter handoff no longer falls into invalid-result waits; documented result/reset behavior, old Intel grammar retained; actual pen endpoint CRC 68a22286 at 640x475, normal pause/resume/exit and original input hashes. |
| Asset Needs | Existing owner external SMC manual and PC110 firmware/media only. Copied test media under owned scratch, no source/ROM/media import; preserve INI/CMOS and masters. |
| Reporting Requirements | Initial mechanism/design/diff estimate, actual implementation counts and retained owners, exact tests and observations, unresolved capabilities, complete scoped pushed delivery followed by coordinator actual-diff review. |
| Stop Conditions | Owned scratch build/t594-s59, at most 1GiB, bounded trace; native runs 300s/340s outer, builds 1800s, suites 2400s. Hidden background supervision; poll same PID, investigate no progress, no arbitrary restarts. Preserve stable .ninja/.ccache/.tools/PGO; archive before preview cleanup. |
| Exit Criteria | Bounded command contract and all captured members accounted for; selected correction implemented or evidence-based rejection, no fake success. Required cached builds/tests/publication pass, actual receiving recorded, complete P pushes and independent closure review, clean workspace and owned scratch cleanup. T594 performance goal not automatically closed. |
| Original Owner Request | Admit a new S and continue performance optimization, still targeting PC110 startup speed. |
| Similar-Issue Sweep | Inspect all FDC command grammar/length/result/reset paths and Board callers; enumerate captured enhanced command forms as fixed, unchanged legacy, or explicit deferred capabilities. Preserve data-transfer/IRQ/DMA owners; no speculative per-App workaround. |
