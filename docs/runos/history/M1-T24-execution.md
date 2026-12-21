# M1 T24 WHP I/O and VGA execution

## S1 inventory

P1 fbf8f70bb. The [ledger](../proposals/m1-whp-io-vga.md#t24-convergence-ledger)
inventory batch moved from pending to observed for both installed guests.
Other batches remain open. Baseline 39f316abe. Same preview as T23 S16,
SHA-256 2111e5be9be6ac448d48d75fb17396818b0d7621fac6bfaf786cd031ffd097b9.
No production or release input changed.

One private diagnostic per installed image, serialized on the Windows
host. Recompile only executor.c with the Release graph's GCC x64 settings
and counters, link ahead of its static library with the other RunOS objects.
Diagnostic SHA-256 b789421d3ba67935f6233d4a31017c55d9097292fc500f11203b300e1cb29327.
Use the shipped ROMs, default Board and Overlay. Start from process creation,
verify graphical boot, open Start by Ctrl+Esc, capture the menu, pause and
quit. Counts include teardown. Both exit 0 with unchanged S16 disk hashes.
SP2 button 13.469 s, menu 16.750 s after retry, exit 16.844 s and 9.938
process CPU seconds. XP button 9.234 s, menu 9.265 s, exit 9.390 s and
8.219 CPU seconds. Timing includes observation. Do not rank releases.

### Native exit census

Count native completions at whp_complete_exit. Bucket whp_transfer
by StringOp, direction and AccessSize. Read QPC immediately around
that function (10 MHz) and count SDK callbacks in whp_port, whp_memory,
whp_get and whp_set. Wall includes instrumentation and preemption,
excludes VP execution, outer Machine scheduling and continuation work.
Do not add callback cost to that inclusive value.

| Exit or action | SP2 | XP |
| --- | ---: | ---: |
| All native exits | 204924 | 312167 |
| Scalar IN byte / word / dword | 42744 / 187 / 34778 | 67859 / 193 / 48604 |
| Scalar OUT byte / word / dword | 75019 / 8975 / 24166 | 134063 / 1558 / 22828 |
| All scalar port exits | 185869 | 275105 |
| Scalar handler wall ms | 212.966 | 281.055 |
| Direct real-mode input string exits | 11313 | 26389 |
| Other string exits | 116 | 39 |
| VGA aperture memory exits | 5360 | 7238 |
| SDK memory callbacks on VGA exits | 90761 | 88643 |
| VGA exit handler wall ms | 72.841 | 68.533 |
| Other memory exits | 2 | 3 |
| Completed / attempted whp_store_next, memory origin | 400297 / 404642 | 146770 / 153560 |
| Completed / attempted whp_store_next, port origin | 217205 / 219497 | 53255 / 54858 |

Each scalar exit had one SDK port callback, zero SDK register get
callbacks and one register set callback. These are API calls, not
counts of distinct registers. Direct string exits bypass SDK callbacks.
Continuation buckets use the triggering store.port flag, not the eventual
operand type. They count attempts after admission, not all eligible
sites or saved exits. The existing protected-mode backoff can skip
127 candidates after a short chain. A high completion fraction does
not measure how often chains can start.

### Cost decisions

- XP PIC 21h/A1h writes 39638/39637. SP2 and XP 1F7h reads
  23951/39434, PM timer 608h reads 22238/37321, CF8h writes
  21856/20238. Port totals include strings. Do not cache reads or
  coalesce effects. Correlate per-site chain breaks and Machine costs
  before revisiting direct scalar dispatch. Removing an SDK register
  fetch cannot help the observed scalar callbacks. T23 S6 reported
  12.875 versus 11.849 s for the earlier rejected combination.
- Compare protected-mode PIC pairs, IDE polling and PCI sequences.
  Preserve the T20 IRQ boundary and T23 bulk input. Instrument
  rejection causes before modifying the budget. Attribute device and
  Machine costs separately from native re-entry and SDK transfers.
- Retain the [T21 art boundary](M1-T21-display.md#actual-vga-painting)
  (313 ms main art, 532 ms from first VGA, 230 ms shutdown background
  to final). No VGA device-only or scheduling improvement inferred.
- Next batches: scalar and continuation attribution first, then
  device work, scheduling and joint review. Keep CPU per operation,
  mapping checks, frame times, tails and real release gains open.

### External reference

[QEMU v10.0.0 WHPX](https://raw.githubusercontent.com/qemu/qemu/v10.0.0/target/i386/whpx/whpx-all.c)
(GPL-2.0-or-later, inspection only, no copying or adaptation) calls
WHvEmulatorTryIoEmulation in whpx_handle_portio. This is a structural
reference only. PATH, checked Program Files and local Programs, and
the PC110-QEMU comparison tree yielded no qemu-system-i386 or
qemu-system-x86_64 executable. A matched Windows reference with
verified WHPX acceleration remains a prerequisite for measured parity.
All QEMU ratios unmeasured. No TCG substitution or parity claim.

RunOS retains compact build/t24s1-2k.log and build/t24s1-xp.log through
joint review. Removed 25 scratch files (9043557 bytes) after both exits.
Five local disks verified. No production, frozen or ABI changes.
