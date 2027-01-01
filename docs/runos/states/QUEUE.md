# RunOS candidates on master

[App and Machine](../history/M0-T1-app-and-machine.md) closed as M0 T1. List positions
express order only. Allocate numeric identifiers at admission. Each item
depends on the preceding exit. See the [milestones](../design/ROADMAP.md)
for later work and the policy for a demonstrated prerequisite.

From T10 S1 P2 the owner replaces the T9 S5 P2 whole-repository
requirement for RunOS. Apply [verification scope](../../rules/EXECUTION.md#verification-scope)
before [depth](../../rules/EXECUTION.md#verification-depth). Record the
baseline, cumulative changes, affected consumers and exclusions at each
S and T exit. Windows only. Keep the owner-approved RunOS Medium exit
with all RunOS integrations and required real guest checks.

1. Private RunOS implementation changes select only the complete cached
  RunOS graph, x64 WHP preview, all RunOS units, link, governance and
  integration checks. Verify the deployed preview. Leave other Apps'
  builds, tests and receivers untouched.
2. Shared or mixed changes add affected packages' independent checks and
  every direct and indirect consumer's builds, release variants, units,
  and mandatory gates. Apply the [integration boundary](../../rules/EXECUTION.md#runos-integration-boundary)
  even when unknown impact, missing baseline or Shared tools expand
  build and unit coverage. Only RunOS integrations may execute.
3. Documentation alone requires governance and actual-change review.
  Preserve failure evidence, attributed commits, push and remote checks.

For T44 S29 the owner superseded the earlier RunOS-only limit.
Use the current shared integration boundary for the cumulative delivery.
Qualify every selected consumer including integrations. Isolate Shared
checks and other Apps on private desktops. Keep interactive guest tests
limited to the RunOS instances owned by this task.

For T12 from S6 the owner explicitly limits integration runs to
all RunOS integrations even for shared changes. Keep Windows shared
builds, delivery, units and mandatory checks. Do not claim other
products' integration coverage.

At T closure apply the [eight gates](../../rules/CODING.md#eight-review-gates)
once to the cumulative result, including performance.

## M0 diskless PC

[Execution and lifecycle](../history/M0-T2-lifecycle.md) closed as T2.

All five M0 exits are recorded in task history.

[Hardware profile](../history/M0-T3-hardware-profile.md) closed as T3.
[PC Board](../history/M0-T4-pc-board.md) closed as T4.
[Firmware and VGA](../history/M0-T5-firmware-and-vga.md) closed as T5.

### Scheduling boundaries

The synthetic Machine enables lifecycle probes. Control and time behavior
plus the reviewed resource table constrain Board integration. Board traces
and qualified ROMs meet at the first firmware boot. T5 verified repeatable
diskless POST, keyboard input, reset and clean shutdown.

Keep one active RunOS S. The parallel work named in each proposal is
eligible only inside its approved scope. Split independent preparation
or checks when inputs are stable and writes, build outputs and fixtures
are disjoint. Otherwise serialize. Integrate once before final verification.
Keep performance samples exclusive. Future candidates remain queued.

## M1 — DOS, Windows 2000 and XP

Each row is one candidate T. Brief each S before work and [publish a manual preview](../README.md#preview-delivery) at each S exit. Plan S from evidence. Keep qualification inside the owning T.

[Writable DOS boot](../history/M1-T6-dos-boot.md) accepted at T6.

[Interactive DOS](../history/M1-T7-interactive-dos.md) accepted at T7.

[Preinstalled Windows 2000 desktop](../history/M1-T8-sp2.md) accepted at T8.

[WHP execution and scheduling](../history/M1-T9-execution.md) accepted at T9.

[PCI resources](../history/M1-T10-pci.md) accepted at T10.
[Linear display](../history/M1-T11-display.md) accepted at T11.

## M1 implementation record

[T25 closed](../history/M1-T25-native.md#t25-closure) with S28 as the final technical delivery.
Owner accepted the [remaining evidence limits](TODO.md#t25-display-follow-up).
[T26 S4 installed qualification](../history/M1-T26-devices.md#s4-release-evidence). [S5 inbox display](../history/M1-T26-devices.md#s5-inbox-display) closed. [T26 S6 RunVBE](../history/M1-T26-devices.md#s6-runvbe-identity) closed. [T27 interface](../history/M1-T27-console.md) S2 versioned banner closed. S3 initial fullscreen closed. S4 guest power-off exit closed. S5 unified exit closed. Paired performance closed in T28.

Use the [hardware acceptance plan](../history/M1-T9-execution.md#hardware-and-remaining-bottlenecks).
Allocate each number only at entry.

[T12 closed](../history/M1-T12-ide.md#s8-acceptance). DMA, LBA48 and the
[App layout migration](../history/M1-T12-ide.md#s6-acceptance) are complete.

### M1 deliveries after T12

After T601 the owner authorized continuous M1 execution starting with T13.
Admit one T at a time after the preceding exit. Allocate numbers at entry.
Keep independent briefs, checks and closure for each T and S.

Follow the [twelve roadmap rows and exit checks](../design/ROADMAP.md#m1-after-t12)
in dependency order.
Each candidate includes its [performance acceptance and challenge targets](../design/PERFORMANCE.md#m1-performance-acceptance-after-t12).
Capture the relevant baseline and deltas in its own T before handoff.

Allocate remaining labels at entry. See the [22 diagnostic runs](../etc/m1-vga-access.md#abcd-priority-study)
and [migration of earlier checks](../history/M1-T16-display-proposal.md#migration-of-earlier-checks).

[T13 closed](../history/M1-T13-vga.md#s6-acceptance). Keep short loads on SDK.

[T14 closed](../history/M1-T14-timing.md#s5-acceptance). Track residual idle and screen transitions in T16.

[T15 closed](../history/M1-T15-device-access.md#s4-acceptance). Retain the SDK outside T13. Reconcile paint and scrolling in T16.

[T16 closed](../history/M1-T16-display.md#s4-acceptance). Carry the measured display costs into Windows performance.

[T17 closed](../history/M1-T17-interrupts.md#s4-acceptance). Firmware discovery and power next.

[T18 closed](../history/M1-T18-acpi.md#s4-acceptance).

The [NXVM tooling prerequisite](../../nxvm/history/M5-T602-variant-delivery.md)
closed. [T19 inventory](../history/M1-T19-inventory.md) closed.
[T20 bounded VGA execution](../history/M1-T20-vga-execution.md) closed after [S8](../history/M1-T20-vga-execution.md#s8-acceptance).

[T21 display lifecycle](../history/M1-T21-display.md#s2-evidence) closed with the boot painting challenge outstanding.

[T22 ACPI takeover](../history/M1-T22-acpi.md#s1-takeover-evidence) closed.

[T23 XP](../history/M1-T23-xp.md#s9-joint-acceptance) closed after [S11 common default board](../history/M1-T23-xp.md#s11-common-default-board) with a one-time recheck exception. S12 timing closed. Reopened and closed with [S13 shutdown](../history/M1-T23-xp.md#s13-shutdown-attribution-and-power-off).
[S9](../history/M1-T23-xp.md#s9-interactive-boot-qualification) included [mouse response and frame pacing](../proposals/m1-xp.md#t23-s9-mouse-response-and-frame-pacing).
S9 XP 9.030 s. SP2 12.115 s included the accepted native wait.
S11 XP 11.826 s and SP2 14.971 s remain single observations. S12 confirmed XP S5 twice.
[S14](../history/M1-T23-xp.md#s14-automatic-service-shutdown) closed. [S15](../history/M1-T23-xp.md#s15-guest-clock-delivery) closed. [S16](../history/M1-T23-xp.md#s16-installed-disk-maintenance) closed T23 with installed SP2 APM and XP S5 verified. Measure early and settled shutdown with automatic NtmsSvc and keep the XP CPU evidence for paired performance work.

[T24 S14 closed](CURRENT.md#m1-t24-s14-response-and-shutdown), [S12 and S13 functional delivery](../history/M1-T24-execution.md#s12-and-s13-joint-functional-delivery) complete, owner accepted remaining gaps at [S14 delivery](../history/M1-T24-execution.md#s14-delivery). T24 [WHP I/O and VGA execution](../proposals/m1-whp-io-vga.md) previously closed with [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) following [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) following [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) following [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits) following [S6 continuation and memory exits](../history/M1-T24-execution.md#s6-continuation-and-memory-exits) following [S5 scalar retirement](../history/M1-T24-execution.md#s5-scalar-retirement) following [S4 direct ports](../history/M1-T24-execution.md#s4-direct-scalar-ports-and-machine-overhead) after [S3 joint evidence](../history/M1-T24-execution.md#s3-bounded-continuation-and-joint-delivery). S11 XP menu 8.625 s, SP2 12.047 s. Both observed 100% direct scalar handling. Carry matched QEMU measurements to paired performance when available.

Allocate numbers at admission.

Closed T26 [NT5 hardware recognition](../history/M1-T26-devices-proposal.md#nt5-hardware-recognition) — zero unknown devices and verified operation with RunVBE on Windows 2000 SP2 and XP SP3 before performance qualification.

Closed T28 with [S2 input synchronization](../history/M1-T28-performance.md#s2-closure) after S1 [paired performance](../history/M1-T28-performance.md#t28-disposition). Carry the timing limits to acceptance.

Closed [T29 and M1](../history/M1-T29-acceptance.md). No open M1 candidate. M2 T30 S1 [window close](../history/M2-T30-close.md) closed. S2 synchronized receivers closed at technical delivery d127c6c63b. [T31 host optical](../history/M2-T31-optical.md) closed. Use only 32-bit x86 Vista Ultimate RTM and Windows 7 Ultimate guests. Preserve T39 RTM evidence. T40 S3 updates the installed Windows 7 image to SP1.

## M2 implementation

All NT 6.x tests may use [2 GiB or 4 GiB](../design/PERFORMANCE.md#nt-6x-memory-profiles). The current release supports both profiles.

T36 [S22 shared services](../history/M2-T36-vista.md#s22-shared-services) delivered the [reuse proposal](../proposals/m2-reuse.md).

T36 [S21 display and controls](../history/M2-T36-vista.md#s21-standard-pc-hotkeys-and-display) delivered the [display proposal](../proposals/m2-display.md).

[T32](../history/M2-T32-svga.md) closed after [S6](../history/M2-T32-svga.md#s6-acceptance-and-eight-area-review).
The ordered [M2 roadmap](../design/ROADMAP.md#m2--vista-and-windows-7)
continues with WDDM after T40.

[SVGA delivery](../history/M2-T32-svga.md) and [proposal](../history/M2-T32-svga-proposal.md).

[T33 shared optical devices](../history/M2-T33-storage.md) closed.

[T34 optical boot](../history/M2-T34-boot.md) closed.

## M2 optical delivery

T35 [guest optical throughput](../history/M2-T35-throughput.md) reopened after S22. Closed on S23 evidence after T612 S3. Vista command 402.37 ms, Windows 7 command 521.99 ms. Vista loader 214.44 MiB/s. Keep the missed 500 MiB/s challenge and slower Vista recovery command visible.

## M2 Vista delivery

T36 [Vista installation](../history/M2-T36-vista-proposal.md) [S1](../history/M2-T36-vista.md) passed RTM installation and detached boot. S2 passed RunVBE and RunGuest on RTM. S3 shutdown, S4 startup and S5 desktop closed on existing evidence. Owner selected Vista Ultimate RTM x86 for T36. S36 verified low-resolution recovery. See TODO for inbox limits. No Vista service pack required.
S6 through S20 are integrated on master. S21 through S23 closed separately. [S24 through S26](../history/M2-T36-vista.md#s24-through-s26-whp-decisions) delivered cache isolation, context selection and boot-local learning. [S27](../history/M2-T36-vista.md#s27-isolated-ethernet) closed with isolated Ethernet and Vista service attribution. [Joint gate](../history/M2-T36-vista.md#s20-review-and-disposition) passed functionally. [S28](../history/M2-T36-vista.md#s28-vista-startup-attribution) measured PM timer and IDE submission intervals. [S29 and S30](../history/M2-T36-vista.md#s29-supplemental-pm-timer-attribution) attributed Vista RTM timer callers and measured scheduling and resize. [S31](../history/M2-T36-vista.md#s31-readyboost-attribution) found the kernel timing pattern persists without the ReadyBoost service. [S32](../history/M2-T36-vista.md#s32-vista-cache-driver-execution) identified page compression and measured interception. [S33](../history/M2-T36-vista.md#s33-vp-reentry-cost) bounded reentry costs. [S34](../history/M2-T36-vista.md#s34-vista-boot-prefetch-attribution) isolated the ReadyBoot cache in Overlay. [S35](../history/M2-T36-vista.md#s35-vista-readyboot-cold-start) verified the owner-approved Vista guest setting across a cold boot. [S36](../history/M2-T36-vista.md#s36-vista-display-recovery) verified low-resolution video recovery and restored desktop. [S37](../history/M2-T36-vista.md#s37-post-readyboot-startup-attribution) separated the XP and Vista startup costs. [S38](../history/M2-T36-vista.md#s38-vista-storage-demand) measured VHD read amplification. [S39](../history/M2-T36-vista.md#s39-vista-vp-residency) identified LogonUI polling. [S40](../history/M2-T36-vista.md#s40-vista-startup-memory) separated pre-main time and RAM initialization. [S41](../history/M2-T36-vista.md#s41-vista-login-waits-and-clock-delivery) reduced RTC coalescing during login. [S42](../history/M2-T36-vista.md#s42-rtc-delivery-latency) bounded remaining RTC losses. [S43](../history/M2-T36-vista.md#s43-power-handoff-attribution) confirmed three guest S5 requests. [S44](../history/M2-T36-vista.md#s44-vista-shutdown-wait-attribution) resolved IP Helper discovery overlap in the measured shutdown. [S45](../history/M2-T36-vista.md#s45-vista-startup-gap-attribution) measured the startup gap and rejected deferred partition resume. [S46](../history/M2-T36-vista.md#s46-vista-login-waits-and-vp-residual) reduced RTC returns and bounded the login and VP attribution. [S47](../history/M2-T36-vista.md#s47-shell-visibility-and-xp-latency) traced Winlogon desktop activation and repeated XP driver installation, with an event-driven RunGuest retry. [S48](../history/M2-T36-vista.md#s48-xp-device-persistence) confirmed XP device installation and shorter shutdown but reproduced a cold Welcome delay requiring investigation. [S49](../history/M2-T36-vista.md#s49-release-and-outstanding-startup-budget) removed the isolated-link registration delay for requesting clients. Owner accepted current performance. [T36 closed](../history/M2-T36-vista.md#t36-closure) with [remaining debt](TODO.md). See the [post-S15 plan](../history/M2-T36-vista-proposal.md#post-s15-execution-plan) for S16 through S20. XP early shutdown variance recurred, Win2000 timing remains open.

## M2 network delivery

T37 [Network adapter productization](../proposals/m2-network.md) follows T36 before Windows 7. [S1–S3 selection](../history/M2-T37-network.md#s3-selection-and-architecture) complete. [S4–S9 closed](../history/M2-T37-network.md#t37-closure). [S10 persistent adapters verified](../history/M2-T37-network.md#s10-closure).

T38 [Network startup](../proposals/m2-network-startup.md) [closed at S8](../history/M2-T38-startup.md#s8-final-disposition) with [single-VP gaps](TODO.md).

T39 [Windows 7 Ultimate RTM x86](../proposals/m2-win7.md) [closed at S4](../history/M2-T39-win7.md#t39-closure) on one VP. Retain the [inbox display limit](TODO.md).

T40 [Windows 7 performance](../history/M2-T40-performance-proposal.md) [closed at S11](../history/M2-T40-performance.md#t40-closure) on one VP before WDDM. [S3](../history/M2-T40-performance.md#s3-windows-7-sp1-in-place-servicing) serviced the installed Windows 7 guest to SP1. Keep T39 and T40 S1/S2 RTM results separate.
S7 and S8 verified disk classification and learning. Retain the [startup gap](TODO.md) for NT6 review.

T41 [WDDM display and recovery](../proposals/m2-wddm.md) closed with [S15 quality audit](../history/M2-T41-wddm.md#s15-disposition) after [T41 acceptance](../history/M2-T41-wddm.md#s9-disposition). Keep the Vista timing spread and both resize tails in T44.

[T42 Direct3D 9Ex runtime](../proposals/m2-9ex.md) closed with [S6 acceptance](../history/M2-T42-9ex.md#s6-disposition). Hardware rendering verified. DWM was pending at T42 closure.

[T43 desktop rendering](../proposals/m2-composition.md) closed with [dual-system rendering](../history/M2-T43-composition.md#s4-disposition).

## Next M2 candidates

T44 open after [S2 batch delivery](../history/M2-T44-glass.md#s2-batch-delivery). [S3 closed](../history/M2-T44-glass.md#s3-release-evidence). [S4-S7 joint preview](../history/M2-T44-glass.md#s4-s7-joint-release) delivered. S7 closed. S8 host qualification remains open. S9 refresh attribution, S10 Vista, S11 native 1080p transfers, S12 idle CPU, S13 interaction, S14 clock consistency, S15 frame deadlines, S16 wake costs and [S17 joint evidence](../history/M2-T44-glass.md#s17-joint-release-qualification) remain under review. S18 measurements recorded. S19 pacing remains open. S20 input and resize remain open. S21 idle CPU remains above target. S22 overlap measured. S23 forwarding measured. S24 grouping measured. S25 ordered completion measured. S27 and S28 diagnostics delivered. S29 owns graphics audit and joint qualification. S26 direct presentation remains open with frozen changes deferred by owner. Joint native 1080p qualification follows the [execution sequence](../proposals/m2-glass.md#execution-sequence). Keep idle CPU, resize, tails, 60 Hz and recovery open. Require S4 GPU residency, S5 visibility-driven readback and S6 concurrent work with ordered fences alongside S7 USB serial withdrawal before S8 cross-host qualification. See [S1 frame attribution](../history/M2-T44-glass.md#s1-disposition). [Aero Glass, GPU performance and recovery](../proposals/m2-glass.md).

Keep one VP through combined acceptance. Allocate identifiers at admission.
The owner approved admission of the first candidate once T44 closes.
T44 retains graphics delivery, recovery and all measurements.
Report every miss. General single-VP limits alone do not block T44
once attributed and assigned to T45. T46 owns combined acceptance.
Graphics defects and missing mandatory GPU or guest evidence stay open.

1. [Single-vCPU execution, clocks and scheduling](../proposals/m2-single-vp-performance.md).
2. [NT6 combined acceptance and M1 regression](../proposals/m2-acceptance.md).
3. [Optional dual vCPU](../proposals/m2-dual-vcpu.md).

## Later work

Keep early NT, host integration and Win9x qualification in their separate roadmap scopes.

The owner withdrew the [independent Setup repeat](../proposals/m1-install.md).
Keep the proposal for historical context.
