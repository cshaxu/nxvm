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
