# System Architecture

Each top-level component owns the build target with its directory name.
The exe-nxvm frontend owns the product name, version, build timestamp,
machine display format, configuration and module loading. Only the host reads and applies [common].
The backend value is the platform filename, such as nes64.dll or nes.so.
Never derive the suffix, width or App identity in the host. The same App
sources supply Windows DLL and Linux ELF modules where supported. WHP
and RunOS require Windows. Module loading does not imply terminal or
window support. Preserve the query ABI, host services and allocator
ownership. Keep the module resident through process exit.
The backend receives a resource directory and parsed non-host sections.
It submits its machine, control bindings and policy to a synchronous host
operation. The host alone assembles the interactive Emulator Product,
Monitor startup, window titles, console status and KVM presentation.
Each app-* backend owns its label, guest properties and policy. Build IDs
remain independent of the user-visible product version.

A comprises lib, kvm and emulator. B comprises x86-debug and ibmpc-product.
C comprises x86-core-base, x86-core-soft and x86-core-whp. D comprises
ibmpc-hardware and ibmpc-machine. Only the five traditional PC DLLs use
ibmpc-machine/backend. RunOS uses hardware and IBM PC hotkeys directly.

This is the concrete architecture authority; apply the
[Architecture Rules](../../rules/ARCHITECTURE.md). The
[current baseline](../states/CURRENT.md) distinguishes implemented behavior
from this approved target.

## Product Shape

At Windows cutover exe-nxvm owns Lib, KVM and Emulator. A single DLL
selected by literal [common] backend owns every required B/C/D implementation
and App policy. Each DLL selects its own section and ignores other products. All widths share one section. No host App list.
Use src/nxvm_backend_interface.h, the native C calling convention and
matching host imports. Query is side-effect free. Require compatible ABI,
size and width before launch. Pin until process exit, drain callbacks before
return and release allocations in their owning module.

NXVM retains an extensible multi-machine architecture. XT, AT,
default PC/AT, MyOB300 and PC110 each link one fixed machine composition, using the same
App, Emulator, Lib and x86 tooling. Build configuration selects that backend’s
external BYOB build-input root; the selected Profile determines its fixed firmware
roles and relative asset names. The approved ROM-packaging target embeds the
selected ROM bytes at build time for the selected machines; Current distinguishes
its implementation and acceptance status. A common INI grammar configures supported memory,
media paths/access and presentation, not machine identity, firmware paths, CPU
population, controller topology, startup actions or firmware boot order. It
  replaced the retired YAML loader at the completed product cutover; no
  permanent compatibility loader remains.

All implemented machines and their required personalities remain supported;
new Standard-board selection is not a migration prerequisite. PC110 requires
its own 486-class contract, not a renamed 386 profile.
This implies no VDM, mantle, DOS implementation or guest-specific frontend. Existing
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
  owns completed-state translation and receives a constructed driver with
  bounded bind and destroy callbacks. Lib INI owns INI syntax. Apps own field meanings,
  path construction, identity, board, CPU, firmware or App extension.
- `ibmpc-product` owns the shared x86/IBM-PC Console, Debug, hotkey and optional floppy
  implementation that supplies Emulator Product capabilities.  It is a SoftPC
  and NXVM shared component, not a `ibmpc-machine/backend` member and not a dependency
  of MyNES.  The optional `ibmpc-hardware/adapter` translates keyboard, mouse and display data for RunOS and the five PC Apps. Board and chips remain independent of KVM.
- `ibmpc-machine/backend` owns the five NXVM Apps' common INI schema, path construction,
  fixed-factory adaptation, `INFO`/`SPEED` extensions, drive A extension registration and NXVM
  identity. It is a private NXVM-family component, not an IBM PC or SoftPC
  dependency.
- Each flat PC App selects its fixed Profile and assets. The backend owns
  factory setup and cleanup. IBM PC Product supplies commands, hotkeys and
  pause on window close. Machine runtime stays independent of product policy.
  RunOS requests guest power and each game supplies its own close handler.
  The host preserves those callbacks without supplying a default.
- `ibmpc-machine/runtime` is that driver: asset/media lifetime, bounded execution,
  pacing and copied input/output/debug adaptation. It has no machine-name
  switch, independent lifecycle queue or guest-device state.
  App prepares copied construction values and transfers its genuine Profile
  context. The adapter owns publication/rollback and releases the context only
  after Core routes, providers and media cease borrowing it.
