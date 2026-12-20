# M1 T21 direct framebuffer and VGA transitions

## S1 combined delivery

| Field | Required record |
| --- | --- |
| Identifier Mode | New M1 T21 S1 after T20 S8, baseline 8a641a146. |
| Admission And Approval | Owner approved direct framebuffer performance, boot animation, shutdown and both transitions. |
| Objective | Improve measured Windows 2000 SP2 desktop work, retain display correctness from boot to power off. |
| Non-goals | No XP, ACPI takeover, guest page attribute overrides, firmware replacement, frozen edits or unrelated integrations. |
| Reference Baseline | [T16](M1-T16-display.md), [T20](M1-T20-vga-execution.md), installed Overlay and GUI boot fixture. |
| Candidate Proposal | [Display](../proposals/m1-pre-xp.md#direct-framebuffer-performance). |
| Files And ABI Surface | RunOS guest, Board, Machine and corresponding tests and tools. Keep Machine ABI. |
| Applicable Rules | App reading set, shared governance, coding, architecture, source policy and performance plan. |
| Verification | One combined Windows RunOS Large after code complete plus focused diagnostics. Verify preview and hashes. |
| Expected Markers | VGA animation, driver takeover, login, desktop, scrolling, return to VGA and shutdown. |
| Asset Needs | Local SP2 in Overlay, disposable driver fixture if needed. Coordinator cleans build/t21 scratch after exit, retains compact records. |
| Reporting Requirements | Guest work, time, CPU, frame evidence, misses, failures and hashes. |
| Stop Conditions | Stale image, lost updates, guest fault, unsafe alias, missing real benefit or unrelated scope. |
| Exit Criteria | Full display lifecycle, SP2 improvement, seven gates, release, remote and cleanup review. |
| Original Owner Request | Implement together then one RunOS-only Large. No closure on synthetic evidence alone. |
| Similar-Issue Sweep | Cache attributes, overlap, clipping, pitch, mode and palette changes, frame ownership, reset. |

P1 admission. Combine the five proposal work packages in one S for
one coordinated delivery. P2 correct the Current heading before automated selection.
P3 implementation and tests, P4 preview, P5 evidence and closure. Split only for a material new dependency.
