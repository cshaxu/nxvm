# Roadmap

Milestones define outcomes, not task allocation. See [Queue](../states/QUEUE.md)
for proposals and [Current](../states/CURRENT.md) for implemented status.

## M0: Governance Reset

Retain the historical ownership, source, documentation and verification foundation.

## M1: Preserve The NXVM Baseline

Retain the historical bootable baseline and evidence before structural change.

## M2: Design The Shared Foundation

Retain the historical neutral components and composition-boundary design.

## M3: Refactor The Shared Foundation

Retain shared machine and product capabilities. The historical VDM scaffold
does not carry a continuing product obligation.

## M4: Design Firmware And Product Surfaces

Retain lawful external firmware composition and Console/debugger interaction.

## M5: Fixed Machine Builds And Shared Devices

The structural sequence is closed T539 independent chips at `x86/chips`,
closed T540 neutral `x86/core` and flat `ibmpc/board-*` board extraction, then
the implemented T541 shared `ibmpc/product` extraction, then
[T542 shared Machine/helper extraction](../history/M5-T542-shared-pc-machine-adapter.md)
and its [composition completion](../history/M5-T542-pc-composition-completion-proposal.md), then the completed
`app-my5160`, `app-my5170`, `app-mydeskpro386` and original default-386
`app-nxvm` split, closed as T543 after one App per sequential S. Source,
tests and assets are parallel; PC-family docs, tools, version and MTSP remain
unified. [Current](../states/CURRENT.md) records the accepted baseline;
the T543 ledger retains the four deliveries and full verification.
Retained qualification work follows the new owners without reduced coverage.
T544 closes the retained CPU-family audit, not instruction/timing qualification.
Its complete gaps transfer by owner direction to the first queued
[CPU repair proposal](../proposals/m5-cpu-audit-gap-repair.md); the audit ledger
distinguishes direct proof, source conflicts and unresolved implementation.
CPU repair/qualification precedes controller and guest qualification.

Retain all implemented XT, AT, DeskPro 386 and default PC/AT variants; inventory
PC110 prerequisites without making a new Standard-board choice a dependency.
Converge build selection, the common INI grammar, Devices, Profiles-owned construction and
Common adaptation to one profile per EXE. Preserve every CPU family and live
machine capability; simplify duplicated machinery rather than retiring models.

Qualify the selected CPU, controllers and wiring through original function/
timing ledgers, code gaps and reference cross-checks. Exact manual values or
formulas are L3; range choices, reference/proportional models are L2; order-only
fallbacks are L1 and need explicit handling. Boot success is not a timing grade.

The owner withdrew the standalone differential tools and retained-machine
guest qualification proposals. Existing CPU, board and guest regression
requirements remain in force.

### M5: PC110 Hardware And CPU Qualification

The owner splits the work into research/contract-freeze T558 and nine queued
implementation/qualification packages. The [programme proposal](../proposals/m5-pc110-evidence-and-implementation.md)
defines dependency and completion boundaries; Queue alone owns their ordering.
Closing research cannot close the machine's implementation obligation.
T558 research delivery is owner-accepted; selected 486SX instruction work is
admitted as T559 with a source/form inventory S1. Unresolved hardware/asset
decisions retain their named receiver gates; they are not implicitly qualified
by research closure.

Freeze the PC110 revision and lawful assets. Qualify its 486 variant and each
chipset/display/storage/input/power component through source, function/timing,
gap and integration ledgers. Reuse matching standard chip mechanisms; do not
infer complete PC110 support from AT registers or emulator placeholders.

### M5: PC110 Product Closure

Deliver `app-mypc110` through the same App/Emulator runtime,
asset route and dual host-architecture builds. Prove firmware, storage, display/input,
lifecycle and selected guest checkpoints; state excluded capabilities explicitly.

### M5: Queued Compatibility And New Apps

Broaden the selected machines after hardware/corpus prerequisites. The former mantle,
owned-DOS and NXVDM milestones are withdrawn. New web, Windows 95 or unrelated
machine products require a separate owner decision.

The owner originally queued MyArcade for RAIDEN II, then
[MyNeoGeo](../proposals/myneogeo-metal-slug2.md) for Metal Slug 2. On 2026-10-17,
MyArcade was renamed [MyRaidenII](../../myraidenii/README.md) and transferred to
its own M0 planning / M1 implementation sequence. It is no longer a pending
NXVM M5 candidate. The owner also withdrew MyNeoGeo from the
[product queue](../states/QUEUE.md#withdrawn-product-candidates).
PC110 scope and Shared production boundaries remain unchanged.

[T595](../proposals/m5-whp-performance.md) qualifies the common Machine
boundary and measures native execution independently from PC firmware.
Keep future native Apps independent of historical timing conversion.
RunOS, wide physical addressing and new devices receive no implementation
identifier here. Retain the three WHP products and eight Soft pairs.

[Memory mapping](../history/M5-T596-memory-mapping-proposal.md) tests page ownership,
local remaps and display equivalence before extending direct access.
Retain routed effects and independent DMA. No new product scope.

[Memory transaction correctness](../history/M5-T597-memory-routing.md) follows mapping qualification. Require consistent preflight, decline and backing effects before the next WHP I/O study.

[WHP execution costs](../history/M5-T598-whp-io.md) require a measured production improvement before mapped display qualification. Keep hardware transitions distinct from host work.

[Linear display qualification](../history/M5-T599-linear-display.md) established a mapped diagnostic path. A future App must own scanout, mode and non-VP damage. Qualify a production dirty handoff separately before relying on VP bitmaps. Preserve routed legacy semantics.
