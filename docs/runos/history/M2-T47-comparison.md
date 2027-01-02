# M2 T47 Single-VP comparison

## S1 measurement contract

Owner approval after e9b277ed61. [Proposal](M2-T47-comparison-proposal.md).
Parallel fixture preparation, serial Windows measurements only.
S1 verifies platforms and disk protection. S2 measures comparable
workloads. S3 traces demonstrated gaps and verifies retained fixes.

| Installed x86 | RunOS WHP | QEMU WHPX | VirtualBox | Workloads |
| --- | --- | --- | --- | --- |
| 2000 SP2 | T46 + S2 | logo stall | welcome then desktop | A through D |
| XP SP3 | T46 + S2 | desktop | desktop | A through D |
| Vista SP2 | T46 + S2 | 0x7B | Basic | A through E |
| 7 SP1 | T46 + S2 | repair / 0x7B | Basic | A through E |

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

### Interpreting the screening

RunOS / VBox integer throughput ratios were 1.39, 1.18, 1.79 and
1.42 using PCnet on XP. RunOS / QEMU XP was 0.96. Single samples
are sensitive to scheduling and RAM first touch. QEMU's 32 MiB XP
optical read took 17.155 s by guest QPC. QMP optical read accounting
grew by only 0.138 s over the surrounding 768 requests. This is
incompatible with charging the full interval to backend service.
The timer discrepancy and intervening emulation prevent a precise
allocation of the remainder.

RunOS NT6 write/read ratios to VBox were 0.43/0.56 and 0.47/0.64.
The first primary write service in board/ide.c deliberately yields
one VP slice before DMA and IRQ. This protects Setup. board/transfer.c
checks the complete PRD table and merges permitted runs. No equivalent
hardware trace on VBox LsiLogic. Do not remove a correctness boundary
on elapsed time alone. XP optical at 0.42 of VBox uses a different
controller. PCscsi signals bus service after each serviced segment.
Count segments before attributing the ratio to interrupts.

VBox sampled host busy percentages during no-input windows were
19.4, 25.0, 21.2 and 16.9. XP QEMU spent 52.14 process CPU seconds
during 59.68 s with no input. Peak worker memory and CPU include
guest activity, differing first boots, display drivers and host
scheduling. Do not treat them as isolated virtualization overhead.

### E. Composition boundary

