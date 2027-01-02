# M2 T47 Single-VP comparison

## S1 measurement contract

Owner approval after e9b277ed61. [Proposal](../proposals/m2-vm-comparison.md).
Parallel fixture preparation, serial Windows measurements only.
S1 verifies platforms and disk protection. S2 measures comparable
workloads. S3 traces demonstrated gaps and verifies retained fixes.

| Installed x86 | RunOS WHP | QEMU WHPX | VirtualBox | Workloads |
| --- | --- | --- | --- | --- |
| 2000 SP2 | T46 reference | Pending | Pending | A through D |
| XP SP3 | T46 reference | Pending | Pending | A through D |
| Vista SP2 | T46 reference | Pending | Pending | A through E |
| 7 SP1 | T46 reference | Pending | Pending | A through E |

One VP, 2048 MiB, NAT, same parent by SHA-256, ambient DPI.
Keep device discovery separate from settled runs. Check real engine
and record unsupported modes. No hidden fallback or guest tuning.

- A. No optical media. Process creation to taskbar and first visible
  Start after Ctrl+Esc. Power button at bar plus 20 s to process exit.
  Separate setup, failed boot, different control signals and shutdown.
- B. Identical guest CPU and RAM work with result validation. Record
  timer source and work units. Separate I/O and memory intercepts.
- C. Match storage content, cache state, transfer length and endpoints
  before comparing disk, optical or network. Keep DMA modes explicit.
- D. Process CPU seconds per idle minute and loaded window, working set,
  host load, stability, recovery and clock uncertainty.
- E. Hardware composition, matched overlapping motion at requested
  60 Hz for 76 seconds, central 60 s visible changes, 60 input samples,
  resize to complete redraw. Retain p95, p99 and worst gaps.

One first-run compatibility screen per combination. Use one qualified
cold launch per cell for screening. Require a second independent
matched sample for a suspected deficit above 10 percent before causal
claims. Do not rank incomparable cases or compute tails from single
launches. Preserve raw logs, failures and protected disk digests.

## S1 fixtures

Admission b54fcfdd8f. Windows 11 Pro, Ryzen AI 9 HX 370.
RunOS host, backend, network module, firmware and four disk digests
matched [T46](M2-T46-nested.md#published-lifecycle). Reuse the
published lifecycle and Glass samples. Never combine the two workloads.
Temporary host fixtures run on a private desktop. Reference platforms
hold a deny-write and deny-delete handle on the fixed parent. Use one
fresh differencing child at a time. Recheck the digest after disposal.

- [QEMU Windows distribution](https://www.qemu.org/download/#windows)
  11.2.0 v11.2.0-12142-g6a538989ad, GPLv2 distribution, local binary
  use only. Verified the publisher SHA-512 for the 20261218 package.
  Use WHPX only, i440FX, PIIX3, IDE, 82557C, standard VGA, QMP.
  Keep default protective settings. Record the
  [legacy VGA limitation](https://www.qemu.org/docs/master/system/whpx.html#guests-using-legacy-vga-modes).
  XP first showed the desktop background near the 95 s deadline.
  The menu was not confirmed. Discard the QMP quit as a shutdown
  result. Retain the initial register 2095 warning. Allow up to
  240 s for a valid start. No TCG substitution.
- Installed Oracle VirtualBox 7.0.20 r163906, local use only,
  isolated configuration, immutable parent, differencing reset
  disabled between paired boots. NT5 IDE, NT6 LsiLogic, NAT.
  Two setup attempts stopped before launch at the private service
  check. Verify the log home and serialize service use. Vista SP2
  reported NEM and a WHP partition. No guest additions on the parent.

Vista 800 by 600 Basic first bar / menu / power to exit were
97.556 / 98.972 / 14.317 s. Same child after shutdown gave
86.555 / 87.458 / 33.446 s. Both Start images verified.
On the second VBox clock the interval from 640 by 480 at 9.508 s
to 800 by 600 at 65.840 s accounted for 56.332 s. These are display
transitions, not GPU busy time. The image capture CLI adds hundreds
of milliseconds. Do not compare it as input latency. Launcher CPU
is invalid for the separate worker. Retain the two different exits.

## S2 work units

Common x86 program from a read-only floppy for all four installations.
Keep the no-media lifecycle separate. Sample 16 integer blocks of
4194304 iterations, 128 MiB of verified RAM, 4194304 random reads,
32 MiB unbuffered temporary write and read on the child, 32 MiB
optical file, 100 UDP echoes and 4 MiB TCP on the host-only test
endpoint. No external traffic target. A file just written into
the differencing layer does not measure cold parent reads.
Reject failed checksums and unsupported endpoints per metric.
Keep timer deltas against GetTickCount. Measure the device probe
outside Windows and never attribute its rates to all Windows drivers.
