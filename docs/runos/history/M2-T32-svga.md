# M2 T32 Shared SVGA and VBE BIOS

### M2 T32 S1 SVGA contract inventory

| Field | Brief |
| --- | --- |
| Identifier Mode | New after T31 closure at 7effa45d11. |
| Admission And Approval | Owner approved the queue head and continuous S1 through S5, code complete before one integrated acceptance. |
| Objective | Freeze D/M/F/G/N/B/P in the [proposal](M2-T32-svga-proposal.md#convergence-ledger), remove App coupling from chip and firmware. |
| Non-goals | No NT6 installation, WDDM, new GPU, historical board or guest ABI changes. |
| Reference Baseline | T31 exit, T25 display and T28 releases. |
| Candidate Proposal | [Shared SVGA](M2-T32-svga-proposal.md). |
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

## S5 release and evidence

Baseline 7effa45d11. S1 fb335dbed3. S2 through S4 were integrated
before the single S5 qualification by owner direction. P1 Shared
8885b7f0bc, P2 runos 62d4e7ebf3, P3 NXVM 027b1edc4f.
Windows run-0f405378-f246-4d6a-9203-00e7223cd441, publication
run-4e566320-c7ee-4a56-9eb3-295a9d04f1af, preview SHA-256
63f44c022ce0d562204481d848571c53c0b730b5dc2fb89934ce4a0227b4666d.
Reconciled the 5844 inputs before delivery after isolating unrelated
optical planning edits. Verified each owner receipt and remote.

- D. The register fixture checked all depths, lane reads, invalid
  writes, pitch, immediate and deferred origins, retrace, bank limit,
  preserved and cleared pixels and restore validation on both ABIs.
- M. runos.bar checked BAR relocation, revocation of 32 MiB across
  two mappings, zero VP memory exits on instrumented pixel/control pages
  and IRQ mask, synchronization and acknowledgement. runos.guest-linear,
  draw, scanout and control passed. No new VRAM allocation or frame copy.
- F. The 8192 default bytes hash identically. Retain the T25 S23
  caller inventory for real mode, protected interfaces, state, bank,
  DDC, page flip, chain and rejected services. No extension claim.
  The second profile (1234:0010 slot 5, private discovery disabled)
  SHA-256 c2c2f897613c4928c695656da72e0a1d0a9dd650335e33300eb534ad802a770d
  ran on Soft, called the ROM, installed INT 10h and set 800x600x32
  with 4F02. Absent and mismatched devices preserved the vector.
- G. Reuse DOS caller evidence with unchanged ROM and passing DOS,
  fullscreen, linear, reset and BAR cases. Published preview with
  Windows-mounted x86 Vista DVD reached the Chinese Setup language
  screen, 56.078 wall and 21.594 CPU seconds through deliberate exit.
  No installation or Vista SP2 claim.
- N. Installed XP SP3 and Windows 2000 SP2 Overlay with existing
  RunVBE and RunGuest. No media changes. Start screenshots, maximized
  1280x649, fullscreen 1280x720 popup and restored 664x521 taskbars,
  pause and resume titles, normal window close to zero exit.
  Bare posted modifiers failed to trigger hotkeys. Used synchronized
  keyboard state on a private desktop for F, console pause and resume.
  Retain prior pointer, guest restart, final VGA and inbox fallback
  evidence with unchanged input, driver, ROM and reset policy.
  No fresh full OS reinstall, driver swap or frame-by-frame shutdown claim.
- B. Independent package and aggregate builds, Soft and WHP links,
  two ABIs, shared manifests and component verifier passed. Only RunOS
  links the production SVGA and ROM. A different test image is linked
  into the standalone fixture. No frozen tree changes.

### P and eight-area review

1. Published client seconds from CreateProcess to menu area change.
   Wall includes interactions and dwell. Exit is SC_CLOSE through process
   termination, not a guest menu confirmation. Serial, no historical
   control runs. Different observers and interactions prevent attributing
   whole-client CPU or boot differences to the device alone.

| Guest and exercise | Start | Exit | Wall | CPU |
| --- | ---: | ---: | ---: | ---: |
| XP direct pixel probe | 9.016 | 4.977 | 21.657 | 18.734 |
| XP strip probe | 8.141 | 6.283 | 22.437 | 18.203 |
| XP adaptive | 7.673 | 3.992 | 41.516 | 19.969 |
| XP settled resize | 8.324 | 4.313 | 42.500 | 20.609 |
| XP fullscreen and pause | 9.075 | 4.108 | 43.000 | 21.969 |
| SP2 direct pixel probe | 12.457 | 0.305 | 20.437 | 14.563 |
| SP2 adaptive | 12.099 | 0.267 | 42.312 | 15.813 |
| SP2 fullscreen and pause | 11.989 | 0.246 | 42.203 | 15.594 |

T30 S2 Start and exit XP 7.691/4.965, SP2 12.456/0.175.
The XP range includes the prior Start but also substantially slower
observations. Host CPU totals exceed older T30 samples. T31 added
OHCI and optical discovery before this refactor and has no matched
short baseline. No same-load regression percentage or historical-best
claim. No change to the guest image, frame cadence, mapping or pixel
loops. Keep first resize and XP wall/CPU variability visible for
matched future measurements. The performance proof here is specific
to the display path. It does not establish speed parity of every boot.

Alternating 800x600 and 664x521, 10 edges per guest, client resize
to sampled taskbar at the new extent, nearest rank p50/p95 ms.
XP 78.99/2326.73 including the first login-period edge. Subsequent
nine 62.60 to 95.00. Separate settled check four edges 81.01 to
90.49. SP2 77.87/94.13. No missing taskbars. XP first edge is
consistent with earlier login-period delays, exact cause unproven.
This measures visible geometry, not every pixel or dropped host frames.
No release counters for host drops. Reuse the unchanged scanout tests
and T25/T28 evidence for frame comparison and idle limitations.

2. Same lexical C/H review of touched files, production total 513 to
   526 peak 44 unchanged, tests 84 to 114 peak 10 unchanged. Board
   extended write 14 to 3 plus chip 13. The extra decisions separate
   mapping changes from register acceptance. Primary write 11 to 8 plus
   9 includes independent board-only and chip lane contracts. One state,
   no per-pixel dispatch. See inventory below.
3. One SVGA state and borrowed raster per device. PCI and PIC stay
   with the App. Shared BIOS assembly is separate from live guest state.
4. App production +81/-1368, tests +43/-43. Shared production
   +1399/-6, tests +167/-1 including relocated files and manifests.
   Across src +350/-244, test +210/-44 with rename detection. The old
   tools recipe is gone. Guest data validated at register writes.
5. Device depends on Types. No reverse App include or host handles.
   Profile-selected NASM, guest drivers and display policy stay separate.
6. Mirrored tests distinguish guest call, chip state, PCI and UI ownership.
   560 unit, 2 check, 21 RunOS integration executions in release logs.
   Focused compilation and two fixture probes preceded qualification.
7. One 81.107 s Windows run. Build 32.390 s with overlapping x86/x64
   jobs (22.000 and 32.164 s), tests 36.241 s, publication 0.315 s.
   Reused cached objects. 13 PC binaries plus preview, no arcade refresh.
8. Same chip and package contracts across both host widths. The optional
   register service and workspace are selected by profile. No change to
   existing boards. No helper thread, mirrored GUI state or driver copy.

Mount released, slot empty, five approved disks. Both installed SHA-256
values unchanged against T31, O free 283.80 GiB after cleanup.

### Function decision inventory

- src/app-runos/board/display.c | map_bank 2 -> -, decode_changed 3 -> 3, fits 4 -> -, valid_mode 7 -> -, valid_restore 4 -> -, extended_read 6 -> 1, extended_write 14 -> 3, runos_display_retrace 2 -> -, pixels_query 2 -> 2, pixel_address 1 -> 1, set_mode 5 -> -, runos_display_viewport 2 -> 2, port_read 6 -> 4, port_write 11 -> 8, runos_display_install 6 -> 6, runos_display_reset 1 -> 1, runos_display_raster 3 -> 2
- src/app-runos/firmware/firmware.c | runos_firmware_install 11 -> 11
- src/app-runos/machine/console.c | frame_error 1 -> 1, runos_capture 31 -> 31
- src/app-runos/machine/driver.c | failed 4 -> 4, run 44 -> 44
- src/app-runos/machine/scanout.c | runos_viewport_ready 4 -> 4, rgb565 1 -> 1, packed_row 7 -> 7, same_row 6 -> 6, runos_scanout 15 -> 15
- src/app-runos/machine/session.c | runos_session 25 -> 25
- src/app-runos/product/controls.c | note_viewport 5 -> 5
- src/app-runos/product/main.c | interactive 2 -> 2
- src/x86-nxvm/chips/svga/svga.c | fits - -> 4, valid_mode - -> 7, valid_restore - -> 4, x86_svga_extended_read - -> 6, x86_svga_extended_write - -> 13, x86_svga_retrace - -> 2, set_mode - -> 4, x86_svga_reset - -> 1, x86_svga_read - -> 4, x86_svga_write - -> 9, x86_svga_window - -> 2, x86_svga_view - -> 3
- test/app-runos/firmware/ddc.c | main 10 -> 10
- test/app-runos/integration/machine/bar.c | runos_check_bar 7 -> 7
- test/app-runos/machine/draw.c | verify_row 4 -> 4, formats 1 -> 1, packed_colors 6 -> 6, sparse_rows 7 -> 7
- test/app-runos/machine/scanout.c | capture 3 -> 3, handoff 1 -> 1, viewport 1 -> 1, pacing 5 -> 5, keyboard_pacing 6 -> 6, main 3 -> 3
- test/x86-nxvm/chips/svga/registers_smoke.c | check_mode - -> 9, main - -> 6
- test/x86-nxvm/firmware/vbe/boot_smoke.c | read_io - -> 7, write_io - -> 3, exercise - -> 4, main - -> 1

## Release brief

### M2 T32 S5 combined release qualification

| Field | Brief |
| --- | --- |
| Identifier Mode | Continuation after S1 fb335dbed3 and the integrated S2 device, S3 aperture and S4 ROM changes. |
| Admission And Approval | Owner approved the queue head and continuous S1 through S5, code complete before one integrated acceptance. |
| Objective | Freeze D/M/F/G/N/B/P in the [proposal](M2-T32-svga-proposal.md#convergence-ledger), remove App coupling from chip and firmware. |
| Non-goals | No NT6 installation, WDDM, new GPU, historical board or guest ABI changes. |
| Reference Baseline | T31 exit, T25 display and T28 releases. |
| Candidate Proposal | [Shared SVGA](M2-T32-svga-proposal.md). |
| Files And ABI Surface | x86-nxvm and RunOS source and tests, generator and documentation. Keep installed driver ABI. |
| Applicable Rules | RunOS reading set, architecture, coding, execution, documentation, source and media policies. |
| Verification | Windows scoped Shared builds, units, releases, RunOS integrations only, real guests, audit and remote. |
| Expected Markers | Same ROM and guest experience, standalone device and alternate profile. |
| Asset Needs | Five disks unchanged, Overlay only, mounted Vista x86, keep 275 GiB free. |
| Reporting Requirements | Screens, size, performance, coverage, eight areas, release and remote. |
| Stop Conditions | Missing in-scope proof, unexplained regression, asset drift, unresolved residue. |
| Exit Criteria | Reconcile all ledger rows, review and push the integrated release. |
| Original Owner Request | Shared SVGA and firmware, preserve performance, one combined delivery. |
| Similar-Issue Sweep | Include Soft link, observable board, reset, decode, teardown, add-ons and firmware callers. |

## Disposition

T32 SVGA device and firmware extraction delivered after 027b1edc4f. Preserve the performance evidence limits above. No new guest or speed claim.
