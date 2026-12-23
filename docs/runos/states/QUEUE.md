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

For T12 from S6 the owner explicitly limits integration runs to
all RunOS integrations even for shared changes. Keep Windows shared
builds, delivery, units and mandatory checks. Do not claim other
products' integration coverage.

At T closure apply the [seven gates](../../rules/CODING.md#seven-review-gates)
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

## Current M1 implementation

[S28 timing complete](../history/M1-T25-native.md#s28-installed-release-timing) after [S27](../history/M1-T25-native.md#s27-notification-delivery). The [S26 release decision](../history/M1-T25-native.md#s26-release-decision) holds T25 after [S25 timing](../history/M1-T25-native.md#s25-installed-viewport-timing) and [S24](../history/M1-T25-native.md#s24-repeated-transitions) follows [S23 VBE caller acceptance](../history/M1-T25-native.md#s23-vbe-caller-acceptance) and owner closure of the [S22 repair](../history/M1-T25-native.md#s22-release-path-audit).
[Joint delivery](../history/M1-T25-native.md#s19-to-s21-joint-windows-delivery)
covers S17-S21 implementation and Windows checks. Retain the [remaining
requirements](../proposals/m1-native-devices.md#t25-remaining-sequence),
in particular S8 XP performance, S17 faults and complete service and
display evidence. No transfer of those obligations to another T.

[T25 S16 mouse capture](../history/M1-T25-native.md#s16-mouse-capture) closed after 7ffd997bf. S8 pending.

[T25 S15 event-driven viewport](../history/M1-T25-native.md#s15-event-driven-viewport) closed after 9b64ba335. S8 pending.

[T25 S14 dynamic desktop](../history/M1-T25-native.md#s14-dynamic-desktop) closed after 72101a153. Both NT5 installed disks updated. S8 pending.

Use the [hardware acceptance plan](../history/M1-T9-execution.md#hardware-and-remaining-bottlenecks).
Allocate each number only at entry.

[T12 closed](../history/M1-T12-ide.md#s8-acceptance). DMA, LBA48 and the
[App layout migration](../history/M1-T12-ide.md#s6-acceptance) are complete.

### M1 candidates after T12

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

[T25 S12 peer audit](../history/M1-T25-native.md#s12-peer-library-audit) closed. Peer c2ebfb5d synchronized by [T608 S2](../../nxvm/history/M5-T608-viewport.md#s2-closure).

[T25 S13 interactive resolution](../history/M1-T25-native.md#s13-interactive-resolution) delivered after 1be7d6c24. Owner approved both installed add-ons. T608 S7 superseded the toggle with automatic Adaptive. S8 remains pending.

[T25 S11 driver-only investigation](../history/M1-T25-native.md#s11-monitor-reenumeration) closed. [T25 S10 closed](../history/M1-T25-native.md#s10-independent-vbe-add-on). [T25 S9 closed](../history/M1-T25-native.md#s9-workspace-modes). Pending [T25 S8](CURRENT.md#m1-t25-s8-standard-firmware-and-runvid) after [T25 S7](../history/M1-T25-native.md#s7-optional-runvid) closed for display. The following three tasks are ordered candidates. Allocate T numbers at admission.

1. [NT5 hardware recognition](../proposals/m1-native-devices.md#nt5-hardware-recognition) — zero unknown devices and verified operation on Windows 2000 SP2 and XP SP3 before performance qualification.
2. Windows 2000 and XP — paired performance trials and measured fixes. Include XP first input and SP2 APIC costs. Track [S11 residuals](../history/M1-T24-execution.md#s11-disposition).
3. M1 acceptance — cross-guest stability, regressions, audit and delivery.

See the [roadmap](../design/ROADMAP.md) for M2 Vista and Windows 7 including a separate host GPU T, M3 early NT, M4 integration and independent Win9x driver work.
These milestones remain roadmap work.

The owner withdrew the [independent Setup repeat](../proposals/m1-install.md).
Keep the proposal for historical context.
