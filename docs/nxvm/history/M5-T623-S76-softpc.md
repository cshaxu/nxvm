# M5 T623 S76 SoftPC refresh

## Admission

| Field | Record |
| --- | --- |
| Identifier Mode | Continuation after S75 at 62369be6da. P1 admission. |
| Admission And Approval | Owner approved S76 and Windows master delivery. |
| Original Owner Request | Import the latest twelve AB trees unchanged and account for all 1553 S75 identities. |
| Objective | Integrate SoftPC 188c4255 with explicit process links and test bindings. |
| Non-goals | No sibling edits, Linux builds, ABI changes or reduced gates. |
| Reference Baseline | [S75](../history/M5-T623-S66-S75-ownership.md) and SoftPC T107 S53. |
| Candidate Proposal | Pin exact trees and adapt consumers outside the packages. |
| Files And ABI | Shared owns twelve trees and fixture policy. NXVM owns the pin, host and five PC Apps. MyNES and MyRaidenII own their modules. runos owns process links and its module. Verify each through full all, stable ABI and separate commits. |
| Applicable Rules | Product guides, execution, source, architecture, coding and documentation rules. |
| Exact Verification | Compare trees, run tools/delivery.cmd full all on private Windows desktops and check installed hashes. |
| Expected Markers | Match every S75 identity and retain independent packages and App delivery. |
| Asset Needs | Existing Windows environment and authorized media only. |
| Reporting Requirements | Timing, exceptions, eight reviews and verified remote commits. |
| Stop Conditions | Missing coverage, isolation loss, altered package or unexpected asset. |
| Exit Criteria | Accepted Windows delivery, clean master and confirmed remote. Keep T623 open. |
| Similar Issue Sweep | Inspect process consumers, diagnostic wrappers, selection and link checks across owners. |

## Evidence and eight review gates

1. Performance. The initial Windows build took 104.494 s. The next cached build took 12.557 s. Inputs differed. No speedup claim.
2. Complexity. The XS size error and INI failure paths now distinguish caller errors. Outer adaptations add no runtime branches.
3. Boundaries. RunOS and its memory probe explicitly link lib-base for process paths. Core consumers can use lib-base-core.
4. Simplicity. PCM retirement removes redundant cancellation and wake operations. No second implementation or local patch.
5. Dependencies. Base and Soft explicitly import the Lib system-link helper used by the graph verifier. WHP inherits Base. All three standalone corpus checks passed after the repair.
6. Coverage. The host fwrite wrapper has one exact grant. Both configuration widths passed. Full registrations include the selectable Monitor, Debug and Hotkey products.
7. Execution. Independent component graphs, App selection and handoff tests passed in the eight-slot private Windows delivery. No separate per-App publication or Linux build.
8. Consistency. All twelve trees equal SoftPC 188c4255e8af004db6073df6bd73fab5bab56e2a. Compared 440 files including manifests, zero differences or digest failures. The shared C/H delta is +27/-12 production and +95/-14 tests.

S75 run-a3d9d37a-b0bc-4a2a-8670-85d79d33fd20 and final selection each had 1553 unique (graph ID, group, name) triples.
Sorted JSON tuples joined by LF have SHA-256 dbbd49fcc6bdfc97281112268d090d71f6c1536817e701e4c63b9c9d71fb75ed.
No additions or omissions. All 173 batch definitions matched except expected-name order in both Emulator widths and x64 Debug.
Foundation 25, L0 256, L1 867, L2 225, L3 163 and gates 17 all passed.
All 16 installed SHA-256 values matched publication run-5ec70adb-3f81-4bb1-9af7-7920f2bcb3fd.

## Timing and exceptions

A misplaced log was rejected by the cache guard before startup and removed.
Recorded invocation wall times exclude Git, manual diagnosis and focused checks.

| Run prefix | Seconds | Outcome |
| --- | ---: | --- |
| 56f32aec | 263.663 | Missing lib_link_owners in WHP corpus. Fixed outer includes and manifests, repeated full delivery. |
| bde3f91a | 272.232 | Fresh PC110 prompt observation limit. 1552 passed. |
| b017e7f6 | 252.890 | PC110 same stop on continuation. |
| b9d5682d | 251.981 | Same stop, confirmed firmware 00173 and 00163 screen. |
| e6b11bb7 | 160.645 | Full test phase on same publication. PC110 passed in 143.952 s. x86 NES idle pixel failed at line 327. |
| 63b3db2b | 33.185 | Same NES assertion on continuation. |
| 3789b75b | 55.200 | NES batch passed in 0.576 s. All obligations complete after revalidation. |

Total 1289.796 s across seven invocations. No single clean full-run measurement.
The full-width grey top row on the captured PC110 error page is consistent with
[the private desktop observation](../etc/evidence/t594-s70-capture.md).
Changing 312 grey pixels to black in a mathematical CRC comparison explains the difference
between 7c4464e6 and 76f61bdb. No substitution in tests. Both original prompts
76f61bdb and fe711aac and final 68a22286 passed. Keep the existing PC110 and NES
intermittency risks open. No changes to timeout, speed, media or expected pixels.

The finish guard preserved a Git credential manager sentinel, 377 work files
(24983780 bytes) and 24 evidence directories. Automatic review rejected moving
the sentinel and bulk archival. Retain these for scoped cleanup after ownership review.
Leave unrelated rc232-m0 untouched.

## Delivery

- 26fbecfd21 NXVM M5 T623 S76 P1: Admit SoftPC package refresh and coverage review
- 18c69f354e runos M5 T623 S76 P2: Link process helpers explicitly for firmware and configuration
- e0e38acda2 Shared M5 T623 S76 P3: Import twelve SoftPC 188c4255 trees and register the host write probe
- 4a898c08c1 NXVM M5 T623 S76 P4: Pin imported trees and record affected owners
- be6b6db373 Shared M5 T623 S76 P5: Load Lib link ownership for standalone CPU gates
- 9c768dbd95 NXVM M5 T623 S76 P6: Publish verified Windows host and PC modules
- b4a23e008c MyNES M5 T623 S76 P7: Publish verified Windows modules
- 9e6be2ec67 MyRaidenII M5 T623 S76 P8: Publish verified Windows modules
- 9ba558b411 runos M5 T623 S76 P9: Publish verified Windows module
