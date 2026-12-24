# M2 T32 Shared SVGA and VBE BIOS

### M2 T32 S1 SVGA contract inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | New after T31 closure at 7effa45d11. |
| Admission And Approval | Owner approved the queue head and continuous S1 through S5, code complete before one integrated acceptance. |
| Objective | Freeze D/M/F/G/N/B/P in the [proposal](../proposals/m2-shared-svga.md#convergence-ledger), remove App coupling from chip and firmware. |
| Non-goals | No NT6 installation, WDDM, new GPU, historical board or guest ABI changes. |
| Reference Baseline | T31 exit, T25 display and T28 releases. |
| Candidate Proposal | [Shared SVGA](../proposals/m2-shared-svga.md). |
| Files And ABI Surface | x86-nxvm and RunOS source and tests, generator and documentation. Keep installed driver ABI. |
| Applicable Rules | RunOS reading set, architecture, coding, execution, documentation, source and media policies. |
| Verification | Windows scoped Shared builds, units, releases, RunOS integrations only, real guests, audit and remote. |
| Expected Markers | Same ROM and guest experience, standalone device and alternate profile. |
| Asset Needs | Five disks unchanged, Overlay only, mounted Vista x86, keep 275 GiB free. |
| Reporting Requirements | Screens, size, performance, coverage, eight areas, release and remote. |
| Stop Conditions | Missing in-scope proof, unexplained regression, asset drift, unresolved residue. |
| Exit Criteria | Freeze existing contracts and receipts before S2. |
| Original Owner Request | Shared SVGA and firmware, preserve performance, one combined delivery. |
| Similar-Issue Sweep | Include Soft link, observable board, reset, decode, teardown, add-ons and firmware callers. |

T31 exit leaves display.c, its header, scanout.c and vbe.asm identical to 5c94fbb593. Existing x64 linked image input is 8192 bytes, SHA-256 461e322856fdda9fe1bb4583bb25fcc6d8d5fb9138abfb4cc4ad2021d5e2d43d. Freeze proposal ledger at admission, initially unverified. Sole consumer uses PCI 5255:0004 slot 3, IRQ11, 16 MiB, 1920 by 1080 maximum, indexed 8, RGB565 and XRGB. Reset preserves sequence and workspace, releases the bank, clears candidate and pending flip. Decode masks visibility only. DDC, BAR, scanout, draw, firmware guest and installed Overlay checks remain with their respective layers.

## S2 through S4 implementation sequence

Owner approved one combined qualification. S2 moved the device and register tests, S3 wired borrowed raster, bank and decode lifetime, S4 moved BIOS and generator. The proposal briefs apply with shared provider delivered before the RunOS switch. S5 accepts these together. The standalone Soft fixture exercised the changed slot, ID, absent and mismatched devices and VBE 4F02. The default image digest matches exactly.
