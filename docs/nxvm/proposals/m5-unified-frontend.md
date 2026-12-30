# M5 T618 Unified Windows frontend and VM backends

## Approved direction

NXVM.EXE reads NXVM.INI, selects one VM DLL and owns application assembly,
the cooked monitor console and the VM KVM session. Each existing App becomes
a backend. Product commands, menus, hotkeys, configuration and guest policy
come from the selected DLL. Keep the frontend independent of guest families.
This is the migration target. Current fixed products remain the release
baseline until the replacement passes qualification.

| Owner | Implementation | Contract |
| --- | --- | --- |
| Frontend, A | lib, kvm, emulator | One implementation per process. Own host services, INI mechanism, monitor I/O, presentation, input routing, session lifetime and teardown. |
| VM DLL, B | x86-debug, ibmpc-product | Link as needed. Contribute PC commands, help and hotkeys without moving PC policy into the host. |
| VM DLL, C | x86-core-base, x86-core-soft, x86-core-whp | Keep supported CPU and ABI combinations. CPU selection is separate from VM selection. |
| VM DLL, D | nxvm-hardware, nxvm-machine, nxvm-product | Link only the hardware, machine and product facilities the App consumes. |
| VM DLL, App | app-specific code and assets | Construct guest, provide configuration and extensions and select product-specific policies. |

The five traditional PC Apps are app-nxvm, app-my5160, app-my5170,
app-mypc110 and app-myob300. Also cover app-runos, app-mynes and
app-myraidenii. Preserve RunOS power and close behavior, independent guest
lifecycle, NES input reset and arcade controls. Do not add PC dependencies
to non-PC products. Inventory any separately admitted App before cutover.

## S1 design review

1. Map process entry, current CMake targets, actual object extraction,
   direct A calls, data and callback lifetimes for each App and width.
   Distinguish guest backends from software and WHP CPU choices.
2. Trace initialization, monitor and VM focus, menu and command registration,
   help, hotkeys, close, reset, power, failure unwind and exit. Use the
   existing session routing once. Reconcile PC Entry ownership with the
   host composition root without loading a second application loop.
3. Compare an EXE export and import library against a versioned host service
   table for existing A consumers. Specify one C ABI, version and size
   checks, calling convention, handle ownership, buffer release, errors,
   thread shutdown and callback lifetime. Prove no private A implementation
   in DLLs, no B/C/D implementation in the EXE and no cross-module free.
   Distinguish headers and inline contracts from linked implementations.
   The standing rule reserves general loader services to Lib. Coordinate any new A
   capability upstream before changing frozen packages.
4. Propose the backend key, stable IDs and trusted installation-relative
   DLL resolution. Separate host settings from backend fields. Cover
   missing, unknown, incompatible and wrong-width selections without
   silently selecting a different guest. Decide configuration and asset
   roots, migration of existing INIs, x86/x64 layout and WHP eligibility.
