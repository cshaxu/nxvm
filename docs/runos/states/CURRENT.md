# RunOS status

## Active packet

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation runos M1 T7 S2 P1 after 67562be83. |
| Admission And Approval | Owner approved continuous M1 and return after the import handoff. |
| Objective | Verify DOS mode 13h paint and pointer motion and buttons on a clone. |
| Non-goals | No NT, new devices, VBE or frozen changes in S2. |
| Reference Baseline | f0b55ea33 with the pinned SoftPC 0ff23afa trees. |
| Candidate Proposal | [Interactive DOS](../proposals/m1-dos-interaction.md) and [ledger](../history/M1-T7-interactive-dos.md). |
| Files And ABI Surface | runos and the Shared mechanism below. App input/display and DOS graphics fixture, native integration probe, manual preview and docs. No ABI changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, coding and documentation. Cross-owner headers use _interface.h. |
| Verification | Large x64 WHP App release, all registered RunOS cases, both links, native disposable DOS 5 on isolated desktop. Check final PE, imports, hash, frozen tree equality, docs and Git. |
| Expected Markers | Painted VGA color patches and distinct movement, button and release feedback. |
| Asset Needs | Local firmware and disposable VHD only. 60 s cases, 5 min idle, 30 min batch. |
| Reporting Requirements | Main owns integration, serialized evidence, publication and push. Each S brief and preview. Seven gates at T end. |
| Stop Conditions | Wrong input, missing paint, frozen drift or outstanding lifecycle error. |
| Exit Criteria | Match guest graphics and pointer evidence, verify published executable. |
| Original Owner Request | Finish M1 in queue order with hand-testable releases. |
| Similar-Issue Sweep | Check VGA routing, stale frames and disabled reporting. |

| Task | Accepted result |
| --- | --- |
| T6 | [Writable DOS boot](../history/M1-T6-dos-boot.md), closed ebcf79ba2. |
| T7 S2 | S1 accepted 67562be83. S2 active. |

## Shared prerequisite

Owner permanently authorized non-frozen Shared edits. Trace on this
fixture shows SeaVGABIOS OUTW 0E04 to 3C4 and 4005 to 3CE. Retaining
only the index leaves text active. Extend generic VGA paired writes
in x86-nxvm/board-base/vadp.c and manifest. Exercise via the real
RunOS mode set and return. Keep EGA, C&T and legacy display semantics.
No ABI change. Main owns Shared and runos and distinct release-only
NXVM, MyNES and MyRaidenII targets. Verify Windows Large both widths,
x64 integration, all 19 published receivers, three WHP controls and
frozen trees against the handoff. No Linux builds.
