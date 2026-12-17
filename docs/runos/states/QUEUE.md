# RunOS candidates on master

[App and Machine](../history/M0-T1-app-and-machine.md) closed as M0 T1. List positions
express order only. Allocate numeric identifiers at admission. Each item
depends on the preceding exit. See the [milestones](../design/ROADMAP.md)
for later work and the policy for a demonstrated prerequisite.

Each S requires [Large functional verification](../../rules/EXECUTION.md#verification-tiers)
over its impact. At T closure apply the [seven gates](../../rules/CODING.md#seven-review-gates)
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

## M1 — DOS and Windows 2000

Each row is one candidate T. Brief each S before work and [publish a manual preview](../README.md#preview-delivery) at each S exit. Plan S from evidence. Keep qualification inside the owning T.

6. M1 — [Writable DOS boot](../proposals/m1-dos-boot.md). Guest writes persist within the payload. Verify exclusive ownership, release and intact footer.
7. M1 — [Interactive DOS machine](../proposals/m1-dos-interaction.md). Match input and frames across transitions. Publish the complete pre-NT DOS performance matrix and persistence results.
8. M1 — [Preinstalled Windows 2000 desktop](../proposals/m1-preinstalled.md). Repeat the interactive desktop with stable hardware identity and intact disk bounds. Record the exact HAL and drivers.
9. M1 — [Single-disk Windows 2000 installation](../proposals/m1-install.md). Publish separate preinstalled and installed results with measured limits and repeatability.
