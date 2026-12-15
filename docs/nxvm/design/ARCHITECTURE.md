# System Architecture

This is the concrete architecture authority; apply the
[Architecture Rules](../../rules/ARCHITECTURE.md). The
[current baseline](../states/CURRENT.md) distinguishes implemented behavior
from this approved target.

## Product Shape

NXVM retains an extensible multi-machine architecture. XT, AT, DeskPro 386,
default PC/AT and later PC110 each link one fixed machine composition, using the same
App, Emulator, Lib and x86 tooling. Build configuration selects that executable's
external BYOB build-input root; the selected Profile determines its fixed firmware
roles and relative asset names. The approved ROM-packaging target embeds the
selected ROM bytes at build time for all four machines; Current distinguishes
its implementation and acceptance status. A common INI grammar configures supported memory,
media paths/access and presentation, not machine identity, firmware paths, CPU
population, controller topology, startup actions or firmware boot order. It
  replaced the retired YAML loader at the completed product cutover; no
  permanent compatibility loader remains.

All implemented machines and their required personalities remain supported;
new Standard-board selection is not a migration prerequisite. PC110 requires
its own 486-class contract, not a renamed 386 profile.
This implies no VDM, mantle, DOS implementation or DLL product. Existing
release behavior remains the baseline until an implemented, verified cutover.

## Modules, Ownership, And Assembly

The following map describes the four-App implementation. Current records
verification and acceptance; the task history retains the cutover sequence.

- `emulator/product` owns neutral Machine/Session/UI composition, ordered
  teardown, the fixed monitor grammar and its startup/help-page framing.  Its
  help rows, headings, indentation, line endings and Window title formats are
  likewise canonical; Apps provide only command and hotkey key/description
  rows. `emulator/session` owns monitor input delivery and the sole default
  monitor prompt (`> `).
  fixed commands are `start`, `reset`, `stop`, `pause`, `resume`, `load`,
  `save`, `debug`, `help` and `exit`. The first five and last three accept no
  argument; only `load`/`save` retain their App-owned file grammar. It dispatches
  each command through an
  injected bounded capability and reports `Feature not implemented.` when the
  selected App has none; it never implements guest, snapshot or debug behavior
  itself.  It owns the one fixed lifecycle contract: construction completion
  changes `INIT` to `STOPPED` without a monitor notice; `start` changes
  `STOPPED` to `RUNNING`; `pause` changes `RUNNING` to `PAUSED`; `resume`
  changes `PAUSED` to `RUNNING`; `stop` changes `RUNNING` or `PAUSED` to
  `STOPPED`; and `reset` from any of those three states changes it to `PAUSED`.
  Its completion text is respectively `Machine started.`, `Machine paused.`,
  `Machine resumed.`, `Machine stopped.`, `Machine reset and paused.`, and
  `Machine error.`. Apps may reject an otherwise valid lifecycle request for a
  real prerequisite, but do not reinterpret lifecycle states or wording. It
  receives an already constructed driver plus bounded bind, destroy and
  completed-state translation callbacks; it does not define an INI grammar,
  path construction, identity, board, CPU, firmware or App extension.
- `x86-ibmpc/product` owns only the shared x86/IBM-PC Console/Debug/hotkey
  implementation that supplies Emulator Product capabilities.  It is a SoftPC
  and NXVM shared component, not a `x86-nxvm/product` member and not a dependency
  of MyNES.  The shared PC Machine adapter lives in `x86-nxvm/machine`.
- `x86-nxvm/product` owns the four NXVM Apps' common INI grammar, path construction,
  fixed-factory adaptation, shared `INFO`/`SPEED`/floppy extensions and NXVM
  identity. It is a private NXVM-family component, not an IBM PC or SoftPC
  dependency.
