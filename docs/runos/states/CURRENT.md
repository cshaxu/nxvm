# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | New runos M0 T3 S1. |
| Admission And Approval | Owner approved queued M0 after T2. |
| Objective | Publish an interactive diskless WHP ROM console with the first versioned memory profile. Complete the resource conflict suite in S2. |
| Non-goals | No device registration, guest, shared edits or firmware import. |
| Reference Baseline | ced2caa46 |
| Candidate Proposal | [Profile](../proposals/m0-hardware-profile.md). |
| Files And ABI Surface | App internal only. Main owns product entry, profile, assets/runos preview, build, docs, publication and Git. A owns app-runos/src/machine/session.c and session.h. B owns app-runos/test/integration/product/console.cmake. C independently reviews integration read-only. |
| Applicable Rules | RunOS guide, architecture, source policy, shared execution, documentation, coding and contributing. |
| Verification | Large x64 Release scoped suite. At T closure record resource check duration and seven gates. |
| Expected Markers | Launch without arguments with fixed firmware. No INI or path parser in M0. Pause, resume, reset, stop from published binary. |
| Asset Needs | Main owns build/.ninja/runos. Serial, 60 s cases, 5 min idle and 20 min total. No blind retries. |
| Reporting Requirements | Join reviews, document firmware assumptions, test result and push. |
| Stop Conditions | Conflict, missing prerequisite, frozen change or unsupported discovery. |
| Exit Criteria | Publish stripped x64 WHP preview and hand off to S2. |
| Original Owner Request | Publish a usable product every implementation round, audit at T close. |
| Similar-Issue Sweep | Compare CPU decode, AT routes, reserved windows and firmware needs. |
