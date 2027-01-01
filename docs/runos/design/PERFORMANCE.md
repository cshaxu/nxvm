# Execution and performance

## Full-speed policy

Use the desktop's existing DPI context for launches, diagnostics and
acceptance. Keep window coordinates and capture in the same units.
Record guest resolution, logical client size and physical output
separately. A scaled 720p desktop on a 1080p panel measures 720p work.

Run guest computation without emulating a historical MHz limit. Guest time
tracks elapsed unpaused time at a normal rate. Do not add mechanical seek,
rotation or bus wait delays solely for historical fidelity. Preserve register
transitions, interrupt latching, controller completion and guest-visible
timer behavior. No speed UI or implicit Turbo mode.

Keep three quantities separate. A host service budget requests a wakeup.
Executor service ticks measure work inside the call. Guest time also needs
an explicit policy for waits outside the call. Only Machine advances devices.

| Boundary | Required behavior |
| --- | --- |
| Enter | Process pending control and due events. Derive the next wake from board deadlines and a bounded control interval. Avoid an instruction budget for WHP. |
| Exit | Complete the operand and account for measured service once. Recompute deadlines after writes that change them. A zero-tick return is valid. Never charge a requested budget as elapsed time. |
| Idle | HLT waits for a deliverable event or control. Account for idle time once, outside measured service. Respect masked HLT, NMI and reset. Never spin on a pending masked IRQ. |
| Late delivery | Reconcile elapsed time and overdue edges using device-specific latch and coalescing semantics. Preserve fractional remainders. Do not equate cancellation latency with a guest deadline. |
| Pause and resume | Freeze guest progress during user pause. Rebase the host anchor on resume. Test suspend and host scheduling gaps separately. |
| Present | Decouple display publication from VP execution. Target 60 Hz presentation initially. Drop obsolete presentations while retaining authoritative video state. |

## Optimization order

1. Reuse stable direct RAM and read-only ROM mappings. Count actual remaps
   separately from revision checks. Keep watched, aliased and VGA device
   accesses observable. Invalidate affected mappings before the next entry.
2. Measure port exits, REP operand counts and timer arm/drain costs. Keep
   current per-exit return and callback lifetime guarantees until a shared
   change proves equivalent ordering under cancellation and reset.
3. Measure I/O commands, host reads/writes, flushes and bytes separately.
   Coalesce only within valid command and durability boundaries. PCI IDE
   DMA is a later transport for the same media provider.
4. Measure display conversion and presentation independently. A linear
   framebuffer helps only when the active guest driver actually uses it.

## Task measurements