- Each flat PC App consumes the shared PC identity/version and supplies its
  fixed binding to the sole `x86-ibmpc/product`
  process entry, banner and cleanup body. Its fixed composition binding selects
  one Profile's frozen values/assets and preparation for Product's shared factory.
  X86 NXVM Product consumes Machine's public creation/INFO/speed API; Machine has no
  Product dependency or duplicate runtime input type.
- `x86-nxvm/machine` is that driver: asset/media lifetime, bounded execution,
  pacing and copied input/output/debug adaptation. It has no machine-name
  switch, independent lifecycle queue or guest-device state.
  App prepares copied construction values and transfers its genuine Profile
  context. The adapter owns publication/rollback and releases the context only
  after Core routes, providers and media cease borrowing it.
- Each fixed App owns its board's actual composition: device construction,
  wiring, clocks, memory constraints, firmware slots, fixed relative asset names
  and board-specific behavior. All four PC Apps are flat. MyDeskPro386 keeps
  register/memory state in `d4_memory.*`, electrical wiring in `d4_platform.*`
  and fixed construction in adjacent responsibility-named files.
  It constructs and destroys the selected machine through neutral device
  contracts; it does not depend on Common or Machine-adapter internals.
- `x86-core-base` owns the portable executor plan, validation and opaque
  execution contract. It defines processor profiles and names, entry and
  timing data, and copied fault and debug observations. Public Machine
  headers expose no software CPU or FPU execution interface.
  Its port bus pairs each accepted operand with one completion.
  Its opaque physical map owns RAM, ROM, device routing and the revision
  of the frozen decode. Machine owns device state, interrupt pending
  and acknowledgement. WHP refreshes changed mappings between runs,
  injects pending interrupts at valid boundaries and completes port and
  memory exits through the native instruction emulator. Its cancellation
  timer limits host work without advancing guest time. A binary selects
  one implementation at link time.
  `x86-core-whp` owns the optional Windows x64 hardware executor. Machine and Board
  probes select it today. Production Apps still select Soft. Neither Base
  nor WHP includes the software core. Keep host handles, partition state and native exits private to WHP.
- `x86-core-soft/cpu` and `x86-core-soft/fpu` own the software CPU/FPU mechanisms and
  corresponding tests, with no PC/App or execution-Machine dependency. CPU
  consumes the Base port contract, FPU's public interface and Lib Types.
  FPU consumes Base processor data and Lib Types.
  Existing instruction tables, supported profiles and qualification limits
  remain unchanged. `x86-core-base/machine` defines public Machine contracts
  and rational clock arithmetic. Base validates structural CPU, FPU, timing,
  qualification and bus requirements before allocation. The selected
  implementation declares execution capabilities separately. Only the owning
  Machine can release a firmware binding. Base limits the borrowed callback
  context to configuration or runtime access and rolls back ROM publication
  after a failed bind. A failed Machine destruction retains the resource
  owners for retry. Keep the device contexts live until release succeeds.
  Base owns the opaque port map, registration
  rollback and device dispatch. The caller owns the port latch and the
  lifetime of registered device contexts. Boards consume the opaque Machine API.
  Base supplies one private Machine layout, transaction state, scheduler,
  device deadlines and route operations. Each selected runtime compiles
  those sources with its trace policy. Soft owns instruction retirement,
  CPU/FPU observation, WAIT and prefetch timing. WHP owns the native VP and
  its service timer. Both publish elapsed ticks on the Machine timeline.
  Only explicit host service requests admit native execution. Reject
  unsupported model, timing and observation requirements before execution.
  Link each consumer to exactly one runtime. Production PC Apps select Soft.
