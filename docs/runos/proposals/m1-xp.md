# Windows XP on one VHD

Require all [pre-XP deliveries](m1-pre-xp.md) before staging. Recheck
the T19 inventory against actual media at admission.

## Owner-approved media and guest setup

The owner located the XP source after [T19](../history/M1-T19-inventory.md).
Use Windows XP Professional SP3 x86, English, Volume License. In the
owner's collection, open `systems/x86_32_winnt/NT5x/mswinnt51_windowsxp`
beside `mswinnt50_windows2000`.

- ISO: `mswinnt51_en_winxpsp3provol_en_windows_xp_professional_with_service_pack_3_x86_cd_vl_x14-73974.iso`
- Volume label: `GRTMPVOL_EN`
- Local SHA-256: `fd8c8d42c1581e8767217fe800bfc0d5649c0ad20d754c927d6c763e446d1927`
- Product key: read the adjacent `winxpsp3vol.txt` locally at Setup.
  Key format checked. Confirm acceptance in the guest.

The owner accepts this edition's license agreement and grants standing
authorization for all RunOS guest installations, reinstalls and tests
using this ISO and key. Proceed through the license prompt (F8) and enter
the key without asking again. Keep the key out of Git, logs and captures.
This decision covers this media pair only and grants no redistribution rights.

Leave the guest test account password blank. Only if a password is
mandatory, use the same owner-specified local test password as the
Windows 2000 SP2 test guest. Keep credentials out of captured evidence.

## Qualification

1. Inventory authorized local media, record digest, edition, service pack
   and architecture. Verify boot and source volumes, available space and
   retention across restarts. Do not change existing accepted disks.
2. Stage Setup on disposable media and run it entirely in the guest.
   Verify text setup, partition choice and first boot. Preserve source.
3. Complete graphical Setup and the first desktop. Confirm processor,
   HAL, AML, PCI, APIC, SCI, display driver and actual IDE mode.
4. Exercise desktop applications, input, display, storage, shutdown,
   restart and independent cold persistence. Explicitly check LBA48
   addressing beyond the boundary and DMA separately. Review all seven
   gates and hand matched measurements to Windows performance.

Apply [Setup](shared-reuse.md#windows-setup), the [M1 roadmap](../design/ROADMAP.md)
and [source policy](../etc/operations/policy/source-policy.md). Only
owner media and explicit edition-specific license decisions. Save new
screens without secrets. Use a disposable writable session or one
continuous Overlay where persistence permits. No live host disk or
host Setup. Retain original failure evidence and the legacy checks.
No success inferred from firmware probes, simulated drivers or SP2.

## T23 S9 mouse response and frame pacing

Owner-approved continuation after [S7](../history/M1-T23-xp.md#s7-pae-continuation)
and S8 hardware waits. Part of [S9](../history/M1-T23-xp.md#s9-interactive-boot-qualification), with one S7 through S9 gate. Keep the ten-second graphical
cold boot target for both guests. See [joint acceptance](../history/M1-T23-xp.md#s9-joint-acceptance) for the accepted SP2 exception. [T21](../history/M1-T21-display.md)
observed 47 paints in one second. Sustained rate and latency remain open.

1. Trace relative motion through host queue, PS/2, IRQ12, guest cursor
   change, capture and presentation on XP SP3 and Windows 2000 SP2.
2. Evaluate fixed-phase deadlines without catch-up bursts and coordinate
   display with halted waits when needed. Start with RunOS machine and
   matching tests. Preserve device clocks, motion totals, button order,
   capture/release, pause/resume, VGA/linear switches and frozen trees.
3. Check slow motion, rapid reversals, dragging and scrolling after idle
   and under load. Report sample counts, changing frames/s, frame spacing,
   input-to-visible-cursor p50/p95/p99, drops, idle CPU and wakes. Separate
   paint time from visible response. Target sustained 60 FPS during motion
   and p95 at most 20 ms. Require zero redundant static publications and
   no unexplained idle regression. Assess 120 Hz and hardware cursor only
   if warranted. Do not substitute a host pointer for guest response.
4. Use canonical installed disks in Overlay, focused development checks
   and one combined RunOS qualification after code completion. No control
   runs. Record guest evidence and residual gaps before T23 closure.
