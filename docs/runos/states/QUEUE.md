# RunOS candidates on master

Review with the owner before admitting the first package. List positions
express order only. Allocate numeric identifiers at admission. Each item
depends on the preceding exit. See the [milestones](../design/ROADMAP.md)
for later work and the policy for a demonstrated prerequisite.

Every candidate requires the [seven review gates](../../rules/CODING.md#seven-review-gates)
at admission and per round, in addition to its functional exit. Close each S with
[Large verification and self-audit](../../rules/EXECUTION.md#verification-tiers).

## M0 diskless PC

Each of these five candidates has its own proposal for independent
admission and archival. Follow the accepted exits in this order.

1. [App and Machine](../proposals/m0-app-and-machine.md) — M0. Build a minimal executable with one WHP VP.
2. [Execution and lifecycle](../proposals/m0-execution-and-lifecycle.md) — M0. Prove full-speed control and guest time.
3. [Hardware profile](../proposals/m0-hardware-profile.md) — M0. Freeze the initial equipment contract.
4. [PC Board](../proposals/m0-pc-board.md) — M0. Wire the AT devices.
5. [Firmware and VGA](../proposals/m0-firmware-and-vga.md) — M0. Reach repeatable diskless SeaBIOS POST.

### Scheduling boundaries

The synthetic Machine enables lifecycle probes. Control and time behavior
plus the reviewed resource table constrain Board integration. Board traces
and qualified ROMs meet at the first firmware boot. M1 waits for repeatable
diskless POST, keyboard input, reset and clean shutdown.

Keep one active RunOS S. The parallel work named in each proposal is
eligible only inside its approved scope. Split independent preparation
or checks when inputs are stable and writes, build outputs and fixtures
are disjoint. Otherwise serialize. Integrate once before final verification.
Keep performance samples exclusive. Future candidates remain queued.

## M1 and M2

6. [Fixed VHD](../proposals/shared-reuse.md#fixed-vhd) — M1. Bound the writable disk.
7. [IDE and DOS](../proposals/shared-reuse.md#ide-and-dos) — M1. Boot and persist through ATA PIO.
8. [Display and input](../proposals/shared-reuse.md#display-and-input) — M1. Verify presentation and controls.
9. [Machine performance](../proposals/shared-reuse.md#machine-performance) — M1. Qualify the complete DOS machine.
10. [Windows boot](../proposals/shared-reuse.md#windows-boot) — M2. Trace Windows 2000 driver takeover.
11. [Windows desktop](../proposals/shared-reuse.md#windows-desktop) — M2. Reach a responsive Windows 2000 desktop.
12. [Windows Setup](../proposals/shared-reuse.md#windows-setup) — M2. Install inside a single VHD.
13. [Windows qualification](../proposals/shared-reuse.md#windows-qualification) — M2. Qualify repeatability and sustained use.