- Each fixed App owns its board's actual composition: device construction,
  wiring, clocks, memory constraints, firmware slots, fixed relative asset names
  and board-specific behavior.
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
  `x86-core-whp` owns the optional Windows x64 hardware executor. Default AT,
  MyOB300 and MyPC110 DSTN have WHP builds alongside Soft. Neither Base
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
  Link each consumer to exactly one runtime. Every PC retains its Soft build. Only the [selected products](#pc-product-composition) add a separate WHP link.
- `ibmpc-hardware/chips` owns the extracted PIC, PIT, DMA, RTC, KBC, PPI,
  keyboard, mouse, FDC, HDC and video chip mechanisms. T539 closed their
  independent-chip source ownership. The VL82C420 chipset also lives here.
  It remains independent of the chosen executor.
  Its production target depends only on Types and X86 Core CPU/FPU; NXVM links that
  sole implementation. Accepted S89 puts the complete media registry
  and display-provider slot in `ibmpc-hardware/board-base`, consumed through public
  contracts. The common PIT adapter installs four copied routes against a
  board-owned opaque chip; composition alone selects the Core implementation.
  The common PIC aggregation owns opaque controller endpoints and IRQ source
  leases, port/cascade routing, reset, deadline and acknowledgement. App
  producers borrow sources for that aggregation's lifetime; copied register
  diagnostics do not expose a chip or mutable layout. Current records its
  verification and acceptance status.
  `ibmpc-hardware/board-base` also owns the complete board construction, reset,
  clock/deadline reduction and teardown, plus opaque FDC/HDC/video adapters.
  Board API pointers use forward declarations. Concrete configuration
  belongs to the FDC and HDC headers, with by-value assembly in
  plan_topology_interface.h. Support-only tests link ibmpc-hardware-board-support
  without constructing a full Board. Machine lifecycle paths retain the
  real controllers.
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
  `ibmpc-hardware/board-at` owns KBC and planar parity; `ibmpc-hardware/board-xt` owns PPI keyboard
  wiring. Emulator Product composition integrates their public contracts; neither
  family reads the common board layout.
  The former `app-default/devices` implementation is removed. PC chip state stays
  in `ibmpc-hardware/chips`, CPU/FPU state and guest time in X86 Core, and profile/firmware/media choices in
  App composition. Current records T540 acceptance and the next App cutover.
- `emulator/machine` owns the shared execution/control protocol and paused-debug
  lease; `emulator/session` is the sole product-control reducer;
  its presentation layer binds `kvm/session` and the Lib Console broker.
  KVM owns window and console transport. Only guest text and interactive
  monitor transitions request Console focus, never a graphics status banner.
- `x86-debug/product` owns Debug CLI continuations; `x86-debug/xasm32` owns assembly and
  disassembly. Paused Debug operations go through Emulator Machine and the NXVM
  driver to Core, not a second machine path.
- `ibmpc-machine/backend` adapts NXVM-specific information/speed commands to the
  single public contract owned by `ibmpc-machine/runtime`; the PC shell accepts only
  an already composed machine lifetime and never requires those extension
  capabilities. NXVM Product startup keeps
  the descriptor alive throughout the synchronous shared process body.
- `lib` owns platform/C-runtime services. Lib, Emulator and the split x86 tools retain their existing
  neutral boundaries. X86 NXVM contains NXVM-family PC integration, never App-private
  definitions from another product.
- `app-default/firmware` owns project-authored guest BIOS source and offline ROM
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

Profile owns hardware constraints and firmware asset resolution; NXVM Product
owns the PC field schema and INI-directory-relative runtime-media path
resolution before it supplies one copied request to shared Product; Core owns
generic structural/state invariants. These are distinct checks, not copies of
one board rule in all three layers. Share constants or construction helpers
only where semantics match. Fixed targets need no profile inheritance engine,
plugin registry, per-field provenance mirror or runtime machine registry.
Provenance belongs in evidence rather than repeated runtime strings.

Construction prepares assets and a plan, validates, publishes one live machine,
and rolls back through one resource owner on failure. Reset reuses the frozen
plan and Core reset path. The driver retains only the selected board resources.
Profile owns board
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

Retain the hardware personalities used by active products.
Structural cleanup may remove duplicate or dead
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
the proposal. Keep the seven dimensions explicit.

| Dimension | Owner and rule |
| --- | --- |
| Hardware identity | App data and Board composition retain model, RAM, ROM aliases, decode, clocks, chips, IRQ/DMA routes and peripherals. The same machine description feeds both links. |
| CPU and FPU | Retain the requested model, absent or present coprocessor, exceptions, power inputs and quirks as explicit requirements. Distinguish configured identity from any verified execution guarantee. |
| Execution policy | A reviewed request selects required guarantees and permitted differences independently of the mechanism. |
| Provider | Build composition selects exactly one implementation. Its identity never appears in App, Board, devices or shared runner control flow. Only WHP owns VP handles, native exits, host probing and cancellation. |
| Time | Machine owns one elapsed axis and ordered publication. Distinguish retirement accounting, nominal device rates, verified physical qualification and measured service. Board owns clock ratios. Host pacing never credits guest progress. |
| Required capabilities | Composition collects hard requirements from the machine, session and enabled options. Base validates structure. The selected implementation checks support and live availability. Optional requests fail explicitly when unavailable. |
| Host scheduling | A service quantum bounds responsiveness independently of guest speed. Product policy selects pacing. The common runner consumes the admitted limits without probing backend identity. |

Resolve defaults once. Validate hardware and execution requirements before
publishing a session. Keep one immutable description and derive a temporary
Core request. Return a common, inspectable admission result for budget units,
effective timing, supported observations and the reason for rejection.
This is a proposed contract extension. The execution capability bits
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
handles port, memory, interrupt window, halt and cancel. An optional management-only invalid opcode
exit handles SXLV RES3 or SX RSM and the bounded SX register transfers
below. It provides no general model-specific instruction or retirement
interception. Prove any
additional mechanism against the target host. Treat unsupported SMM,
instruction semantics, historical bus cycles or exact retirement as
unavailable until demonstrated. Do not infer a universal hardware limit
from an unimplemented hook. Never maintain a shadow interpreter.

### Execution policy and growth boundaries

Use the [four-component review](../etc/evidence/t595-s6.md) for the
current implementation. Preserve the [pinned shared baseline](../../../tools/nxvm/shared_baseline.json) for both
src and test under lib, kvm, emulator, x86-debug, and ibmpc-product, including
build inputs and manifests. All ten trees must match the pinned SoftPC commit. Neither copying these mechanisms nor
redirecting generated code is an extension point. If a public seam
cannot carry a demonstrated workload, record the failing operation,
affected owners, measured impact and alternatives for separate review.

Base owns Machine declarations, routing, transaction order, one guest
time axis and lifetime. Soft owns historical execution. WHP owns native
execution. X86-NXVM owns PC composition, guest device models and session
policy. The API, ABI, calling conventions, failure meanings, valid outputs,
access ordering and synchronization rules are common. The same consumer
object must work with either link on a supported host ABI. No private
provider headers in common callers. Expose a new operation only when an
actual caller and both implementations have a defined result.

Select policy independently of mechanism. Historical operation keeps its
CPU/FPU, bus, prefetch, retirement, pacing and device contracts. Host
service conversion is an opt-in compatibility policy. Poll debt, special
cycles and management windows require their own admitted inputs. A future
ordinary App such as RunOS should be able to compose a native request
without the historical conversion. Full speed removes artificial CPU
rate matching and historical waits. It still needs monotonic guest time,
device rates, DMA arbitration, IRQ and NMI delivery and bounded control.
Do not derive guest elapsed time from a presentation wait. Do not expose
a product flag, sibling executor or new speed mode in Core.

Keep the outer control turn and the inner VP expiry separately measurable.
The current historical bounds stand until qualified. For a longer turn
use the earliest applicable caller, device and control deadline. A wake
may target only a live entry. Recheck the active deadline before cancel,
exclude re-entry during the cancel decision and drain before replacing or
freeing a VP. Never hold a callback lock across guest execution. A batch
can continue only after accepted effects, elapsed publication, remap,
interrupt, refresh, DMA, fault and control checks are settled. No guest
loop substitution, replay, elided side effect or cached input value.

Base owns the CPU page eligibility proof and keeps DMA routing separate.
WHP owns the installed GPA list. At a changed revision reconcile ordered
intervals before running the VP. Retain common portions only when GPA,
backing offset, write grant and parity owner agree. Update the list after
each successful host operation and publish the revision only after the
whole walk succeeds. A failure requires reset before execution can resume.
Never release backing while the partition may reference it. See the
[local transition tests](../etc/evidence/t596-s4.md).

Keep guest writes separate from presentation. Text cells, font, cursor
and palette and VGA planes, latches and banks retain device semantics.
A future linear buffer needs verified backing lifetime, permissions and
dirty accounting for CPU, host and DMA writers. Publish a stable snapshot
using existing frame slots and generation checks. Invalidate on resize,
mode or palette change. Dirty rectangles may guide producer work only
where a coherent frame still reaches the consumer. Reuse frozen window,
input, Console and shutdown paths. No zero-copy promise. A consuming
[VP dirty query](../etc/evidence/t596-s2.md) cannot stand in for host
or DMA notifications. Never lend a plain read view where the read itself
[changes the next write](../etc/evidence/t596-s3.md).

For future asynchronous disk or network I/O, a worker may return an
owned completion and signal the run owner. Only that owner validates
the current request and reset generation, commits data through the DMA
view and publishes status and IRQ in guest order. Arm waits with a
predicate recheck for controls, IRQ, NMI, deadline and completion.
On reset or destroy close admission, cancel or drain, join and dispose
of stale completions before releasing mappings. Retain failed cleanup
for retry. This is a design constraint, not an admitted queue or device.

WHP keeps one timer per executor. The current QPC deadline is distinct
from the pending wake. Serialize deadline publication, callback
revalidation and entry retirement. Keep the lock out of guest execution.
Disarm and drain before VP deletion, including retries. Bound service
requests separately from actual host dispatch latency. Machine already
handles successive exits per budget. Preserve a settlement boundary
after every operation requiring device service. See the
[T595 audit](../etc/evidence/t595-s13-audit.md) for scope and limits.

### PC product composition

Only default NXVM, MyOB300 and DSTN MyPC110 have a WHP product path.
My5160 and My5170 keep their modeled CPU and original
device timing. MyRaidenII retains software V30. Shared API parity and
provider contract tests do not authorize additional hardware products.
Apply the [variant matrix](../../rules/EXECUTION.md#required-release-variants)
at build and publication. Keep each product's software pair.

Repository CMake resolves x86-core-machine-api in the final link.
The entry, binding, firmware, Board and session objects are identical
under the same build policy. Provider compatibility properties reject
mixed dependencies at generation. When software profile training is
active the native link consumes the same Base sources without the
software memory counters. Keep CPU dispatch inside the selected DLL.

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

HOST_SERVICE measures preparation through exit completion with the
host performance counter. AT and MyOB300 settle immediately. Only the
PC110 host binding requests CAP_POLL_INTERVAL with one refresh period
(498 ticks at 33 MHz). CPU identity never selects the policy.
The executor reports adjacent scalar IN exits at the same CS base,
selector, IP, port and width. Interrupt injection, management entry,
reset or a different exit breaks adjacency. The executor still reports
all measured ticks. Machine may defer the excess above the poll period
only if the outstanding total stays within three milliseconds. Otherwise
publish in full. Include the balance at the next exit even across an ordinary
run budget. A nonmatching exit publishes the full interval. Drain
before processor reset, stop-clock service or a machine stop. A cold
machine reset starts a new clock epoch.
This can change device and interrupt visibility relative to reads.
The deferral bound does not extend the individual VP kick budget.
Compatibility choices apply only to explicit host configurations.
Preserve all prescribed software clocks and timing behavior.
Preserve clock ratios, callback order, total time and deadline processing.
See [PC110 controls](../etc/evidence/t594-s171-receivers.md#pc110-bounded-polling-decision).

The service reset selection describes only the initial fetch. Preserve
the board's ROM decode and device rate. The 24-bit MyOB300 reset does
not guarantee later address wrap, bus cycles or an exact processor.

A raw reset overlay or a decoded replacement may lend aligned,
read-only pages when the highest-priority route proves the entire
read and fetch view. Preserve alias order and separate write dispatch.
PC110 lends read views of Flash, internal shadow and active SMRAM.
Keep backing live through destruction and signal decode changes before
re-entry. CPU_PAGE_OVERLAY requires page-uniform decode, separate
read and write proof and explicit withdrawal on every bank change.
Only an inactive, unaliased, uncontested mapping to ordinary RAM can
pass through directly. CPU_RAM_OVERLAY additionally authorizes active
stores to the same private RAM that supplies reads and fetches. Require
both whole-page queries, a stable aligned span, infallible stores and
no other device effects. PC110 opts in only for SMRAM. Keep split
shadow and Flash writes on dispatch. Preserve write observers, parity, snooping,
independent DMA routes and the dispatch-only default for CPU overlays.
See [page ownership](../etc/evidence/t594-s171-receivers.md#cpu-overlay-page-ownership).

The PC110 binding alone opts into a reviewed exception for strict data
segment reload. Require a matching explicit execution request and verify
the original visible-cache or real-address policy before deriving the
service copy. An all-zero descriptor may fault instead of reusing a
visible cache or constructing a real-address segment. Report the change
in the monitor and qualify the fixed DSTN firmware. Preserve the original
Soft request and reject unsupported exact requests at Core admission.
Gate service separately on SX_EXTERNAL_SMI and STOP_CLOCK. The SX save
image and RSM are independent of the SXLV window and RES3.

PC110 links a separate immutable CMOS policy with the execution
request. The model uses pc110.cmos and the host service uses
pc110whp.cmos. Each starts without an embedded CMOS seed and
retains the guest's own Setup and RTC data. Do not migrate or repair
saved images. Verify first configuration, restart without input and
isolation from the other profile and retired files.
See [persistence](../etc/evidence/t594-s171-receivers.md#isolated-pc110-cmos-and-first-configuration).

Base owns the embedded SX image map and control validity checks. SX
uses 128 descending dwords through ordinary physical CPU transactions
after the Board switches its decode. Keep SMBASE, I/O restart data and
the active management session per processor. A pulse remains pending
across deassertion. Only an active SX handler can return via RSM.
Validate the candidate image before publishing VP registers. A failed
transfer cancels its transaction and leaves the active decode owned
until reset or destruction. Do not substitute a second processor or
use the SXLV private window for SX. The capability does not imply
SRESET, exact timing or arbitrary debug-state restoration.

During active real-mode SX management, service unprefixed register
MOV operations on TR6 and TR7 only. Keep both masked values with the
processor across RSM and clear them on processor reset. Permit invalid
tags only. Reject TLB lookup and valid tag insertion before changing
RIP or register state. No host TLB access or general test-register
compatibility is implied. See [firmware replay](../etc/evidence/t594-s171-receivers.md#pc110-suspend-and-resume-replay).

STOP_CLOCK is independent of management entry. Soft retains SX stop
behavior. Service execution requires explicit admission and excludes
combining STOP_CLOCK with SXLV management. Base owns the special bus
transaction and shared tick constants. Providers exclude DMA during
the pending transaction, charge two ticks on grant, keep devices live
without processor execution during the grant and charge twenty ticks
on release. Restart CLK before dropping STPCLK. Cancel pending work on
reset, fault or destruction. A stop grant alone proves no wake path.

External SXLV SMI is a separate capability. A Board lends aligned,
ordinary read/write/fetch storage for its active translated window and
keeps the backing alive until finalization. Core owns the pending edge,
register transfer, replacement mapping and RES3 completion. Recheck the
window before VP entry and withdraw old translations before resuming.
Each management image word uses the common CPU transaction with SMM
provenance. Exclude DMA during the callback and release the transaction
on both completion and error.
Reject unknown instructions and unsupported image states. This scope
excludes general AMD instruction compatibility and Intel management.
See the [receiver audit](../etc/evidence/t594-s171-receivers.md).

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
`my5160`, `my5170` and `nxvm`. Generic build/deploy code
uses `<app>_<underscored-version>_<architecture>.exe`; the App entry explicitly
passes the declared `<app>.ini` to Core startup. Neither executable basenames
nor display names are parsed to guess configuration, and no legacy fallback
exists. Display names and internal machine keys are separate unchanged values.

Each selected product deploys once to its App's
`assets/<app>/` directory, alongside its owner-maintained `<app>.ini`.
My5160, My5170 and NXVM use `assets/my5160`,
`assets/my5170` and `assets/nxvm` directly;
there is no profile child directory.
MyPC110 uses `assets/pc11064.dll` or `assets/pc110whp.dll` with
`assets/nxvm.ini`. Each new build embeds only the derived DSTN BIOS and
the Kanji font. The firmware remains fixed across reset and restart.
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
choice, never a fallback for missing external firmware.

[Roadmap](ROADMAP.md) and [Current](../states/CURRENT.md) own sequencing and
implemented status. The [T533 consolidation record](../history/M5-T533-fixed-machine-products.md)
maps this design to observed code and bounded migration evidence.

## Shared-Hardware And App Ownership

The dependency direction is App composition -> NXVM Product/Machine/boards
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
app-5160, app-5170 and app-default. Current owns acceptance.
Their source/test/assets owners are parallel; the PC-family documentation,
tools, version and task sequence remain unified. The separately admitted
`app-pc110` reuses the same Product/Machine route for the derived
DSTN firmware. Current owns the remaining qualification and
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