The [published lifecycle](M2-T46-nested.md#published-lifecycle)
identifies the parent hashes and host conditions. On those installations
T46 WDDM 1.18 at 664 by 521 produced 55.67 Vista / 57.63 Win7 visible
changes/s. Gap p95 / p99 / maximum were 32.521 / 49.308 / 215.416
and 18.832 / 34.080 / 67.347 ms. Input p95 was 47.839 / 36.159 ms.
Reuse for screening only. No new resizing or GPU utilization claim.

VBox 7.0.20 NEM, fresh SP2 and SP1 children, 800 by 600 by 32,
both returned S_OK with composition off and Direct3DCreate9Ex
8876086A. No valid hardware VP, present or timing result followed.
The first Win7 probe required an unavailable CRT import. Relinked
without it before accepting results. Win7 saw the signed Oracle
installer, publisher absent from trusted publishers. Vista could
not find it in the drive scan. No trust changes or driver installation.
[Oracle's WDDM requirement](https://docs.oracle.com/en/virtualization/virtualbox/7.0/user/guestadditions.html)
prevents treating the 3D switch or a Basic desktop as Glass proof.
This is a missing matched reference, not a claim about Oracle's
driver capability. QEMU did not reach NT6 desktop. No comparative
FPS, GPU load, resize, recovery or input ranking. Preserve the
independent 60 Hz target.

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

### Windows verification

One full affected delivery on three lanes against accepted
0e7735caf8. Only RunOS selected. Evidence
run-9ca6830b-65cf-4fd8-9ad2-76b9c2de097f and publication
run-f9936cc7-dc2b-4d84-8c89-6d36f8355e6a. Total 97.725 s including
build 44.172, publication 0.036 and tests 35.515. Gate 1/1,
L2 8/8, L3 21/21. No retries. GCC noted the existing incremental
LTO cache locking limitation. One writer. Published SHA-256:

- nxvm64.exe unchanged
  0c03a3918de7abc6b0d3de7ed15b9bb30f52bd5dfa90f392120f208129d89785
- runoswhp.dll
  9adb8da926583365bdff4c0632128170f067688e9ea5c9f662592af1d1994460
- runos-nat.dll unchanged
  6fb2b39bca934e713a1f05a76a8c2f629460d27446793bd33c73d0d8e523d2c0

### Release network check

The temporary FIFO experiment held six Ethernet frames over the
transfer. XP reached 44.133 MiB/s with a 29.630 ms worst MiB.
Choose eight slots per link to cover the observed burst with a
bounded allocation, not a claim about physical NIC buffer depth.
Each slot holds up to 1518 bytes with a separate length. No extra
copy on the ordinary ready path. Further frames drop at capacity.
The application owns this backlog, not the external transport ABI.

Published Overlay. Elapsed from the probe's own timers. Same test
address and data, one adapter. Result file returned over the test
link after timing. Same media SHA-256 in all four checks.
100 of 100 UDP replies and 4194304 TCP bytes per row.

| Guest | UDP p50 / p95 / p99 / worst ms | TCP MiB/s | Worst MiB ms | Whole probe ms | X to exit s |
| --- | --- | ---: | ---: | ---: | ---: |
| 2000 | 0.493 / 0.854 / 1.411 / 7.746 | 32.43 | 39.74 | 2312 | 0.516 |
| XP | 0.494 / 0.925 / 2.463 / 4.227 | 39.15 | 31.48 | 3974 | 3.310 |
| Vista | 0.696 / 1.919 / 4.280 / 5.306 | 35.78 | 35.01 | 1422 | 6.115 |
| 7 | 0.594 / 1.203 / 4.036 / 7.032 | 43.08 | 34.86 | 1199 | 6.353 |

UDP median fell by 94.9%, 94.8%, 58.6% and 87.8% in table order.
XP TCP rose 17 times. Total probe time there fell 47%. The
integer phase rose from 198 to 233 ms, with median block time
11.36 to 11.55 ms but maximum 17.82 to 25.45. Keep the outlier.
No CPU improvement claim. 2000 TCP fell 7.6% (114 to 123 ms).
Vista TCP initially fell 16.5% (93 to 112 ms).
First Win7 run returned no data following working-set contraction
from 2.4 GiB to about 600 MiB. ACPI exit 5.130 s, disk unchanged.
Retry with slower command entry completed. Cause unconfirmed.
All final images matched the original SHA-256 after shutdown.
No-media cold times and these post-workload exits must stay separate.

Process CPU seconds at the last sample before close were 17.73,
18.56, 43.88, 24.17. The window includes startup and a fixed
pre-probe delay. From approximately 30 to 90 s without input,
process cost was 6.16%, 7.41%, 29.72%, 4.94% of one logical core.
Do not compare these directly with bar-relative idle or treat them
as CPU costs of the individual transfers.

A second Vista release sample returned all 100 echoes at median
0.666 ms, p95 1.043 ms. TCP was 32.85 MiB/s over 121.77 ms.
Write/DVD also fell to 36.38/449.37 MiB/s. Instrumented rerun on
the new sources measured 42.79 MiB/s in 93.48 ms. From the server
request over the following 93.48 ms the trace recorded 2915 arrivals
and 2915 successful deliveries, no queued frames, 876 polls and
63 shared wake callbacks. No trace loss. Different clocks at the
endpoints mean the interval is approximate. This excludes the XP
exhaustion pattern in that trace only. Lower published Vista TCP
samples remain open. Do not replace them with the diagnostic rate.

QEMU XP PCnet follow-up reached a taskbar at 108.650 s with media.
Plug and Play covered Run, zero floppy bytes read, test not started.
Guest shutdown event and exit after ACPI. No usable network sample.
Reference x86 disk digests rechecked. Local evidence archive
t47-s3-comparison/records.json.gz holds 213 entries, 2032616 bytes,
SHA-256 f0eaaa29858a2c758184e932e8dd3e7ce7f7e1325f347e8a62c4c1add5dd85b6.
No VM image or personal machine capture in this archive.

### Eight review gates

Review against e9b277ed61 including temporary experiments and release.
Counts use one plus if, loop, non-default case, ternary and each
short-circuit operator in C, excluding comments and string literals.

1. Network benefit verified above. Do not infer CPU or storage gains
   from the network measurements. Keep failed compatibility samples.
2. Board reset 2 to 2, SCB 15 to 15, receive_frame 6 to 7, new receive
   2 and resume_receive 3. Four additional decisions across these
   functions cover the bounded queue and draining while RU stays
   ready. Wake create/destroy unchanged at 6/5, render_event replaced
   by slice_event at 3, machine_run 46 to 47 (highest). The one extra
   decision distinguishes active routed transport. GPU and network
   tests unchanged at 29 and 3, new backlog test 5 including assertions.
3. Board owns accepted packets per adapter. Machine owns both wait
   registrations and drains them before device service. Transport
   retains no borrowed packet. No new process, thread or module.
4. Production +58/-23, tests +48/-3 lines. DLL +1103 bytes. No
   allocator on packet arrival. Existing filter, descriptor delivery,
   DMA authorization and interrupt reconciliation remain single paths.
   The immediate path and deferred path share failure accounting.
5. No new include, library, public ABI, frozen component or backend
   dependency. Both routed links already share the same wake object.
   No timing callbacks enter the device or network stack.
6. Existing GPU test exercises no pending work, GPU priority, deferred
   deadline and network fallback. BAR integration exercises ordered
   receipt, full queue, missing descriptors, return to service, IRQ,
   abort and reset. Existing checks retained. One full execution.
7. Reused T46 identities and historical measurements. Retained failed
   setup and guest runs separately. Three build lanes, serial VM runs.
   No old product rebuilt.
8. Both adapters use the same RU transitions. Stop, HLT, timer-only
   hosts and GPU completion preserve their prior paths. Dropped frames
   remain possible under sustained exhaustion. No fabricated completions.

## T47 closure

S1 b54fcfdd8f and 63186d839c, S2 1406961f2a, S3 965cf28506.
Review rejected new post-test text in the input tree. Restored the
tested inputs for review 9b03d6f9. The first handoff rejected the
command arguments before commit. With the message quoted as one
argument, run-2f5c670a-7096-4cb7-a4db-b5f85c883cf1 accepted the
reviewed tree and pushed it. This record adds evidence only.

Closed as a comparison with explicit unsupported cells and a verified
RunOS receive fix. No general engine ranking. Keep the Vista TCP
variation, storage, scalar VGA and non-equivalent graphics and boot
paths in the [performance backlog](../proposals/m2-performance-gaps.md#t47-measurement-handoff).