- `x86-nxvm/chips` owns the extracted PIC, PIT, DMA, RTC, KBC, PPI,
  keyboard, mouse, FDC, HDC and video chip mechanisms. T539 closed their
  independent-chip source ownership. The VL82C420 chipset also lives here.
  It remains independent of the chosen executor.
  Its production target depends only on Types and X86 Core CPU/FPU; NXVM links that
  sole implementation. Accepted S89 puts the complete media registry
  and display-provider slot in `x86-nxvm/board-base`, consumed through public
  contracts. The common PIT adapter installs four copied routes against a
  board-owned opaque chip; composition alone selects the Core implementation.
  The common PIC aggregation owns opaque controller endpoints and IRQ source
  leases, port/cascade routing, reset, deadline and acknowledgement. App
  producers borrow sources for that aggregation's lifetime; copied register
  diagnostics do not expose a chip or mutable layout. Current records its
  verification and acceptance status.
  `x86-nxvm/board-base` also owns the complete board construction, reset,
  clock/deadline reduction and teardown, plus opaque FDC/HDC/video adapters.
  Its timing contract owns the complete 30-item PC qualification table,
  copied once at construction and retained over reset; the neutral executor
  neither stores it nor supplies a qualification flag to board deadlines.
  Board preparation resolves zero RAM to 16 MiB and the default modeled CPU
  to 80386. Host service leaves both unused model fields zero. Neutral
  construction requires nonzero RAM and a valid execution contract. The existing 2--64 MiB stopped-PC resize bounds are board
  policy, not an allocator minimum or a new PC construction restriction.
  Board also owns the global/second-MiB A20 policy and pin interpretation.
  Neutral memory consumes an explicit inclusive address window and reset
  clear-mask; its default is identity. It retains one live mask, not a PC gate
  flag beside a second decoder. Raw reset overlays still precede that decode,
  and cache, observation and ordinary access share the same route mechanism.
  Trace retains one Core-owned buffer, sequence and time stamp. Its copied
  scalar ID accepts producer-owned events: CPU/bus identities, including DMA,
  remain neutral; PIT/PIC/RTC/KBC/video/FDC/HDC identities belong to the board.
  Existing numeric IDs, emission order and Release no-op behavior are preserved.
  Neutral attachment advancement has two bounded board callbacks around the
  executor's internal FPU/WAIT readiness. Board owns PIT/PIC/media before that
  boundary and RTC/input/video after it; Core owns due timeline work and bus
  arbitration first. Board readiness cannot re-enter earlier same-tick PIC
  arbitration. PIT tick pairs and named device progression slots do not cross
  the execution boundary. CPU samples neutral interrupt pending/acknowledgement
  signals; PIC state and cascade behavior remain Board-owned.
  `x86-nxvm/board-at` owns KBC and planar parity; `x86-nxvm/board-xt` owns PPI keyboard
  wiring. Emulator Product composition integrates their public contracts; neither
  family reads the common board layout. Model40 alone owns D4 memory,
  Port B and refresh state through one frozen board-profile binding.
  The former `app-nxvm/devices` implementation is removed. PC chip state stays
  in `x86-nxvm/chips`, CPU/FPU state and guest time in X86 Core, and profile/firmware/media choices in
  App composition. Current records T540 acceptance and the next App cutover.
- `emulator/machine` owns the shared execution/control protocol and paused-debug
  lease; `emulator/session` is the sole product-control reducer;
  `emulator/ui` binds Lib KVM and the Console broker.
- `x86-debug/product` owns Debug CLI continuations; `x86-debug/xasm32` owns assembly and
  disassembly. Paused Debug operations go through Emulator Machine and the NXVM
  driver to Core, not a second machine path.
- `x86-nxvm/product` adapts NXVM-specific information/speed commands to the
  single public contract owned by `x86-nxvm/machine`; the PC shell accepts only
  an already composed machine lifetime and never requires those extension
  capabilities. X86 NXVM Product startup keeps
  the descriptor alive throughout the synchronous shared process body.
- `lib` owns platform/C-runtime services. Lib, Emulator and the split x86 tools retain their existing
  neutral boundaries. X86 NXVM contains NXVM-family PC integration, never App-private
  definitions from another product.
- `app-nxvm/firmware` owns project-authored guest BIOS source and offline ROM
  construction. Its build tool may consume x86 assembly and Lib file services,
  but the construction tool is not linked into the machine executable. Its
  generated guest ROM and BYOB vendor ROMs use one build-time embedding and
  immutable Core mapping route; no host BDA/IVT/reset
  service or software-interrupt interception is restored.

