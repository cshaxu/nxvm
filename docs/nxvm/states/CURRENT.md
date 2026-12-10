# M5 T594 - Shared x86 execution architecture and latency

S12 is closed at release 619e9fa17 and governance 3937d8d53. T594 remains open.
[Proposal](../proposals/m5-x86-execution-latency.md) ·
[Task history](../history/M5-T594-x86-execution-latency.md)

## S13 - Eliminate unnecessary RTC alarm searches

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation, NXVM M5 T594 S13. |
| Admission And Approval | Owner on 2026-12-10 authorized automatic review, closure and continuation of optimization subtasks. Standing authorization covers necessary X86 NXVM changes. Targets: Shared for RTC source/tests/manifests; NXVM, MyNES and MyRaidenII for their receiving artifacts. No timing or source-policy exception. |
| Objective | Reduce repeated alarm-search work under unchanged guest state; address the observed Windows desktop 24:00:00 alarm and skip searches dominated by an earlier RTC deadline. |
| Non-goals | No clock-rate change, guest-register correction, App special case, new cache/state/API, Lib/Emulator/Core change or physical mouse claim. |
| Reference Baseline | Published S12 619e9fa17, closure 3937d8d53; fixed-work comparisons without PGO, released Windows receiving separately. |
| Candidate Proposal | S13 RTC row; S12 Windows evidence and exact-published-code register sampling. |
| Files And ABI Surface | src/x86-nxvm/chips/rtc146818/rtc.c; existing RTC calendar test; two X86 NXVM manifests, product release assets and NXVM task records. No ABI change. Expected production +30/-0, existing test +60 to 100/-0. |
| Applicable Rules | Single RTC calendar/alarm owner; existing Lib Types; preserve abnormal-current-time fallback and pure observation; same stable Ninja/ccache trees; one target per P; no protected media changes. |
| Verification | Current versus candidate dual-width no-PGO deadline differential, format/wildcard and malformed-time coverage; existing chip tests and actual alarm flags; full cached dual-width unit/integration qualification, sixteen published PE/version/hash identities; actual Windows checkpoints with isolated media copies. Reuse unchanged Core PGO counters only after identity review. |
| Expected Markers | Matching statuses and exact deadlines, preserved AF/PF/UF semantics and no query mutation; full suites green; sixteen coherent EXEs; Windows checkpoint and diagnostic report. |
| Asset Needs | Existing approved external card/disk/CMOS inputs, owned disposable copies only. Scratch build/t594-s13, stable .ninja/.ccache. Native probe maximum 330 seconds, short proof 60 seconds, aggregate budgets per existing qualification. |
| Reporting Requirements | Initial plan/diff estimate, scoped evidence, actual source/test line counts, release/test result, coordinator actual-diff review and pushed closure; distinguish sampling and physical input. |
| Stop Conditions | Semantic mismatch, unexplained material regression, invalid media identity, failed qualification or incoherent release. Do not bypass a failing normal path. |
| Exit Criteria | Review source and real regression evidence, preserve current guest semantics, pass dual-width full qualification and publish sixteen artifacts; push complete target commits, then coordinator automatic acceptance/closure under the owner authorization. |
| Original Owner Request | Continue generic architecture and computation reductions; optimize real Windows/desktop workloads as well as DOS; automatically close verified optimization subtasks and continue. |
| Similar-Issue Sweep | Inspect alarm query, advance and IRQ reduction: exclude impossible candidates without suppressing other interrupt sources; retain actual advancement and invalid calendar semantics. Other devices remain outside this RTC batch. |

[S12 evidence](../etc/evidence/t594-s12-live-fetch-spans.md)

## Qualified release awaiting coordinator closure

Both widths passed 716 unit and 48 integration tests. The release receipt
records the sixteen PE identities and matched native DOS receiving. The
one-second first-DIR target is evaluated separately from S13 qualification.

[S13 release receipt](../etc/evidence/t594-s13-rtc-release.json)
