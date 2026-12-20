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

## S1 evidence

- Only RunOS changed. BAR1 +8 reads 1 for identity PCI with dedicated
  coherent pixel RAM. Read-only, no register or system RAM alias.
  BAR0 still has one direct backing. No firmware, PTE, page walk,
  global WHP or cache override. Control remains ordered device I/O.
  RunVid 1.1 retains VideoPort mapping on the original zero capability.
  On this board it maps 1,920,000 bytes via MmMapIoSpace with MmCached.
  Serialized miniport requests share one system mapping, release only
  the matching address at last unmap, and reject process mappings on
  this path. Reset selects VGA independently of outstanding views.
  [Mapping contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/video/nf-video-videoportmapmemory).
- Build from a separate output directory with
  `cmake -P O:/repos.hobby/nxvm/tools/runos/runvid.cmake`.
  Use the resulting runvid INF and SYS together in a disposable Win2K
  SP2 x86 guest via Display Adapter, Update Driver, Have Disk. Only
  persist on a writable test copy, then use Overlay after shutdown.
  Never install on the host. Existing installed.vhd remains unchanged
  with its old mapping. The EXE alone cannot update the miniport.
- Diagnostics used the GUI boot SP2 fixture in Overlay after substituting
  just the SYS file on a private FAT copy. The formal cross-build matched
  SHA256 9351b45965a555c9dcedab0b6f2693e93fb5a3150ff2ea5930192acb665f86e5.
  No claim of testing the INF upgrade wizard. T16 counters and captures
  on an isolated desktop, no feature-off runs. 179.625 s including
  operator idle, 32.078 CPU s. Frames at 2.828 s text, 8.375 s VGA
  640x480, advancing logo and progress through 21.563 s, 21.797 s
  linear 800x600, 22.875 s reference login match. Boot challenge missed.
- System32 dir reached the final prompt with 1438 files and 23
  directories by the 599 ms observation after sending Enter. Sampling
  the window at 500 ms gives a coarse upper observation only. T16
  recorded sustained scrolling over seconds 90 through 134. No precise
  speed ratio. Bin 79 had 139.736 ms VP time and 8 complete copies,
  15.36 MB in 1.517 ms. No memory exits. Alt+Enter entered full-screen
  VGA text and returned to the same window and listing. A second work
  item, recursive C drive listing, finished with 12337 files and 1340
  directories. Windows shutdown confirmed, safe power-off VGA 640x480
  followed by pause and clean exit. PIC guest, no automatic S5 claim.
- 18/18 dual pixel address samples (305 cancelled VP samples total)
  had zero PCD/PWT and PAT bits on both pages, including System32
  and recursive copies. T16 saw 18h on the hot copy. Sampling cannot
  prove every mapping or the effective hardware memory type. Aliasing
  is constrained at allocation and by the single mapping above.
- Recursive seconds 134 and 135 had zero memory exits, 74 paints,
  142.08 MB copied in 11.058 ms, 52.649 ms render and 12.974 ms paint.
  Second 134 reached 47 paints, mean copy plus render plus paint
  1.051 ms per update. Static second 155 scanned 50 times in 6.970 ms
  with no copies or publication. No claim of 60 sustained FPS or
  end-to-end latency. Existing scheduling and complete frame exchange
  remain, including X masking and recycled writer handling. No extra
  dirty tracker. T16 boot VGA still has planar traffic, and measured
  benefit is confined to linear operation.

## S1 acceptance

Windows App Large, verified 84c21d073 baseline. P3 1401846bf, P4
b1358f9ab. Only RunOS preview fd073fac570eb15b80cb01f29b05f3906fb574c3acb2bdbb5eb92021c866c81b.
One governance, six unit/link and all 21 integrations passed.
No other App integration. First run-8eae58f2-0f62-4cad-accc-332b66e05729
58.875 s including 14.785 s build. Publication
run-8aa9a672-25e0-4463-89fe-e0191827b0ea. Lease stopped before EDD,
IO error 5, Machine fault 7, before miniport loading. Cause unknown.
Keep the failure and investigate the first failing WHP or device call
on recurrence. Resume run-29d9052b-2d8d-4b8b-90ff-0b1d4efea3b9
20.171 s completed lease and pending batches on identical inputs.
No assertion changes, rebuild or second publication.

Seven gates reviewed. Only capability and mapping ownership checks.
Guest DDK boundary separated from Board, no duplicate execution or
renderer. Fixed mode and serialized map lifetime limit branching.
Read-only capability, row-crossing overlapping copies in both directions
and rectangle guards under runos.bar complement scanout and end-to-end
checks. Performance limits above. Eight frozen trees match ed6c36a5,
shared ABI and Soft unchanged. Cleaned 132 files, 2522690823 bytes.
RunOS owns compact PNG, logs, scripts and local guest kit under
build/t21 through M1 review. No scratch disk retained. T21 closed.

## S2 corrective

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective M1 T21 S2 after 5a44f15e3. No successor. |
| Admission And Approval | Owner rejected slow progressive VGA logo and requested boot and shutdown optimization, one combined RunOS delivery. |
| Objective | Reduce actual planar painting time. Aim at 200 ms, stretch 100 ms. |
| Non-goals | No hidden frames, firmware or guest changes, no ACPI, no unrelated integration. |
| Reference Baseline | S1 profile and T20 S2 GUI trace, not the text-only S8. |
| Candidate Proposal | S1 lifecycle and VGA follow-up, owner approved. |
| Files And ABI Surface | RunOS and affected WHP internals and tests. No public ABI or frozen edits. |
| Applicable Rules | RunOS reading set and shared rules as S1. |
| Verification | Historical reference, focused diagnostics, then one combined Large with RunOS integrations only. |
| Expected Markers | Logo, bar progress, linear login, return to VGA and safe power-off. |
| Asset Needs | Unmodified SP2 GUI Overlay. Coordinator clears T21 S2 scratch after exit. |
| Reporting Requirements | Painting duration, exits, stalls, regressions, limitations and delivery. |
| Stop Conditions | Incorrect pixels, lost interrupts or timing, unproven speed or unintended scope. |
| Exit Criteria | Measured VGA improvement, review challenges, seven gates, preview and remote. |
| Original Owner Request | Correct both transitions before ACPI, no comparison builds. |
| Similar-Issue Sweep | Planar latch and register traffic, interrupt and mapping boundaries, stale pixels. |

Combine investigation, implementation and both lifecycle checks in S2.
P1 admission. Separate implementation, releases and evidence by owner.