Use the [shared measurements](../../rules/EXECUTION.md#task-performance)
at numbered T closure. Start with launch through the verified
RAM signature and HLT. Add exits per operand, bytes per second, idle CPU,
wake latency or frame time for the implemented paths.
For changed workloads remeasure the common subset. Repeat noisy
comparisons only within the declared budget. Keep diagnostic counters
separate from release timings.

## Evidence at every milestone

Use the same host, build settings, guest inputs, firmware hashes and
observable endpoint. Separate cold and warm starts. Report repeated samples,
median and spread. Compare uninstrumented release runs with counters off
before attributing gains. Never combine historical standard-speed scores
and unrestricted throughput in one ranking.

### NT 6.x memory profiles

All NT 6.x test plans may select 2 GiB or 4 GiB of installed RAM.
Use 2 GiB as the reference for Vista and Windows 7 x86. One profile
per workload suffices. Keep RAM fixed within a comparison, including
cold starts before and after learning. Label older 1 GiB observations
separately. Record configured RAM, firmware usable ranges and Windows
visible memory. Compare boot CPU and wall time, paging, desktop
responsiveness and shutdown under equivalent conditions.

The board supports 1024, 2048 and 4096 MiB. For 4 GiB,
verify the PCI aperture, framebuffer BARs, ACPI resources, BIOS memory
map and DMA limits together. Demonstrate more usable RAM in the guest.
[Windows x86 client limits](https://learn.microsoft.com/en-us/windows/win32/memory/memory-limits-for-windows-releases#how-graphics-cards-and-other-devices-affect-memory-limits)
exclude RAM remapped above 4 GiB. Report reserved space separately.
No memory choice requires a second installation or changes product defaults.

### Installed Windows cold boot and shutdown

For subsequent RunOS installed-system performance measurements use the
system VHD in Overlay with **no mounted host optical media and one Intel
adapter in network=nat**. Check actual host mounts and NAT availability.
Record any physical drive still enumerated. Do not silently substitute an
isolated link, a missing NIC or a mounted DVD. Keep the normal boot path,
graphics and automatic logon. No diagnostic floppy. This measurement rule
does not change product defaults, network isolation requirements for
other tests, or optical, installation and network acceptance coverage.

Run one visible release guest at a time. Measure from process creation to
taskbar and first verified Start menu frame after Ctrl+Esc. Dismiss Start.
Send window close 20 seconds after taskbar. Report the actual close time,
close to normal process exit and total. List other dwell times, media,
network and boot orders separately. Exclude occluded or unrelated frames
from timing and disclose the failed attempt. Keep the selected controller,
guest disk version and release identity alongside the result.

Record the XP ShellHWDetection load group before comparing boots.
A clean Setup keeps its original service configuration. Measure it
before any tuning. The [S6 installed image](../history/M2-T38-startup.md#s6-installed-xp-follow-up)
used PlugPlay instead of ShellSvcGroup, with automatic startup and
RpcSs unchanged. This is optional guest tuning, never a RunOS default
or a guarantee of service order. Keep fresh-install and tuned results
separate. Recheck network and shell operation for any new image.

M2 Td S3 observations on release 45a31823511a9816a1b890c8a11352ae8b6990e317c6513c2d2d5bcd83512c8f
with [T37 installed disks](../history/M2-T37-network.md#network-and-persistence).
One valid sample each, seconds, no median or speedup guarantee. PCscsi on NT5,
LSI on Vista RTM. Windowed 664 by 521, about 25 ms polling. Default boot
order. X to exit excludes the desktop dwell.

| Installed guest | Taskbar | Start | X | X to exit | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 SP2 | 14.301 | 14.396 | 34.308 | 0.261 | 34.570 |
| XP SP3 | 9.306 | 9.432 | 29.333 | 4.114 | 33.447 |
| Vista RTM | 16.715 | 17.034 | 36.725 | 4.927 | 41.651 |

With GRMSXVOL_CN_DVD present, same NAT and default boot order,
Start took 21.299, 16.547 and 20.395 s respectively. Keeping the DVD
and selecting HDD first gave 16.910, 12.490 and 16.034 s. Two XP
captures (no DVD and HDD first) missed the menu due to occlusion and
were replaced. HDD first and subsequent diagnostics used client
PrintWindow instead of screen pixels. The first graphics window
appeared about four seconds later with DVD first across all three.
The remaining NT5 gap is consistent with the prior SCSI reset trace.
No attribution to exact driver wait time from elapsed time alone.

Diagnostic only, seconds to Start / seconds from X to exit, same order
of guests. No optical change during the tabulated observations.

| Media and network | 2000 | XP | Vista |
| --- | ---: | ---: | ---: |
| No DVD, isolated | 13.243 / 0.258 | 9.352 / 4.131 | 15.060 / 5.082 |
| No DVD, no adapter | 12.565 / 0.278 | 6.968 / 4.121 | 13.813 / 38.606 |
| DVD, NAT | 21.299 / 0.457 | 16.547 / 5.079 | 20.395 / 6.870 |
| DVD, HDD first, NAT | 16.910 / 0.282 | 12.490 / 4.119 | 16.034 / 5.662 |
| DVD, isolated | 21.145 / 0.316 | 17.209 / 5.127 | 18.701 / 5.479 |
| DVD, no adapter | 20.402 / 0.318 | 13.820 / 4.135 | 19.781 / 36.457 |

First Vista no-adapter observation 13.508 / 39.081 included host DVD
restoration during shutdown. The table uses a separate all-unmounted run.
Do not optimize Vista startup by removing its NIC.

### Workload measurements

| Workload | Record alongside elapsed time and host CPU time |
| --- | --- |
| Reset to POST, firmware disk read and first prompt | Guest markers, disk bytes, VP entries, exits by reason, IRQs and map changes |
| Integer and memory loop, IN/OUT and REP I/O | Verified result, work units, bytes per exit, host time in timer and completion paths |
| Idle and sustained computation | Guest clock drift against host active time, wake count, input and stop latency, pending interrupts |
| Text and graphics | Reference image or cell hash, produced and presented frames, input response, MMIO exits |
| Disk persistence | Readback hash after reset and process restart, footer integrity and error behavior |

A faster result with lost IRQs, drift, incorrect pixels, lost input or
different persisted bytes fails. Set numeric budgets after obtaining a
repeatable baseline. Keep separate baselines for RunOS and
[historical products](../../nxvm/etc/evidence/t598-s2.md).

## Evidence carried into M0

- [Timer lifetime](../../nxvm/etc/evidence/t595-s10.md) permits reuse
  across exits. Test expiry and cancellation through VP recreation.
  A 1 ms control cap does not imply 1 ms delivery precision.
- [T598](../../nxvm/etc/evidence/t598-s2.md) measured a 35.73% paired
  median reduction for 40000 checked real-mode text reads. The gain
  removed redundant translations. There were still 4096 exits for
  4096 device reads in the Board probe. Scalar polls and HLT remain
  risks. HLT consumed 93.94% of one logical CPU in that product test.
  Measure idle and busy control response before committing to firmware.
- [T599](../../nxvm/etc/evidence/t599-s1.md) verified visible 640x480x32
  guest pixels and nine host-side mode combinations. The mapped pass
  avoided all 4096 store exits. At 1080p a cursor update converted
  1024 pixels but commit still cost about 1.05 ms. Full redraw conversion
  rose 1.1%. Queue-to-Window ACK p95 fell from 1.444 to 0.900 ms.
  Measure actual paint separately. None of these figures is a RunOS SLA.

## Qualification gates

In M0 collect synthetic compute, sequential and random RAM, time drift,
busy stop, masked halt, IRQ and NMI wake baselines. Add POST and reset
markers with firmware. Record the host, power policy and loaded profile.
Set repeat count, noise rule, useful improvement, regression thresholds
and response limits before comparing candidates.

In M1 repeat the controls on the complete DOS machine before NT work.
Add scalar polling, REP INS/OUTS, IDE PIO command, sector and flush
counts, VGA text and graphics, candidate LFB, frame consumption and
actual paint. Record wall and CPU time, throughput, exits by reason,
idle occupancy and median, p95 and maximum response. Compare identical
guest work serially, alternate order after warmup and retain failures.
Report absent LFB support explicitly. VGA remains required.

In M1 measure Windows 2000 and XP separately against each installation's
own baseline. Verify complete XP installation and desktop operation before
the paired performance study. Apply the same controls per guest profile
in M2 and M3 and to packaged builds in M4.
Separate driver takeover, sustained workload, application response,
clock drift, persistence and shutdown. An unexplained regression or
inconclusive comparison cannot establish acceptance.

## M1 performance acceptance after T12

Apply the following checks to the eleven [M1 candidates](ROADMAP.md#m1-after-t12)
in queue order. Reuse valid functional measurements at each T exit. Establish
a baseline on the first working path and compare each subsequent hardware
change before moving on. Keep the cumulative audit at T closure. The owner
admits each T separately.

### Per-task evidence

1. **[T13 bounded MMIO and graphical boot](../history/M1-T16-display-proposal.md#t13-bounded-mmio-and-graphical-boot).** Run the [VGA trials](#vga-access-trials).
   Target at least 80% fewer memory exits and 3× matched interval
   throughput as intermediate milestones. Retain the 5×/10× correct
   operand challenges. Verify event ordering and restart independently.
2. **[T14 board timing and host wake latency](../history/M1-T16-display-proposal.md#t14-board-timing-and-host-wake-latency).** Use [A/B/C definitions](../etc/m1-vga-access.md#method-and-scope) on accepted MMIO, keep SDK controls
   and measure D only for residual backlog. Require zero synthetic
   refresh grants on the selected profile. Challenge fewer than 1000
   advances/s at idle, below 5% CPU as an intermediate milestone and
   below 1% as stretch. Keep the M1 2% target. Compare login and desktop
   separately. Require no sustained debt growth or unexplained active
   regression. Report wake requests, actual blocking, overshoot, IRQ
   latency and control tails under load and during idle.
3. **[T15 short accesses and device I/O](../history/M1-T16-display-proposal.md#t15-short-accesses-and-device-io).** Count useful work, misses, exits, translations and
   device time by access family. Include short regressions, mixed I/O,
   strings and scrolling. Require exact partial completion and a matched
   benefit for each promoted path.
4. **[T16 display and interactive workloads](../history/M1-T16-display-proposal.md#t16-display-and-interactive-workloads).** Separate guest drawing, conversion, publication and
   host paint. Pair clean, sparse, dense, movement and text workloads.
   Report CPU, frame and input tails, lost updates and mapping costs.
   Recheck the four changes together before interrupt hardware and
   repeat the legacy checks after later hardware changes.
5. **Interrupts and timers.** Profile the retained PIC path first. Separate
   PIT channel 0 and IRQ0, PIT channel 1 and DRAM refresh, port 61h reads,
   RTC, APIC timer and device deadlines. Count internal events, VP entries,
   exits by reason, HLT wakeups, delivered and acknowledged interrupts per
   active second. Attribute CPU to deadline scans, overdue work, timer
   arm/cancel/drain and VP service. Compare idle and busy operation under
   the same HAL where possible. Verify masking, EOI, IRQ ordering, NMI,
   drift, input and reset tails. Record legacy and APIC results separately.
6. **ACPI and power.** Trace HLT to the actual wake source. Measure blocked
   time, unnecessary wakes, SCI and PM timer traffic, host CPU and control
   latency before and after power changes. Test idle, sustained load,
   masked HLT, pause/resume, reset and S5. Confirm bounded wake and no
   spin, stale callback or double accounting after cancellation. Carry
   XP-specific HAL verification forward explicitly until XP runs.
7. **XP installation and desktop.** Verify Setup, cold boot, HAL, ACPI,
   interrupt routing, real DMA and display driver takeover first. Record
   first usable desktop, steady idle, input, sustained I/O and shutdown
   baselines. Rerun the existing Windows 2000 controls. Separate elapsed
   time in guest services from VP, device and host waits. Keep unlike
   HALs, driver sets and guest workloads in separate series.
8. **[WHP I/O and VGA execution](../proposals/m1-whp-io-vga.md).** Measure exits and scalar cost per operand, continuation length and stop reasons,
   VGA callback time and Machine scheduling cost separately. Check identical work,
   register results, side effects, IRQ timing, fallback and full frame output.
   Time boot and shutdown painting separately from desktop readiness on each guest.
   Require a measured gain on real guest work without regressions.
9. **[Native device performance](../history/M1-T26-devices-proposal.md).**
   Prove the loaded driver and effective device path on each guest.
   Compare equal pixel work, GDI fills and copies, text scrolling,
   window motion and mode changes. Report distinct paints/s, frame
   p95/p99, input-to-paint p95, CPU, exits and bytes copied. Separate
   fallback and RunVBE controls. Recheck IDE throughput, IRQ service,
   input tails and idle during and after mixed work. Keep the display,
   input and idle [challenges](#challenge-scorecard) for each guest.
10. **Windows 2000 and XP optimization.** Rank measured costs per guest.
   Include register synchronization and GPA checks, port/MMIO exits,
   VHD transfers, copies and flushes, dirty detection, frame exchange
   and paint. Change one cause at a time. Retain a change only after
   matched release trials show useful gains and pass correctness and
   regression gates. Record failed candidates and unresolved costs.
11. **M1 acceptance.** Reconcile the complete scorecard on the delivered
   profiles with DOS, Windows 2000 and XP controls. Recheck stability,
   clock drift, suspend or scheduling gaps, resets, shutdown and disk
   persistence. Report before/after results, known limits and remaining
   work with the eight-gate review.

### VGA access trials

Use the [VGA proposal](../history/M1-T16-display-proposal.md) and the shared
protocol below. Pair stock logo and /NOGUIBOOT on the same installed
profile. Keep boot menu delay fixed. Measure first captured frame to
matched login and launch to login separately. Record logo appearance,
animation progress, linear takeover, desktop, device reset and final
safe power-off paint. Timeouts are incomplete runs. Keep diagnostic
sampling out of release comparisons.

| Challenge | Target | Stretch |
| --- | ---: | ---: |
| Median graphical boot, first captured frame to matched login | ≤30 s | ≤15 s |
| Median paired overhead, graphical minus /NOGUIBOOT on that interval | ≤5 s | ≤2 s |
| Correct VGA MMIO operands/s vs T13 S1 on identical work | ≥5× | ≥10× |
| Display handoff to complete final power-off frame | ≤3 s | ≤1 s |

Require correct visible animation and final pixels. Record CPU, wall,
VP service, MMIO and port exit counts, register and translation calls,
device time, mapping churn, IRQ progress, guest clock debt and paint.
Report each phase separately. Compare the same operand trace and
verified final state. Report whole-guest gains only from release trials.
Keep the M1 boot scorecard below on its original profile.

### Timing and scheduling constraints

Distinguish internal refresh or counter transitions from externally visible
deadlines. Only evaluate computing state on demand if reads, latch edges,
DMA arbitration, interrupt delivery and ordering remain equivalent.
Attribute waits to the actual blocking path. Measure clock debt and wake
lateness under delayed host scheduling. Preserve bounded control service.
Never skip guest instructions, suppress observable events, cache side-effecting
reads or advance guest time while paused. Keep RunOS policy out of generic
Core and preserve historical Soft timing and all frozen trees.

### T25 release measurements

Use the current published executable, installed SP2 and XP SP3 under
Overlay, normal animation, unchanged services and automatic login.
Record hashes, HAL, guest mode, host DPI, work area, drivers, timer
policy and capture uncertainty. Time launch, logo, linear takeover,
taskbar, first input, visibly open Start, menu close, confirmation,
last correct shutdown frame, guest power request, Machine stop and
process exit separately. Report launch to Start, confirmation to S5,
cleanup and total launch to exit including dwell. Keep APM, safe halt
and ACPI S5 distinct. Do not subtract actual guest stalls.

For both systems compare early (8 s) and settled (30 s) after first
menu close before opening shutdown. Use the same release, not a rebuilt
control. Report actual confirmation times and any unequal conditions.
Trace guest tick advance, PIT/PIC deadlines, NtmsSvc state, I/O and VP
waits. [T23 S14](../history/M1-T23-xp.md#s14-automatic-service-shutdown)
and [S15](../history/M1-T23-xp.md#s15-guest-clock-delivery) distinguish
service lifetime from delayed guest ticks. [S8](../history/M1-T25-native.md#s8-standard-display)
historical Start/S5 minima in seconds remain XP 6.453/4.156 and SP2
10.593/20.718. Record different HAL, installation, mode and dwell.
No speedup claim from changing when shutdown is requested.

For each guest time drag release, maximize, restore, repeated changes,
DPI changes and fullscreen transitions through viewport publication,
guest notification, mode acknowledgement, actual pitch and resolution,
first correct complete visible frame and working pointer. Record p50,
p95, max, sample count, failures, stale or intermediate requests,
CPU, exits and dropped frames per operation. Predeclare sample counts
and timing method. Flag inadequate tail samples. Do not infer completion
from a single pixel or host size. Verify no guest resize while dragging,
last request wins, no clipping and unchanged Fixed behavior. Keep the
existing input and display scorecard separate.

### Challenge scorecard

These are optimization targets. Measurement and disposition are required.
Record each applicable target as met, missed or inconclusive with the
workload, evidence and next action. A miss alone does not redefine the
functional gate. Missing or inconclusive required evidence, incorrect
behavior and unexplained regressions still block acceptance.

| Measure | Target and measurement boundary |
| --- | --- |
| Windows 2000 boot | Median at most 8 s, stretch 5 s, first captured frame to matched login on the T12 profile. Also report launch to login, sampling uncertainty and login to usable desktop separately. |
| Idle CPU | At most 2% of one logical CPU per Windows profile. Measure stable login and signed-in desktop separately. Use 100 times process user plus kernel CPU delta divided by unpaused wall time. Record wake sources and visible activity. |
| Interactive input | Keyboard and pointer p95 at most 30 ms each from host input to the first correct visible paint. Separate injection, guest handling and presentation. |
| Controls | Pause and resume p95 at most 20 ms each from request to confirmed state under idle and load. Check guest progress and time continuity independently. |
| Display | Zero unchanged frame submissions after settling. Demonstrate 60 distinct painted frames/s on a declared 60 Hz capable dynamic workload. Record mode, changed pixels, dropped frames and frame-time tails. |
| Compute and RAM | Approach a minimal native WHP reference on identical checked integer and sequential/random RAM work. Report throughput ratios and set a numeric tolerance before trials. |
| Sustained operation | No sustained resource growth or accumulating guest clock drift. Declare duration, sample cadence, drift tolerance and memory/handle bounds in advance. |

Use the [shared protocol](../../rules/EXECUTION.md#task-performance).
Predeclare warmup, independent samples, tail sample counts, timing precision,
noise, regression thresholds and a finite retry budget. Require adequate
resolution for each latency claim. Keep diagnostic counters separate from
release measurements. The [T11 login idle](../history/M1-T11-display.md)
17.08% and [T12 boot](../history/M1-T12-ide.md) 15.538 s medians are
historical observations on different builds. Remeasure both on the current
profile before attributing gains. Do not infer desktop or XP speed from them.
