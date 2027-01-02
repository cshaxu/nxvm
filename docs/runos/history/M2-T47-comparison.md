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

### A. Lifecycle

S2 admission 63186d839c. Seconds to taskbar / Start / shutdown.
RunOS reuses T46. VBox uses the WHP NEM worker. QEMU uses WHPX.
Cross-machine device discovery and different video drivers preclude
ranking the first boot as a settled boot. The two daily machines
are outside this ledger.

| x86 | RunOS | VBox no media | QEMU IDE no media |
| --- | --- | --- | --- |
| 2000 | 17.164 / 17.695 / 0.469 | 63.921 / invalid / 1.334 | boot logo |
| XP | 6.887 / 7.367 / 4.365 | 36.192 / 37.001 / 25.997 | 96.670 / 97.353 / 36.519 |
| Vista | 19.804 / 20.398 / 5.876 | 86.555 / 87.458 / 33.446 | see compatibility |
| 7 | 15.727 / 16.372 / 3.675 | 67.134 / 68.311 / 7.791 | repair |

Keep the short 2000 exit flagged. VBox 2000 showed welcome at
67.492, not Start. Next boot with media reached Start at 67.948.
XP PCnet replaced the unreachable VBox Intel endpoint. Second boot
with media reached Start at 41.437 and closed in 7.162. DHCP activity
after the first button complicates attributing the first shutdown.
VBox 7 with media reached Start at 71.106 and closed in 6.384.
QEMU XP second boot showed a hardware wizard. Fresh child with media
reached Start at 104.808. These are separate compatibility observations.

### B through D. Guest screening

One sample per row. Integer in million iterations/s, first write
in MiB/s, random in ms, write/read/DVD and TCP in MiB/s, UDP median
in ms. Idle is a percentage of one logical processor from bar plus
20 to plus 80 s with no synthetic input. Background activity remains.

| Platform | OS | Integer | First write | Random | Write | Read | DVD | UDP | TCP | Idle |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| RunOS | 2000 | 379.55 | 2975 | 37.76 | 92.01 | 335.36 | 21.97 | 9.65 | 35.10 | 5.39 |
| RunOS | XP | 338.39 | 1037 | 48.57 | 72.52 | 205.14 | 11.01 | 9.53 | 2.30 | 8.18 |
| RunOS | Vista | 316.65 | 1953 | 37.68 | 51.14 | 266.85 | 593.61 | 1.68 | 42.84 | 34.95 |
| RunOS | 7 | 301.46 | 1710 | 35.56 | 77.27 | 254.29 | 603.30 | 4.86 | 37.40 | 4.97 |
| VBox | 2000 | 273.87 | 2067 | 52.97 | 42.09 | 40.74 | 20.08 | 1.74 | 7.53 | 63.0 |
| VBox | XP | 287.66 | 236 | 57.07 | 37.42 | 44.39 | 26.13 | 4.43 | 2.56 | 47.8 |
| VBox | Vista | 176.60 | 377 | 59.75 | 119.49 | 479.53 | missing | 0.52 | 23.79 | 96.1 |
| VBox | 7 | 212.09 | 246 | 71.50 | 164.83 | 394.66 | 73.12 | 0.73 | 23.20 | 21.0 |
| QEMU | XP | 352.92 | 2395 | 42.66 | 1.61 | 1.62 | 1.87 | offline | offline | 87.36 |

RunOS 2000 idle from first attempt, covered display prevented result
capture. Discard the contaminated capture attempt. Return the verified
result after measurement on the private endpoint. Vista RunOS successive
10 s CPU percentages were 10.5, 19.2, 60.5, 72.6, 32.9 and 12.5.
VBox peak worker MiB 2405, 2405, 2410 and 2434. NEM port exits
550338, 390194, 651784 and 77679 over whole runs of different duration.
No per-test inference from whole-process counters.

All reported integer and random checks passed. The QEMU XP timer
measured 58.181 s against 47.538 s tick time. Keep this discrepancy
visible. Other rows agreed within 6 ms. The XP Intel endpoints
returned 10065 on both reference platforms. VBox Vista reported
error 2 opening the test file despite a registered optical LUN.
Different storage adapters and differencing implementations matter.
The 2000 and XP RunOS PCscsi path and NT6 LSI path do not measure
the same command and interrupt workload.

### S2 screening

QEMU 2000 stayed on its animated boot screen with 12212 reads,
6252544 bytes. XP ran. Vista stopped at 0x7B on IDE. Windows 7
reset into recovery on IDE. LSI SAS 1068 produced 0x7B with status
C0000034 on both NT6 systems. Do not equate it with VBox LsiLogic.
No repair, driver policy change or TCG substitution. QMP cleanup
of failed children is not a normal shutdown measurement.

XP follow-up repeated the UDP and optical deficits at 8.941 ms
and 11.647 MiB/s. A temporary active-slice wake probe reduced UDP
to 0.511 ms. S3 must qualify the actual build. Keep TCP receive
exhaustion, storage, PIO, display and compatibility separate.
No repository product edits in S1 or S2.

## S3 attribution

Admission 1406961f2a. Owner explicitly supports immediate fixes
where verified. Retain the 1 VP, 2 GiB, Overlay and NAT contract.
No old release reruns. Separate experimental code and published
measurements. Require a clean transfer, normal exit, stable parent
digest and a repeatable reduction of the measured network delay.
Use the same 100 echoes and 4 MiB stream. Keep slow chunks even
if the median improves. Reject changes that trade away correctness.

### Legacy device pairs

Two independent 16-bit runs per backend. Guest TSC calibrated over
eight BIOS ticks. Nanoseconds per operation. All scalar readback and
repeat-fill checks passed. Timing includes guest loop and intercepts.

| Backend | IN 3DA | A000 write | A000 read | REP STOSW |
| --- | ---: | ---: | ---: | ---: |
| RunOS | 13459 / 14374 | 1049 / 996 | 14232 / 14698 | 79.86 / 80.72 |
| VBox | 944 / 900 | 1118 / 1026 | 1326 / 1212 | 650.56 / 540.71 |
| QEMU | 33630 / 30957 | 1.05 / 1.02 | 1.28 / 1.02 | 0.93 / 0.55 |

131072 status reads and 256000 words per memory operation in mode
13h. Blank samples were 558 / 553 on RunOS and 65536 in both runs
on both references. Compare cost, not identical retrace semantics.
RunOS routes the aperture to the planar VGA device. QEMU exposes
a [chain-four alias](https://github.com/qemu/qemu/blob/master/hw/display/vga.c)
under restricted masks. Rates are consistent with direct access,
not proof of the exact mapping in this binary. Do not bypass latches,
plane masks or bank changes. These timings do not describe WDDM.

### Network timeline

Under XP the routed adapter polls Winsock after each slice. HLT
already waits for socket readiness. The busy VP previously listened
only for the timer and GPU. In 100 traced exchanges every host
response occurred during VP execution. Median transmit to server
was 253 us and server to send callback 183 us. Send callback to
board receive was 7648 us median, 9742 us p95. First frame interrupt
acknowledgement followed in 315 us median. Send completion is not an
arrival timestamp and may trail the receive callback.

Reusing the available device wait reduced the callback-to-receive
interval to 41 / 199 us median / p95. Both traces retained every
event. The first MiB still took 1431 / 1331 ms. Four inbound frames
arrived with the receive unit out of resources in each trace. Gaps
between large frames reached 1215 / 1191 ms despite 233 / 249 polls.
This rules out a single long VP wait for that gap. No TCP sequence
evidence was collected to label individual retransmissions.