5. Present a rule delta for the current no-DLL product and fixed selection
   clauses in [Architecture](../design/ARCHITECTURE.md), [Roadmap](../design/ROADMAP.md),
   [UI](../design/UI.md) and the [release rules](../../rules/EXECUTION.md#required-release-variants).
   Route shared rule changes through governance before implementation.
   Resolve ABI choice and delivery matrix with the owner.

## Subsequent work

After design approval, qualify one vertical slice, then the remaining PC
profiles, RunOS and non-PC backends. Require positive and negative loader
tests, API and import checks, startup and teardown fault injection,
monitor and KVM regressions, equivalent guest behavior and native coverage.
Compare startup, memory, frame cadence and incremental rebuilds. Extend
the existing delivery tools for complete host and DLL sets, identities,
asset isolation and clean deployment before retiring any old entry.
Keep current app-* build target names distinct from publication filenames.
No live backend swapping or arbitrary plugin discovery is assumed.

## S1 recommended architecture

This design is ready for owner review. No loader, new component, ABI,
configuration or publication rule is in effect. Keep all A source, tests,
build files and manifests unchanged in the first design. Treat any Emulator
change as a separate evidenced proposal. Keep B synchronized with SoftPC.

### One process and one session owner

```text
NXVM.INI -> NXVM.EXE (app-host, proposed)
             | select, validate and activate one VM DLL
             v
             app-* DLL -> chosen B, C and D leaves
             | prepare guest and policy, then synchronous call
             v
NXVM.EXE  emulator_product_run(definition)
             +-- Machine wrapper <-> DLL driver and guest
             +-- publisher -> Emulator Session -> KVM Session
             |                                    +-- Console
             |                                    +-- Window
             +-- cooked Monitor -> command provider -> DLL capabilities
             +-- ordered shutdown -> return to DLL -> return to main
```

The EXE owns process entry, service implementations, registration mechanism,
presentation and the application loop. The DLL owns guest construction,
product configuration and the capabilities offered to that loop. Call direction
changes during activation. Static imports go from the DLL to the EXE. The
EXE never statically imports a guest or links B/C/D. A knows no backend IDs.
Guest I/O stays on existing Machine, publisher, storage and frame contracts.
Do not marshal frames or dispatch each CPU instruction through a new ABI.

Keep app-nxvm for the default PC DLL. Use a separate app-host target with
matching src/app-host and test/app-host roots and output name NXVM.EXE.
Prefer a repository-owned composition header nxvm_backend_interface.h
shared only by host and backend entry targets, with explicit include,
install and test ownership. Keep it outside A and avoid sibling App imports.
No additional public runtime.
The host never includes a guest header. Use existing app-* targets for
backend roots and named implementation variants. No third-party SDK.

### Selection and identity

Proposed example in the host directory, separate from product options.

```ini
[vm]
backend=mypc110
engine=whp
```

Use Lib INI once for the host file. Require exactly one known backend ID.
For a multi-engine selection require an explicit engine. Single-engine IDs
can omit it. Reject duplicates, missing or unknown IDs, paths as IDs,
unrecognized values and unsupported pairs. A host may reject incompatible
requests before any guest initialization. No silent software fallback.
Use one deployment inventory to derive valid IDs, architecture, engine,
file name and expected ABI. No directory scan or configurable code path.
Each package uses its own NXVM.EXE and NXVM.INI. Keep installed code and
mutable state separate. Suggested layout for a writable portable install:

```text
x64/NXVM.EXE
x64/NXVM.INI
x64/vm/mypc110-soft.dll
x64/vm/mypc110-whp.dll
x64/vm/mynes.dll
x64/vm/runos.dll
x64/products/mypc110/mypc110.ini
x64/products/nxvm/nxvm.ini
x64/products/runos/runos.ini
x64/vm/network/runos-nat.dll
x86/NXVM.EXE
x86/NXVM.INI
x86/vm/...
x86/products/...
```

On Windows nxvm.ini and NXVM.INI in one directory collide. Keep VM settings
and media relative to the selected product root, with explicit guest and
state paths. Preserve existing read-only assets, permissions and user files.
No process-wide chdir. Preserve each App's parsing of arguments, values,
defaults and error codes. Keep existing supported relative media anchors
and absolute paths. The host passes an absolute product root. Replace
EXE-adjacent assumptions in NXVM Product startup and CMOS, all three other
product/config.c readers, RunOS firmware, runvbe.img and nested NAT loader.
Never resolve code from a writable media root. In protected installations
keep NAT under the trusted backend installation and supply an independent
writable state root. Resolve old paths during an explicit migration with
collision checks. Keep Soft and WHP configurations separable. No automatic
rewriting of user INIs, ROMs, VHDs, CMOS, snapshots or battery saves.

### Minimal activation ABI

Use a first-party, same-release C ABI. One exact undecorated DLL export
nxvm_backend_query_v1 retrieves an immutable descriptor. Proposed shape,
subject to compiler probes, with explicit cdecl on x86 and native x64 ABI.

```text
query_v1(host_contract, out_descriptor) -> fixed-width status
host_contract = size, ABI major/minor, machine width, contract fingerprint
descriptor    = size, ABI major/minor, fingerprint, ID, engine, capabilities,
                launch
launch(request) -> signed 32-bit process result
request       = size, absolute product and state roots, argument views,
                startup mode and validated host identity
```

Validate sizes before reading fields. Bound strings, set maximum counts,
reject null mandatory entries, incompatible major, insufficient minor,
bad width, incompatible layouts and unrecognized required capabilities.
Use explicit encoding and lengths for new strings. Arguments, descriptors
and callbacks have documented borrowing scopes. Match struct size, alignment,
offsets, calling convention, public API revision, compiler options and
environment on both sides, including embedded A contracts. Check the
fingerprint before calling any A-dependent operation. No C++ objects, raw
session internals, public CPU state, CRT FILE handles or mutable globals
in this export. A successful query has no side effects. Do not create
windows, initialize services or call the host during loader initialization.

The existing public A interfaces form a second, **link-time** part of the
same ABI. A small query alone cannot stabilize their structs. Start with
a versioned, reviewed list of functions exported by NXVM.EXE and its build-only
import library. Retain only public functions required by the selected set,
including DLL-only references, and check the final PE after LTO and stripping.
Keep an invariant export set for one ABI and width so installing a different
backend does not require editing the EXE. A new required export changes
the host contract. Check import descriptors against the actual NXVM.EXE
basename. Do not rename a linked host after creating its import library.

| Option | Tradeoff | Decision |
| --- | --- | --- |
| EXE exports and import library | Preserves existing A calls and PC entry. Requires release lockstep and real loader tests. | First prototype |
| Host services table | Explicit negotiation, suitable for independent plugins. Requires auditing and redirecting existing A calls including B and D. | Reconsider only for independent releases |
| Shared A DLL | One implementation but adds an installed runtime outside EXE. | Excluded by ownership |
| Static A copy per backend | Duplicates state and teardown. | Reject |

At configure time keep normal static leaf names and usage requirements
for standalone tests. Prototype an isolated backend CMake graph with
explicit A interface targets for header requirements and the matching
host import library. Supply all expected A leaf names before B/C/D
configuration or fail. Inspect PUBLIC, PRIVATE, LINK_ONLY, INTERFACE_SOURCES,
target objects and final link lines. Reject a fallback add_subdirectory
that builds A in a DLL. Avoid exporting all symbols, hard-coded cache paths
and aliases that hide an implementation. Verify EXE export support with
the pinned toolchain using [CMake ENABLE_EXPORTS](https://cmake.org/cmake/help/v4.4/prop_tgt/ENABLE_EXPORTS.html).
Use explicit export lists and inspect actual retained members. If a single
canonical graph can distinguish providers without modifying upstream,
prefer it. Separate configurations must not duplicate identical producers.

### Platform and trust boundary

No generic load/open/symbol API was found in Lib. RunOS NAT is a product-local
precedent, not a general service. Default proposal for unchanged A requires
a narrowly approved Windows bootstrap exception for app-host alone, limited
to selecting and activating the packaged module. Keep business policy out
of native code. If the Lib-only host rule remains absolute, request upstream
Lib primitives and block that slice pending agreement. Emulator cannot
legitimately supply Win32 loading. Do not introduce a local Lib fork.

Use an absolute trusted installation path and restrict dependency lookup
to the approved DLL directory and System32. Check intended machine type,
manifest identity and integrity before loading, then exact exports and
the descriptor after loading. The OS resolves imports and can run module
initializers before query. Use trusted, access-controlled distribution and
reject unapproved redirection. A mutable checksum next to a mutable DLL
is no trust anchor. In-process code has host privileges. Fail closed on
missing dependencies and distinguish loader, ABI, configuration, guest
startup and teardown failures. See [Windows loader behavior](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw).

### Lifetime and interaction

1. Establish the executable root, validate the selection and query the
   chosen backend. Apply requested DPI, scheduling and console policy before
   creating windows. Preserve redirected handles and noninteractive output.
2. Enter launch synchronously. The backend prepares its private guest,
   driver, identity and policy. Keep PC startup and ibmpc_product_run inside
   the DLL. Call the imported emulator_product_run in the EXE directly.
   This retains the PC stack context while the session runs. Never return
   a definition pointing at a finished stack frame. Before handoff the DLL
   unwinds its own allocations. Validate required fields before calling A.
3. Existing Emulator Product creates the publisher and Machine wrapper,
   binds the driver and invokes configure. The backend populates existing
   options. The EXE creates the Session and installs completion sinks.
   Retain current event ordering, generation filtering and prompt ownership.
4. Emulator owns cooked line editing through the existing console path,
   syntax, lifecycle checks, help formatting and prompt. Backends provide
   actions, descriptions, optional commands and close policy. KVM handles
   display, fullscreen and mouse release before unhandled hotkeys reach
   policy. Never install a second IFMPDT table or an extra input loop.
5. Start with the existing text command/help model for menus. If a native
   menu is required, the backend supplies action ID, label, enablement and
   shortcut intent using the same command authority. Host renders and
   submits via the existing queue. Reject conflicting IDs and bindings.
   The current help map is not a native menu API. Prototype any missing
   neutral event seam separately, with no PC types in A.
6. After each configure attempt, unconfigure releases command bindings.
   Then shutdown, Session destruction, unbind, Machine destruction, guest
   destroy and publisher disposal follow existing order. Generic setup
   failure before configure does not imply unconfigure. Preserve PC save
   rules and sticky errors. Only the owning side frees each allocation.
   Use caller buffers or paired host release for A-owned storage reads,
   including product INIs and RunOS kit. Header inline lib_release calls
   free in the caller. Audit each ownership transfer, not just CRT flags.
7. Pin one activated module until process exit. A failed join can retain
   workers after run returns. Keep all potentially borrowed state alive,
   including backing configs, device links and callbacks. No unconditional
   FreeLibrary, second destroy or restart in that process. Pinning code
   alone cannot protect dead stack data. Keep long-lived state in owned
   storage. Process exit is distinct from guest reset or stop.
8. RunOS redirected I/O bypasses interactive Product today. Keep its
   headless firmware flag and line protocol. Move neutral publisher,
   wrapper, state sink and join sequencing to a host path only if it
   can preserve the ordering. Pass bounded operations to RunOS policy,
   not a new public raw Machine pointer. Do not manufacture a window.
   Use an Emulator adaptation only after a failing reproduction shows
   an existing public operation is insufficient.

### Proposed delivery ledger

Each named App and engine below is a separate coverage unit on each
listed width. All consume A from the EXE. Listed B/C/D are private
dependencies in the VM DLL. Each row is pending a real executable test.
No second software CPU target is a substitute for WHP.

| App ID | Engines and widths | B | C | D | Product regression owner and marker |
| --- | --- | --- | --- | --- | --- |
| nxvm | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | NXVM default AT boot, monitor, floppy, INFO and SPEED |
| my5160 | soft x86/x64 | Debug and PC | Base and Soft | All | XT 360K firmware and setup |
| my5170 | soft x86/x64 | Debug and PC | Base and Soft | All | AT 1200K firmware and CMOS |
| mypc110 | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | 486SX, PCMCIA, audio, CMOS, DSTN and fresh plus lifecycle desktop |
| myob300 | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | Card identity, CMOS, Ctrl+Alt+O and desktop |
| mynes | native x86/x64 | None | None | None | MyNES cartridge change, battery save, input reset, turbo, snapshot, debug |
| myraidenii | soft x86/x64 | None | Base and Soft | None | MyRaidenII Window only, ROM identity, PCM, controls and Esc |
| runos | whp x64 preview | PC Hotkey only | Base and WHP | Hardware only | RunOS S5/APM, X power event, auto-start, viewport, native and pipe, NAT |

Native for MyNES means no x86 CPU selection. Ship one NXVM.EXE per width
and propose seven x86 and eleven x64 VM DLLs including the preview. Existing
auxiliary tools, guest payloads and optional NAT are separate. This increases
the primary PE count to 20. The goal is common frontend ownership.
Combining Soft and WHP inside one DLL requires new CPU dispatch and symbol
isolation and risks loading WHP on software-only hosts. Defer that choice.

### Migration and verification order

- First resolve the rule changes and prototype the ABI against MyNES on
  both widths. Pair with one default PC Soft slice before generalization.
  Confirm EXE exports, direct A imports, no B/C/D leakage and error handling.
- Migrate the five PC bindings and actual WHP variants. Keep IBM PC Entry
  inside PC DLLs and verify startup failure, late save and extension order.
  Qualify MyRaidenII separately. Coordinate RunOS only after its active
  work is isolated. Exercise interactive and pipe modes separately.
- Keep existing artifacts side by side in separate roots until parity.
  Extend the existing build, test and publication entries, identity and
  isolated workspace rules. Stage matched EXE/DLL sets, test failed install
  recovery and preserve other writers and user files. Only replace old
  receivers after owner approval and complete Windows Large acceptance.
- For each unit check startup, valid and invalid config, missing DLL,
  wrong arch, dependency absence, ABI mismatch, wrong ID, duplicate actions,
  bind/configure failure, input, pause/resume, reset, stop, clean exit and
  shutdown failure. Force a pending callback at teardown. Check absence of
  any second session and verify correct ownership of allocated buffers.
  Compare real CLI, monitor, display, focus, power and exit observations.
- Require per-image link maps, import and export inventory, extraction and
  compile database review. Reject A implementation objects in DLLs and B/C/D
  members in EXE, including transitive and LTO paths. Distinguish inline
  value helpers from stateful implementations. Exercise separate negative
  fixtures for wrong imports, outward includes and hard-coded product IDs.
- Compare matched releases serially with identical guest data, toolchain,
  CPU and display mode. Predeclare initialization to first prompt or first
  frame, CPU time, working set, frame intervals and rebuild counts. Separate
  first use from warm runs, alternate five warm pairs after warmup, retain
  individual samples and dispersion. Set per-product regression budgets
  before execution. Preserve all current guest-specific acceptance gates.

NXVM owns loader and contract negatives, Shared owns graph and isolation
checks, each product owns its real checkpoints. Accept a row only with linked
receipts and direct parity evidence. Record non-applicability with a reason.
Blocked rows need a named prerequisite and owner, deferred work an explicit
approved receiver. Expand the ledger on new evidence before further work.
No cutover with a missing variant, unexplained regression, unverified
failure path or unapproved exception. No performance gain claimed at S1.