### Core And Board Lifetime

Board APIs consume an opaque board handle; execution/debug APIs consume the
opaque Core handle. Construction publishes both only after the frozen plan
succeeds. Core's one attachment binding owns board teardown; the driver merely
borrows the board and clears that handle on destruction. No private association,
lookup getter, side registry or second lifetime owner remains.

The board owns peripheral/family allocations and IRQ leases. Its optional
profile binding is frozen during construction and finalized before borrowed
PITs. Failed candidates follow the same teardown path. The
[S93 receiver](../etc/architecture/t540-s93-whole-board-receiver.md) defines this
boundary; its [work evidence](../etc/evidence/t540-s93-whole-board-receiver-work.md)
and Current distinguish implementation from accepted delivery.

### Fixed Composition Without A New Framework

Build selection supplies one profile composition entry to the adapter:

```text
build-selected profile + compiled immutable firmware + App INI options
                              |
                              v
       Profile resolves its fixed assets, then constructs one frozen Core plan
                              |
                              v
           one Core + Board instance -> Machine adapter -> Emulator Machine
```

Profile owns hardware constraints and firmware asset resolution; X86 NXVM Product
owns the one INI grammar and INI-directory-relative runtime-media path
resolution before it supplies one copied request to shared Product; Core owns
generic structural/state invariants. These are distinct checks, not copies of
one board rule in all three layers. Share constants or construction helpers
only where semantics match. Fixed targets need no profile inheritance engine,
plugin registry, per-field provenance mirror or runtime machine registry.
Provenance belongs in evidence rather than repeated runtime strings.

Construction prepares assets and a plan, validates, publishes one live machine,
and rolls back through one resource owner on failure. Reset reuses the frozen
plan and Core reset path. The driver retains only the selected board's resources,
not simultaneous XT, PC/AT and Compaq ROM/state records. Profile owns board
construction; Machine retains execution, host-resource lifetime and Emulator
adaptation only.
Injected asset/media services use neutral contracts, avoiding a Profile-to-
Machine dependency cycle. Adding a board needs a composition and build entry,
not another Emulator queue, App parser or generic-device machine-name branch.

The build root is a local CMake input, not a tracked absolute path or runtime
configuration selector. A build validates each selected BYOB ROM's slot, size
and hash, generates ignored byte objects and links them into that profile's
EXE. Project-owned BIOS source is assembled before this same embedding step.
Missing or mismatched build inputs fail the build; there is no runtime file
fallback or cross-profile ROM selection. Embedding is packaging, not host-side
BIOS emulation: guest instructions still execute through the CPU and devices.
Vendor ROM originals remain external and generated byte sources remain ignored.
The owner explicitly authorizes committing the resulting embedded-ROM EXEs in
the normal product artifact directory; see the source policy.

### CPU And Machine Preservation

CPU identity, feature/timing tables and instruction dispatch remain chip-owned
at `x86-core-soft/cpu` and selectable by Core callers and repository-only CPU tests. Preserve all
existing models and tests even when no shipped machine uses them. New 188/486
coverage needs sources and implementation; an enum alias cannot turn 386 into
486. Fixed products choose their documented CPU once. Do not scatter build
macros through handlers or remove later CPUs' 16-bit, real-mode or VM86 semantics.

Retain every implemented machine's device personalities, including default
and Compaq-specific behavior. Structural cleanup may remove duplicate or dead
mechanisms with caller proof, but not live machine capabilities. One VADP owner
retains needed VGA/EGA mechanisms;
PC110 extensions must not create second VRAM/frame truth. One HDC owner retains
only selected storage personalities, not an assumption that all disks are ATA.

