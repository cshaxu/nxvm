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
  applicable integrations and mandatory gates. The RunOS exception does
  not narrow another consumer's acceptance. Expand before delivery when
  the actual diff grows. Apply the full matrix for unknown impact,
  missing baseline, repository-wide inputs or an explicit full gate.
3. Documentation alone requires governance and actual-change review.
  Preserve failure evidence, attributed commits, push and remote checks.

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

## M1 — DOS and Windows 2000

Each row is one candidate T. Brief each S before work and [publish a manual preview](../README.md#preview-delivery) at each S exit. Plan S from evidence. Keep qualification inside the owning T.

[Writable DOS boot](../history/M1-T6-dos-boot.md) accepted at T6.

[Interactive DOS](../history/M1-T7-interactive-dos.md) accepted at T7.

[Preinstalled Windows 2000 desktop](../history/M1-T8-sp2.md) accepted at T8.

[WHP execution and scheduling](../history/M1-T9-execution.md) accepted at T9.

[PCI resources](../history/M1-T10-pci.md) accepted at T10.
[Linear display](../history/M1-T11-display.md) accepted at T11.

## Next approved M1 packages

Use the [hardware acceptance plan](../history/M1-T9-execution.md#hardware-and-remaining-bottlenecks).
Allocate each number only at entry.

1. [T12 active](../history/M1-T12-ide.md) — PCI IDE bus mastering, then LBA48. Qualify throughput and capacity separately.

[Cached linking](../../nxvm/history/M5-T601-verification-throughput.md#s2-p8-acceptance)
closed after S4. Cleanup accepted. S5 installed Overlay accepted. Retain extended addressing and combined
T12 acceptance in that order after the layout migration.

### App layout migration

M1 Td S2 sets the ownership rules. Queue the technical change before
LBA48. Allocate the next implementation S only at admission. Preserve
the complete EXT and final review obligations from T12 S5.

1. Move the private trees once using the [destination table](../design/CODING.md).
   Merge App instructions into the product guide. Preserve assets, history,
   guest and host behavior, public contracts and the frozen eight.
2. Coordinate separate runos and Shared commits. Update root CMake,
   the structural check, header boundaries, firmware generation, live links,
   preview revision reader and impact tests together. Retire the old root.
3. Prove private source, test, tool and CMake edits select only RunOS.
   Exercise both sides of moves and shared or unknown changes. Apply the
   full Windows gate to the shared cutover, including 19 formal artifacts,
   the RunOS preview, all 27 existing RunOS cases and real Overlay login.
   Keep the build cache and remove spent fixtures. Block on missing tests,
   stale active paths, scope errors or changes to guest behavior.

The owner withdrew the [independent Setup repeat](../proposals/m1-install.md).
Keep the proposal for historical context.
