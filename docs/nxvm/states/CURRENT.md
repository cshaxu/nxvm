# M5 T594 - Shared x86 execution architecture and latency

S54 has completed its bounded DOR readback implementation, full cached
qualification and sixteen-EXE publication; scoped delivery and coordinator
review are next. Released PC110 reaches the pen prompt in x64 41.586s and
x86 55.841s with normal pause/resume/exit.
[Delivery evidence](../etc/evidence/t594-s54-dor-readback-delivery.md).
T594 remains open. [Proposal](../proposals/m5-x86-execution-latency.md).
The owner requests closure of this S and a pause; S55 is not admitted.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S54, one-session coordinator/executor. |
| Admission And Approval | Owner explicitly requested the next batch target actual MyPC110 startup through the pen-location prompt; standing automatic S admission/acceptance and justified optimization authority. |
| Objective | Identify and reduce unnecessary work on the actual PC110 startup path, retaining the full guest startup and the same pen-location endpoint. |
| Non-goals | No DIR surrogate, guest firmware bypass, media/configuration changes, weaker CPU timing, skipped device/input/debug boundaries, new persistent state mirror or PGO-only explanation. No unrelated App changes. |
| Reference Baseline | Clean pushed 895e5086c, S53 source 9211a8800 and sixteen qualified EXEs. Released PC110 x64 65.397s/x86 85.621s are single observations. S51 sampled startup and S52 fixed-work evidence supply leads, not current exclusive timings. |
| Candidate Proposal | Retain the proved DOR readback improvement through one immutable Board configuration flag. Existing Board latch/read/write/reset remains the sole owner; PC110 declares its SMC hardware capability, legacy boards retain write-only defaults. Enhanced-command protocol is an independent follow-up, not silently accepted or bypassed here. |
| Files And ABI Surface | X86-NXVM Board controller_interface.h appends lib_bool dor_readable; fdc.c reuses its existing route/latch. PC110 pc110_plan.c opts in; My5160 positional initializer appends explicit false. Existing Board FDC and App construction tests plus manifests prove both variants. Source/test estimate +35-65/-2-8. No CPU, Lib or Emulator production change. Shared receiver includes all eight App products and sixteen EXEs; docs/research under docs/nxvm and build/t594-s54. Owner standing approval covers necessary X86-NXVM changes. |
| Applicable Rules | NXVM guide, CONTRIBUTING, shared EXECUTION/ARCHITECTURE/CODING/DOCUMENT, NXVM architecture/layout/roadmap/source policy and architecture/coding governance skills. CPU owns timing, Core owns guest clock, Board owns device state. |
| Verification | Existing Board tests prove opted-in DOR read/write/reset behavior and unchanged legacy read routing; actual PC110 construction selects the capability. No-PGO research preserves the pen endpoint and explains fewer guest waits; whole-boot instruction/tick totals intentionally differ because register behavior is corrected, not CPU timing weakened. Cached complete dual-width tests, sixteen EXEs, artifact/input/profile hashes and native released PC110 receiving are required before delivery. |
| Expected Markers | Actual pen prompt 640x475 CRC 68a22286, normal pause/resume/exit and original input hashes; DOR reads return the same existing latch without mutation or an IRQ side effect, while legacy endpoints retain their behavior. Count reductions distinguished from elapsed-time effects and instrumented observations from release measurements. |
| Asset Needs | Existing external PC110 media copied into owned scratch and existing embedded firmware EXEs; original INI/CMOS/media hashes preserved. No external source/ROM import. |
| Reporting Requirements | Concrete bottleneck and rejected hypotheses, exact candidate design/diff and ownership proof, actual test/performance observations and limits; scoped pushed complete P and independent coordinator review. |
| Stop Conditions | Hidden background jobs owned by S54; scratch build/t594-s54, native runs 300s/340s outer, compile 1800s, disposable output 1GiB and bounded traces. Poll same live PID; investigate no progress, no automatic restart. Retain stable Ninja/ccache/PGO; archive results before preview-first cleanup. |
| Exit Criteria | Evidence changes the next implementation decision, with verified candidate or evidence-based rejection, no vague deferred scan. If integrated, all full publication gates pass. Reviewed/pushed delivery, final clean workspace and owned scratch cleanup. Overall latency goal remains active unless actually solved. |
| Original Owner Request | After the current batch, solve MyPC110 time from startup to the user pen-location prompt; improve underlying simulator efficiency rather than an incidental UI symptom. |
| Similar-Issue Sweep | Review the selected redundant-work class across CPU profiles, memory/cache routes and Board consumers; preserve side-effecting reads, invalidations, exception restart and partial budgets. Record dispositions and reuse existing regressions. |
