# M5 T594 - Shared x86 execution architecture and latency

S63 closed at d96d6197a. S64 active under the [proposal](../proposals/m5-x86-execution-latency.md).

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation NXVM M5 T594 S64, single-session coordinator and executor. |
| Admission And Approval | Standing owner approval for shared execution simplification and PC110 performance at S63 closure. No exceptions. |
| Objective | Compare the three source revisions at fixed guest work before PGO and test direct first opcode consumption. |
| Non-goals | No changes to production, ABI, releases, guest time, fetch count on the bus, debugger semantics or ROM. |
| Reference Baseline | Clean d96d6197a, S59 5c925e5c2 and S61 b7a6d90be. |
| Candidate Proposal | Use only an already supplied first opcode. Keep prefix continuations, invalidation, wrap and exceptions with the normal reader. |
| Files And ABI Surface | Disposable CPU objects and workload in build/t594-s64, NXVM evidence and task records. No installed changes. |
| Applicable Rules | Guide, CONTRIBUTING, execution, coding, architecture, documentation, roadmap, queue, layout and source policy. Preserve singular execution and routing. |
| Verification | Both cached graph toolchains without PGO, nine fixed guest cases per binary, elapsed and CPU time, differential counts and existing CPU checks. Documentation, LF, diff checks. |
| Expected Markers | Matching output, ticks, executed counts, stop and EDX. Identify actual shortcuts and preserve exception boundaries. |
| Asset Needs | Existing sources and archives for fixed work. Also receive on x64 isolated PC110 copies of INI, CMOS and two overlay disks to separate work volume and per-round cost in actual startup. |
| Reporting Requirements | Actual diff, phase limits, experiment outcome, next production decision and remote verification. |
| Stop Conditions | Own build/t594-s64 only, 512 MiB, 300 seconds per compile or test. Stop on mismatch, investigate before selection. |
| Exit Criteria | Verified decision on first-byte work and comparative cost, record limitations, clean scratch, review and push. |
| Original Owner Request | Optimize x86 simulation and PC110 boot through direct paths and less duplicated work. Investigate regressions. |
| Similar-Issue Sweep | Prefix limits, initial prefetch, invalidation, V30, 8080 mode, preview, watchpoint, retirement and fault consumers. |
