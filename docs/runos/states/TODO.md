# Unplanned debt

[Queue](QUEUE.md) owns planned acceptance. Revisit these only with a concrete caller.

## T45 residual risks

- Windows 2000 returned 0.501 s after X in [P3](../history/M2-T45-single-vp.md#s8-p3-published-lifecycle-observations).
  Owner accepts this known issue without remediation. No shutdown speed credit.
- Preserve S3 through S5 reset and startup failures and the
  [S8 parallel failures](../history/M2-T45-single-vp.md#s8-p28-release).
  The two-job pass does not explain status 7 or prove eight-job reliability.
  If repeated, capture the first failed WHP operation, host commit headroom,
  overlapping starts and reset phase. Route to RunOS lifecycle review
  before [combined acceptance](../proposals/m2-acceptance.md).
- The [gap ledger](../proposals/m2-performance-gaps.md) owns execution
  ratios, guest dispatch, Vista stalls and shutdown, idle CPU, clock
  outliers, input, redraw and frame tails. Retain the original samples.
  The queued RAM investigation does not yet establish their cause.

## Other unplanned debt

- **Windows logo keys.** [Win7 Flip 3D](../history/M2-T43-composition.md#s3-p55-desktop-restart-and-shell-switching) works via the shell shortcut. The shared keyboard mapper accepts raw scans through 0x58 and lacks logical Windows and Menu keys. The keyboard translation table also lacks their Set 2 codes. Qualify make and break for both logo keys and Menu on a modern keyboard, preserving older keyboard models. Do not count synthetic Windows+Tab as verified.

- **T41 baseline.** [T41 acceptance](../history/M2-T41-wddm.md#s9-disposition) records Vista early X at 22.113 s and bar +20 s at 10.190–10.303 s. Preserve the 4.903 s settled sample separately. [T44](../proposals/m2-glass.md#t41-follow-up) owns attribution and resize completion. T42 retains the HAL and earlier application failures.

- **T40 single-VP Windows 7 SP1.** [S11](../history/M2-T40-performance.md#t40-closure) accepted 13.075–15.507 s at the 4 GiB setting against 10 s. Clean and learned cold starts on a fresh installation remain unverified. Revisit with an authorized target. Preserve the installed profile and normal learning. Track shutdown spread separately.

- **T39 inbox resolution.** [Clean Setup](../history/M2-T39-win7.md#t39-closure)
  selected 800x600x32 even with a valid 1024x768 preferred timing.
  Standard VGA can switch manually. Revisit automatic selection only
  on new driver or firmware evidence. Keep the first desktop separate
  from RunVBE and RunGuest resize results.

- **T38 single-VP residuals.** [S8 disposition](../history/M2-T38-startup.md#s8-final-disposition).
  Preserve 2000 11.6673 s and Vista 16.2752 s as observations, not
  targets. Correlate 2000 PnP and WINMM waits with shell activation.
  Separate Vista scheduling, input and panel fill from service waits.
  XP ShellHWDetection ordering belongs to the installed disk only.
  Revisit fresh installation and variance separately. No dual-VP
  result retires these gaps. If a resize is abandoned after dropping
  scanout, verify cancellation before releasing the last retained frame.
- **T38 installed startup.** [No-disc NAT release](../history/M2-T38-startup.md#s5-results)
  missed 10/7/10 s. Trace NT5 pre-register time (7.336/4.286 s in S3),
  guest wake sites between PHY queries, XP shell variance and Vista
  service, disk and VP scheduling against ARP and Explorer on the same
  clock. Recheck Vista exit spread. Neither observed address probes
  nor silent intervals establish blocking. Do not shorten guest delays.
- **T37 network limits.** [Measurements](../history/M2-T37-network.md#release-observations)
  cover installed x86 systems and local IPv4 sockets. Before extending
  beyond explicit source binding, exercise simultaneous guests, second
  outbound route, host loss and reconnect, backlog, long flows, CPU and
  latency tails. [S10](../history/M2-T37-network.md#cold-timings) measured cold Start after persistent PnP.
  Retain slower XP and Vista Start observations alongside the T38 findings.
- **T36 accepted performance gaps.** [Closure](../history/M2-T36-vista.md#t36-closure)
  accepts current results without XP parity. On next network or storage
  change record media, driver state, cold Start, X dwell and exit together.
  XP 14.071/5.027 s with DVD and 10.533/4.035 s after detach versus
  7.006 s Start before device persistence. Separate the RTL8139 driver
  sleep, address probing and SCSI reset interval. Keep installed devices.
  Vista RTM with DVD 17.686/5.671 s. S47 14.478/5.576 s was not matched.
  Retain S36 slow post-recovery exit and the Win2000 SP2 variance below.
- **T36 display and interaction.** S1 observed inbox 800x600x32, not an
  automatic higher resolution guarantee. S36 covers 640x480 recovery,
  not Safe Mode. For the next display qualification check clean defaults,
  final pixels after resize, real input and idle against S3–S5 goals
  (80 ms resize, 30 ms menu, 2% of one core). S30 measured a taskbar
  marker. S47 login retry tested in Overlay only. Do not assume persistent
  deployment. Keep host and ReadyBoot tuning separate.
- **T36 intermittent integration failures.** [T41 S15](../history/M2-T41-wddm.md#s15-disposition) also saw a DOS reset failure at FFFFFFF0. Preserve the original assertion and correlate VP stop and cancellation on recurrence. [S24 through S26](../history/M2-T36-vista.md#s24-through-s26-whp-decisions) records control, graphics and PCI failures followed by an unchanged successful resume. On recurrence capture the first WHP HRESULT, reset transition and simultaneous host pressure. Keep original timeouts and distinguish PCI prompt loss from a proven VP failure.
- **XP shutdown variance.** Owner deferred investigation after
  [S15](../history/M2-T36-vista.md#s15-xp-shutdown-attribution).
  [S20](../history/M2-T36-vista.md#s20-installed-systems-and-joint-gate)
  shows recurrence at 8.942 s early versus 4.415 s later. Instrumented
  X reached the machine in 4.13 ms and exited after 5.240 s, leaving the
  slow interval unexplained. Capture the slow case itself before causal
  attribution.
- **SP2 early shutdown.** [S27](../history/M2-T36-vista.md#s27-isolated-ethernet) took 2.988 s versus 0.373 s at S26. Check first PnP overlap on a slow sample before attributing it to networking. Leave installed SP2 unchanged. Vista requires a persisted adapter binding to avoid repeated first-install backlog.
- **Shared CTest slots.** T35 S11 exposed stale x86-core-soft inventory
  pointers when selecting only the board contract. Distinguish valid
  generated targets from unknown files before switching graph selection
  in qualification.js privateRoot. Retain lease and ownership checks.
- **Window transition.** [T11](../history/M1-T11-display.md) exploratory
  S4 baseline a1 frame 42 had black x720..799 y0..114 at 800x600 login.
  Repeat and release pairs passed. On recurrence compare guest pixels,
  accepted frame and native client before and after ordinary repaint.
  [S6](../history/M1-T12-ide.md#s6-acceptance) verifies requested repaint only.
  [T14 S5](../history/M1-T14-timing.md#s5-acceptance) reproduced a stale upper right corner. [T16 S2](../history/M1-T16-display.md#s2-acceptance) captured all three without recurrence. Retain on recurrence.
  No attribution to the frozen Window without those observations.
- **PIO and idle.** Use measured firmware and guest traces to decide whether
  to revisit service precision, scalar exit costs or PCI IDE DMA. Preserve
  exact transfer effects and interrupt order. [Residual costs](../../nxvm/etc/evidence/t598-s2.md).
- **Storage extensions.** Consider persistent differencing disks only after
  fixed-image interoperability. Evaluate writable projection, long names,
  deletion, host concurrency and crash recovery independently.

- **AT refresh.** [T4](../history/M0-T4-pc-board.md) measured 14.8% median process CPU per logical processor at the interrupt monitor. See [T14](../history/M1-T14-timing.md#s5-acceptance) for the disconnected RunOS profile. Keep historical profiles unchanged.

- **SP2 intermittent black screen.** [T9 S4](../history/M1-T9-execution.md#s4-observations) retained a black 640x480 boot with a responsive monitor. On recurrence correlate VP progress, disk, interrupts and video publication before assigning a cause.

- **Lease before EDD.** [T21](../history/M1-T21-display.md#s1-acceptance) reported Machine fault 7 with IO error 5. Same release passed on precise resume. If repeated, capture the first failing operation before changing firmware expectations.

- **SP2 early shutdown latency.** [S16](../history/M1-T23-xp.md#s16-installed-disk-maintenance) verified automatic power-off. Compare early and settled shutdown in paired review. Preserve automatic Removable Storage regardless of host inventory.

- **Delivery recovery.** S16 review 638a0cf4 found that the pending output list from tools/shared/impact.js collides with the pending parent commit in handoff.js. Separate these fields under Shared ownership and test failed publication recovery through push.

- **Guest time delivery.** [S14](../history/M1-T23-xp.md#s14-automatic-service-shutdown) measured Windows ticks lagging Machine time. [S15](../history/M1-T23-xp.md#s15-guest-clock-delivery) restored near-real-time progress in the observed interval. If lag returns, trace PIT edges, PIC acknowledgement and WHP return latency across active and halted states. Verify actual guest time, idle cost, early shutdown and settled shutdown without changing service policy.

- **SP2 ACPI follow-up.** [T22](../history/M1-T22-acpi.md#s1-takeover-evidence) observed a stale VGA logo during shutdown. Trace scanout at RunVBE release. Recheck idle, input and resume latency in paired performance work. Capture first VP failure if the PCI reset or guest-linear timeout recurs.

## T25 display follow-up

[Owner disposition](../history/M1-T25-native.md#t25-closure). No open
release gate. Keep the following limits visible at their next trigger.

- On another SP2 Machine error capture the first VP failure, mappings,
  device and reset state. On another XP no-window timeout capture host
  load, console, VP status and first window/frame timestamps before exit.
  Neither earlier cause is established.
- At the next real multi-monitor host integration verify mixed DPI,
  focus, capture and pointer edges across mode changes. Existing corner
  checks stand. No exhaustive matrix is required for this release.
- At the next normal NT5 installation observe Setup VGA through the
  current firmware handoff. No independent Setup claim for this build.
- For future viewport changes record per-action viewport latency
  distributions, CPU, drops and sample counts. On visible stale shutdown
  content correlate guest pixels, scanout and the last published frame.

## T26 startup observations

On another [SP2 pre-graphics stall](../history/M1-T26-devices.md#failure-record-and-review) capture VP location, timer and IRQ progress before reset. Record host termination source on another C000013A. Keep these observations distinct from the T25 Machine error and never pool interrupted runs with cold boot passes.

## M1 performance follow-up

Use the [T29 scorecard](../history/M1-T29-acceptance.md#scorecard-and-seven-gates)
when an input, scheduling or display change next requires qualification.
Retain the SP2 second right-click observation separately from left-click
dismissal. Compare signed-in idle, XP first click and cold start only
with like media, dwell, focus, endpoints and host load.