Board-local mutable registers have one owner, lifetime and event registration
within the same Core instance. Their implementation may live with the profile,
but it uses bounded Core contracts, not private CPU/RAM pointers or a board
scheduler. Immutable configuration is distinct from guest-programmed state.

## Machine execution contract

The P80 baseline and the [post-P80 review](../proposals/m5-x86-execution-latency.md#post-p80-architecture-review)
distinguish three independent claims.

| Claim | Evidence required |
| --- | --- |
| Public API parity | One Base declaration set, types, ABI and calling convention per host width. Link the identical consumer object to each provider and test the same lifecycle, status, output validity and ordering. |
| Execution capability | A specific request passes structural, provider and live host checks. A symbol or feature bit alone cannot qualify a request. |
| Historical compatibility | A specific machine, CPU, FPU, timing grade, firmware and guest pass their required behavioral comparisons. A matching screen alone is insufficient. |

### Ownership and admission

The following is the production design. Current gaps and tests belong to
the proposal. Keep the six dimensions explicit.

| Dimension | Owner and rule |
| --- | --- |
| Hardware identity | App data and Board composition retain model, RAM, ROM aliases, decode, clocks, chips, IRQ/DMA routes and peripherals. The same machine description feeds both links. |
| CPU and FPU | Retain the requested model, absent or present coprocessor, exceptions, power inputs and quirks as explicit requirements. Distinguish configured identity from any verified execution guarantee. |
| Provider | Build composition selects exactly one implementation. Its identity never appears in App, Board, devices or shared runner control flow. Only WHP owns VP handles, native exits, host probing and cancellation. |
| Time | Machine owns one elapsed axis and ordered publication. Distinguish retirement accounting, nominal device rates, verified physical qualification and measured service. Board owns clock ratios. Host pacing never credits guest progress. |
| Required capabilities | Composition collects hard requirements from the machine, session and enabled options. Base validates structure. The selected implementation checks support and live availability. Optional requests fail explicitly when unavailable. |
| Host scheduling | A service quantum bounds responsiveness independently of guest speed. Product policy selects pacing. The common runner consumes the admitted limits without probing backend identity. |

Resolve defaults once. Validate hardware and execution requirements before
publishing a session. Keep one immutable description and derive a temporary
Core request. Return a common, inspectable admission result for budget units,
effective timing, supported observations and the reason for rejection.
This is a proposed contract extension. The present three capability bits
do not encode every guarantee. Do not derive a compatible request simply
by clearing selected fields. No retry with a weaker requirement. If a
host resource can only be acquired on first run, check it before guest
execution and unwind on failure. Do not report a running guest prematurely.

Exact requirements include every promised CPU/FPU behavior and timing grade,
reset and visible address decode, ROM and memory side effects, interrupt and
DMA order, accepted operands, fault and restart behavior, device deadlines
and lifetime. Preserve software timing and qualification records. A separately
authorized compatibility policy may specify a host ISA, nominal rate,
service overrun limits and optional diagnostics only when the product permits
the differences. Record each difference and its tests. A host FPU can change
guest discovery. No generic approval to ignore absent hardware, quirk flags
or existing mandatory checkpoints follows from enabling this policy.

Core can supply common validation, admission information, budget checks,
clock conversion, route completion and native state access where available.
A native instruction that runs without an intercept cannot be corrected
by an ordinary exit handler before its effects. Current whp_complete_exit
handles port, memory, interrupt window, halt and cancel. It provides no
general model-specific instruction or retirement interception. Prove any
additional mechanism against the target host. Treat unsupported SMM,
instruction semantics, historical bus cycles or exact retirement as
unavailable until demonstrated. Do not infer a universal hardware limit
from an unimplemented hook. Never maintain a shadow interpreter.

### PC product composition

Repository CMake resolves x86-core-machine-api in the final link.
The entry, binding, firmware, Board and session objects are identical
under the same build policy. Provider compatibility properties reject
mixed dependencies at generation. When software profile training is
active the native link consumes the same Base sources without the
software memory counters. No DLL dispatch or product runtime selection.

A product binds immutable execution data separately from the provider.
The zero request retains the original descriptor. A reviewed service
request names its source machine, CPU, FPU, capability and nominal rate.
Check the prepared configuration before deriving the execution copy.
Do not infer permission from the selected provider. A failed admission
releases the prepared profile. Machine keeps configured CPU and FPU
separate from the service contract. The monitor identifies host ISA and
x87 explicitly. An unlabelled service fixture cannot report an exact CPU.

A service run uses a positive tick ceiling of at most one millisecond
at the admitted rate, further limited by the output budget. An individual
exit may overrun this target. The scheduler orders deadlines within the
measured interval. Honor refresh and external HOLD before VP entry.
Preserve the common pause rendezvous before pacing and the HLT path.
The service runner does not request instruction observations or invent
a retired count. A precise execution plan fails before arming.
See [default AT admission](../proposals/m5-x86-execution-latency.md#s170-default-nxvm-at).

### Operating rules

Use identical errors on equivalent requests. Distinguish malformed values
(INVALID_ARGUMENT), wrong phase (INVALID_STATE), valid unsatisfied
requirements (UNSUPPORTED), acquisition or host failures and guest faults.
Define output validity for each. Clear failed construction outputs unless
the contract explicitly returns retained ownership for teardown. After
binding and freeze, reset before execution. Only the owner runs and
quiesces the processor. Signal cancellation, join, then release mappings
before backing or devices. Preserve failed destruction for retry without
replaying completed callbacks. Model-specific debug requests cannot
succeed using stale or fabricated data.

Keep ordinary RAM directly mapped when safe. Respect watched pages,
remaps and device ordering. Do not instantiate Soft CPU/FPU, prefetch,
per-instruction charging or retirement tracing for native execution.
Measure map refresh, dirty synchronization and timer drain before changing
them. Keep deadline, I/O, interrupt, input and cancellation boundaries.
A future performance-first machine such as RunOS can request host service
with explicit device rates and no retro pacing, consuming full available
CPU between boundaries and sleeping when idle. It needs no legacy speed
selector or extra guest clock. This is a reuse constraint only. No new
App, storage model or RunOS implementation is admitted.

## Product And Host Boundary

Emulator retains one Session control queue and one Machine execution boundary;
App adds neither a parallel queue nor a second reducer. The NXVM driver runs
the existing bounded Core path; no per-profile executor, presenter, debugger
or file backend is introduced.

Core alone advances guest time. Board clocks/wiring feed its existing plan.
The driver may limit already-produced progress against host monotonic time;
host elapsed time never generates or skips guest ticks. Exact source values
or formulas are L3, model/proportional estimates L2, order-only behavior L1.
Fixed-machine packaging is not a timing upgrade.

Lib Storage remains the sole file/lock/direct/readonly/overlay implementation.
The machine adapter retains genuine media semantics such as geometry and
change generation; do not force FDD/HDD into identical behavior merely to
reduce files. In the approved packaging target, ROM bytes are immutable linked
inputs selected at build time; seed configuration
initializes Core-owned writable CMOS rather than a second BIOS/register mirror.

Guest writes flow through sole device state into copied snapshots, Emulator UI
and Lib KVM. Native handles, fonts and presentation are not guest-video owners.
The reviewed frame contract uses four reusable storage slots per leaf exchange.
The Machine driver converts its guest snapshot directly into the writable slot;
Window pixels are resolved numeric RGB32, while Console receives text and copied
character maps. Emulator owns publication and sequence, Session routes metadata,
and neither UI nor the PC adapter keeps another transport-frame cache. The PC
adapter retains its guest snapshot only for source decode/readiness between
bounded execution and the driver callback. Diagnostic copies are not transport.
All executables retain the same lifecycle and UX. The shared INI is one format
and parser, not a promise that every memory size or disk fits every board.
Omitted values use selected-profile defaults; explicit unsupported values fail
clearly rather than selecting another board or silently changing hardware.

App build declarations own lowercase publication and INI identities:
`my5160`, `my5170`, `mydeskpro386` and `nxvm`. Generic build/deploy code
uses `<app>_<underscored-version>_<architecture>.exe`; the App entry explicitly
passes the declared `<app>.ini` to Core startup. Neither executable basenames
nor display names are parsed to guess configuration, and no legacy fallback
exists. Display names and internal machine keys are separate unchanged values.

Each selected product deploys once to its App's
`assets/<app>/` directory, alongside its owner-maintained `<app>.ini`.
My5160, My5170, MyDeskPro386 and NXVM use `assets/my5160`,
`assets/my5170`, `assets/mydeskpro386` and `assets/nxvm` directly;
there is no profile child directory.
MyPC110 uses `assets/mypc110` for its x86/x64 executable pair and
`mypc110.ini`. Both executables embed the two approved firmware variants;
the stopped-state `vdisplay` command chooses the variant for the next start.
These are the current executable locations; `build/` remains compiler state
apart from historical evidence. The tracked executable/INI pair is adjacent
and used by deployed-product integration. EXE deployment never rewrites or
relocates the owner INI: its relative media paths belong to that directory.

## Runtime Admission Boundary

The [source policy](../etc/operations/policy/source-policy.md) owns asset and
redistribution handling. Profile-local ROM code means slot/mapping declarations;
project-owned BIOS source belongs to firmware. Raw vendor ROM files are not
committed; the owner-approved embedded EXEs are product artifacts. Boot order and POST remain guest
firmware behavior; no synthetic F1, host service or silent fallback substitutes
for missing hardware. The self-built default BIOS is an explicit firmware
choice, never a fallback for a missing IBM or Compaq ROM.

[Roadmap](ROADMAP.md) and [Current](../states/CURRENT.md) own sequencing and
implemented status. The [T533 consolidation record](../history/M5-T533-fixed-machine-products.md)
maps this design to observed code and bounded migration evidence.

## Shared-Hardware And App Ownership

The dependency direction is App composition -> X86 NXVM Product/Machine/boards
-> X86 NXVM peripheral chips and X86 Core neutral Machine/CPU/FPU, with inward
Lib/Emulator capabilities. Product and the Machine adapter remain separate
owners; the neutral execution package has no NXVM board or App dependency.
No App production graph links a peer
App. Each App supplies a fixed
binding, not another parser, executor, lifecycle queue, presenter or debugger.
The App-local build entry selects firmware inputs and a flat assets/<app>
root, while shared Product provides the sole embed/deploy recipe.

The accepted prerequisites are [T539 chips](../history/M5-T539-independent-shared-chips.md),
[T540 boards](../history/M5-T540-shared-ibmpc-integration.md),
[T541 Product](../history/m5-shared-pc-product.md) and
[T542 Machine/composition](../history/M5-T542-shared-pc-machine-adapter.md).
[T543](../history/M5-T543-four-pc-apps.md) records the four fixed App cutover:
app-my5160, app-my5170, app-mydeskpro386 and app-nxvm. Current owns acceptance.
Their source/test/assets owners are parallel; the PC-family documentation,
tools, version and task sequence remain unified. The separately admitted
`app-mypc110` reuses the same Product/Machine route for selectable TFT and
derived-DSTN firmware pairings. Current owns the remaining qualification and
acceptance status; a build or background guest frame alone does not prove
desktop or physical-panel behavior.

Shared tests follow their source owner; model-specific assertions and external
integration cases follow their App. One external test observer and INI fixture
remain in the PC-family integration harness, selected by the tested App's real
binding. They are not another App's production library or a unit-test input.
Preserve all existing CPU families, personalities and original predicates.
Structural moves do not implement V30, Raiden II, 486 or PC110, nor upgrade
hardware or timing evidence. Flat deployment rebases only relative media paths,
preserving external master identities, access modes and other INI values.
