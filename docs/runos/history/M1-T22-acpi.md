# M1 T22 Windows 2000 ACPI takeover

## S1 platform and lifecycle

| Field | Contract |
| --- | --- |
| Identifier Mode | New M1 T22 S1 after T21 S2 P9. |
| Admission And Approval | Owner approved at a3b038939. Combine related implementation before one final RunOS Large. |
| Objective | Install SP2 in guest, prove actual ACPI HAL and automatic S5. |
| Non-goals | No XP, frozen edits, new ROM or replacement of PIC disk. |
| Reference Baseline | T18 S4 and T21 S2, existing ACPI profile. |
| Candidate Proposal | [Takeover](../proposals/m1-pre-xp.md#windows-2000-acpi-takeover). |
| Files And ABI Surface | App firmware, board, machine, matching tests and evidence as indicated. No planned ABI change. |
| Applicable Rules | RunOS guide reading set, shared execution, architecture, coding and document rules. |
| Verification | Focused diagnostics, one Windows Large, RunOS integrations only, PIC regression. |
| Expected Markers | Actual HAL, tables, IRQ routing, timer, SCI, storage, input, RunVid, desktop, restart, cold persistence, S5. |
| Asset Needs | One disposable Direct working disk from local DOS setup sample. No media in Git. |
| Reporting Requirements | Capture guest progress, idle, controls, drift, resource use and failure evidence. |
| Stop Conditions | Failed takeover, lost interrupt, hang, data loss, unexpected scope. |
| Exit Criteria | All takeover checks, seven gates, manual preview, clean worktree and remote verification. |
| Original Owner Request | Complete T22 continuously. Code complete before unified acceptance. |
| Similar-Issue Sweep | Firmware namespace, interrupt handoff, fixed events, restart and power-off. |

One linked installation lifecycle. P1 admission, implementation and tests
by owner, publication, then evidence. Replan on independent blockers.
