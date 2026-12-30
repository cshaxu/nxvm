# M5 T618 Unified Windows frontend and VM backends

## Approved direction

Each host reads nxvm.ini, selects one VM DLL and owns application assembly,
the cooked monitor console and the VM KVM session. Each existing App becomes
a backend. Product commands, menus, hotkeys, configuration and guest policy
come from the selected DLL. Keep the frontend independent of guest families.
This is the migration target. Current fixed products remain the release
baseline until the replacement passes qualification.

| Owner | Implementation | Contract |
| --- | --- | --- |
| Frontend, A | lib, kvm, emulator | One implementation per process. Own host services, INI mechanism, monitor I/O, presentation, input routing, session lifetime and teardown. |
| VM DLL, B | x86-debug, ibmpc-product | Link as needed. Contribute PC commands, help and hotkeys without moving PC policy into the host. |
| VM DLL, C | x86-core-base, x86-core-soft, x86-core-whp | Keep supported CPU and ABI combinations. The selected binary fixes the CPU variant. |
| VM DLL, D | nxvm-hardware, nxvm-machine, nxvm-product | Link only the hardware, machine and product facilities the App consumes. |
| VM DLL, App | app-specific code and assets | Construct guest, provide configuration and extensions and select product-specific policies. |

The five traditional PC Apps are app-nxvm, app-my5160, app-my5170,
app-mypc110 and app-myob300. Also cover app-runos, app-mynes and
app-myraidenii. Preserve RunOS power and close behavior, independent guest
lifecycle, NES input reset and arcade controls. Do not add PC dependencies
to non-PC products. Inventory any separately admitted App before cutover.

## Implementation batches

Owner approval at 6ab87cca5d covers the following serial acceptance
batches. Parallel research and preparation may overlap. The same Windows
Large result must cover the integrated tree at S15. Do not retire an
existing acceptance case until its replacement proves the same checkpoint.

| S | Delivery | Required evidence |
| --- | --- | --- |
| S5 | ABI and rules | Ownership, sizes, diagnostics and lifetime |
| S6 | Shared host, Windows graph and exports | Loader negatives, service imports, isolated fixture |
| S7 | MyNES | Both widths, cartridge and input lifecycle |
| S8 | NXVM | PC composition, debug and both CPU implementations |
| S9 | My5160, My5170, MyPC110 and MyOB300 | All ten variants and device gates |
| S10 | MyRaidenII | Both widths, images, window and input |
| S11 | RunOS | WHP preview, power, console and networking |
| S12 | Configuration and assets | One installed file and isolated media |
| S13 | Build, integration and publication | Affected pairs, receipts and private roots |
| S14 | Legacy removal | No old entry, fallback or orphan gate |
| S15 | Cutover | Complete Windows Large, maps, hashes and audit |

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
4. Specify literal backend filenames and trusted installation-relative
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

S2 supersedes the S1 package layout and per-App INI proposal. The owner
accepted the remaining direction. S3 supersedes S2 selection and section
syntax and requires an App-independent host throughout. S4 reserves only [vm]
for the frontend.

S5 authorizes staged implementation. Installed receivers remain at the
last qualified baseline until acceptance. Keep all A source, tests,
build files and manifests unchanged in the first design. Treat any Emulator
change as a separate evidenced proposal. Keep B synchronized with SoftPC.

### One process and one session owner

```text
nxvm.ini -> nxvm32.exe or nxvm64.exe (app-host, proposed)
             | select, validate and activate one VM DLL
             v
             app-* DLL -> chosen B, C and D leaves
             | prepare guest and policy, then synchronous call
             v
Host EXE  emulator_product_run(definition)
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
matching src/app-host and test/app-host roots and output names nxvm32.exe and nxvm64.exe.
Prefer a repository-owned composition header nxvm_backend_interface.h
shared only by host and backend entry targets, with explicit include,
install and test ownership. Keep it outside A and avoid sibling App imports.
No additional public runtime.
The host never includes a guest header. Use existing app-* targets for
backend roots and named implementation variants. No third-party SDK.

### Selection and identity

The approved destination is a single assets directory. Both Windows hosts
read the same assets/nxvm.ini. Use the exact DLL basename supplied by [vm] backend
beside the running EXE. Reject missing names, paths, redirection, missing
files and incompatible PE width. Never infer a suffix, probe alternatives,
scan directories, select a default or translate an ID. The host treats
even the WHP suffix as opaque. The DLL checks its runtime prerequisites.

Adding or removing an App must require zero host edits, regeneration,
recompilation or relinking. No embedded or generated guest catalogue,
App-specific schema, menu, hotkey, resource, startup switch or policy
branch in the EXE. The host consumes generic capabilities and callbacks.
Descriptor identity is evidence only. The following table belongs to
packaging and tests only and cannot be a host build or lookup input.

| ID | nxvm32.exe | nxvm64.exe | nxvm64.exe with WHP |
| --- | --- | --- | --- |
| nxvm | nxvm32.dll | nxvm64.dll | nxvmwhp.dll |
| my5160 | my516032.dll | my516064.dll | — |
| my5170 | my517032.dll | my517064.dll | — |
| mypc110 | mypc11032.dll | mypc11064.dll | mypc110whp.dll |
| myob300 | myob30032.dll | myob30064.dll | myob300whp.dll |
| mynes | mynes32.dll | mynes64.dll | — |
| myraidenii | myraidenii32.dll | myraidenii64.dll | — |
| runos | — | — | runoswhp.dll (preview) |

All listed binaries are direct children of assets. Keep the preview
designation in metadata. No width, vm or product directory for installed
programs. Only the RunOS DLL requests its optional NAT helper
by trusted name beside the host. Preserve non-code resource and state directories where
required. The 18 VM count excludes ancillary dependencies. Intermediate
objects, import libraries, tests and build tools stay outside assets.

### Single configuration

One assets/nxvm.ini describes one launch. These are alternative examples.
Replace the backend settings when changing to an incompatible schema.

```ini
[vm]
backend=mypc110whp.dll
console_control=1
display=window
initial_full_screen=0

[machine]
memory_kib=20480
fixed_disk0=media/pc110.img
floppy_disk0=media/boot.img
```

```ini
[vm]
backend=mynes64.dll
console_control=1
display=window
initial_full_screen=0

[machine]
rom=media/game.nes
```

- Only [vm] belongs to the EXE. Put backend, console_control, display,
  initial_full_screen and every other frontend setting there. The EXE
  validates [vm] keys and values and owns their defaults. No other
  section may override host settings. No section may carry an App prefix.
- Read once with Lib INI. Apply common syntax and duplicate checks.
  Pass all sections except [vm] in a bounded, borrowed read-only view
  to the selected DLL before guest creation. Preserve section boundaries.
  The EXE neither requires [machine] nor recognizes any App section name.
  A new App section needs no host change. Only the DLL decides required
  sections, supported keys, defaults, ranges and section/key diagnostics.
  No second parser, per-App startup INI, inactive profiles or settings mirror.
- Standardize semantics in backend contracts and fixtures. Use lowercase
  keys, 0/1 booleans, unsigned decimal KiB and paths relative to the INI
  directory without chdir. Preserve absolute media paths. PC backends use
  memory_kib, fixed_disk0 and floppy_disk0 in [machine], with separate
  fixed_disk0_mode and floppy_disk0_mode where needed. Keep device limits,
  storage permissions, boot order and ROM checks in DLLs. MyNES accepts
  only rom in [machine]. The EXE has no list of these machine fields.
- Migrate the seven tracked settings files and local RunOS contract into
  alternative test inputs for one installed file. Convert MiB exactly to
  KiB, split path|mode, normalize floppy slot names and preserve resolved
  paths, display choices and effective access. Check firmware, CMOS,
  runvbe.img, snapshots, battery saves, network helper and writeback.
  Preserve comments and concurrent edits on supported saves. Never
  overwrite user settings on private publication. Keep the previous
  installation intact until verified migration and cutover.

### App verification scope

Build each host once. Record hashes and build graph inputs. Add a trusted
ABI-compatible fixture DLL with an unfamiliar basename, a new section and key
and a unique menu action after the build. Select it by filename, verify the
action and remove it. The same selection must now fail without fallback.
Select an existing DLL again and verify its own menu and schema. Assert
unchanged EXE hashes, no host build steps, no App inputs in the host graph
and no guest registry in host source or generated resources. Test wrong
width, path input and obsolete selectors. Verify the host rejects an
unknown [vm] key and passes unfamiliar sections intact. Verify the DLL
rejects unsupported sections, prefixed sections and foreign keys. Check
that a same-named App key cannot affect any frontend setting.

Preserve layered component tests, assertions and fault injection. Rework
integration fixtures to run the real matching host in a T616 private root
with the selected DLL, its declared dependencies, an isolated nxvm.ini and
private mutable media. No edits to the live INI or global CWD. Assert actual
module path, PE, digest, variant and guest checkpoint. Reject missing, swapped
and incompatible modules. Do not rely on the EXE stem for guest identity.

| Change | Required verification after cutover |
| --- | --- |
| Private App only | Rebuild and publish its affected DLL set. Run that App's units, mandatory gates and its DLL integrations with a verified compatible host. Keep other receipts and artifacts unchanged. |
| Variant only | Narrow to a single variant or width only with proof that no sibling consumes the input. Otherwise cover all App variants. |
| Private fixture | Exercise corresponding App paths, including any other owner sharing that fixture. |
| B/C/D package | Run changed package tests and the union of real consumers, including test-only consumers. |
| Host, A, ABI, common schema, shared loader or selection rules | Revalidate every affected pair. Full matrix for global or uncertain impact, explicit full acceptance and cutover. |

A My5160-private change covers my516032.dll and my516064.dll only.
PC110-private work normally covers three DLLs. A RunOS-only change covers
runoswhp.dll and its preview gates. Separate backend metadata and test
fixtures from global schema inputs. Keep stable host ABI fingerprints
independent of individual guest build dates and Git HEAD. Record compatible
host and DLL hashes per tested pair in delivery evidence outside the EXE.
Do not embed all DLL hashes into the host or regenerate a shared file
for a private rebuild. Preserve integrity checks with independently
verifiable package evidence. Reuse only a proven matching host, rebuilding
missing prerequisites as needed. Keep the current verification tiers and
owner isolation. Full depth on a private App covers that App's integrations.

### Minimal activation ABI

Use a first-party, same-release C ABI. One exact undecorated DLL export
nxvm_backend_query retrieves an immutable descriptor. Proposed shape,
subject to compiler probes, with explicit cdecl on x86 and native x64 ABI.

```text
nxvm_backend_query(void) -> borrowed descriptor pointer
descriptor    = size, ABI revision, identity, launch
launch(request) -> signed 32-bit process result
request       = argc, argv, directory, ini_path, non-vm pairs, count,
                console_control, display, initial_full_screen
```

Validate sizes before reading fields. Bound strings, set maximum counts,
reject null mandatory entries, mismatched ABI revision,
bad width and incompatible layouts.
Use explicit encoding and lengths for new strings. Arguments, descriptors
and callbacks have documented borrowing scopes. Match struct size, alignment,
offsets, calling convention, public API revision, compiler options and
environment on both sides, including embedded A contracts. Bind the ABI revision to these layout checks before calling A. No C++ objects, raw
session internals, public CPU state, CRT FILE handles or mutable globals
in this export. A successful query has no side effects. Do not create
windows, initialize services or call the host during loader initialization.

The existing public A interfaces form a second, **link-time** part of the
same ABI. A small query alone cannot stabilize their structs. Start with
a versioned, reviewed list of functions exported by the matching host and its build-only
import library. Freeze the approved public A service surface independently of installed
Apps, retain DLL-only references, and check the final PE after LTO and stripping.
Keep an invariant export set for one ABI and width so installing a different
backend does not require editing the EXE. A new required export changes
the host contract. Check import descriptors against the actual EXE
basename for that width. Do not rename a linked host after creating its import library.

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
   including the shared configuration and RunOS kit. Header inline lib_release calls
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

Each named App and variant below is a separate coverage unit on each
listed width. All consume A from the EXE. Listed B/C/D are private
dependencies in the VM DLL. Each row is pending a real executable test.
No second software CPU target is a substitute for WHP.

| App ID | Variants and widths | B | C | D | Product regression owner and marker |
| --- | --- | --- | --- | --- | --- |
| nxvm | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | NXVM default AT boot, monitor, floppy, INFO and SPEED |
| my5160 | soft x86/x64 | Debug and PC | Base and Soft | All | XT 360K firmware and setup |
| my5170 | soft x86/x64 | Debug and PC | Base and Soft | All | AT 1200K firmware and CMOS |
| mypc110 | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | 486SX, PCMCIA, audio, CMOS, DSTN and fresh plus lifecycle desktop |
| myob300 | soft x86/x64, whp x64 | Debug and PC | Base plus selected CPU | All | Card identity, CMOS, Ctrl+Alt+O and desktop |
| mynes | native x86/x64 | None | None | None | MyNES cartridge change, battery save, input reset, turbo, snapshot, debug |
| myraidenii | soft x86/x64 | None | Base and Soft | None | MyRaidenII Window only, ROM identity, PCM, controls and Esc |
| runos | whp x64 preview | PC Hotkey only | Base and WHP | Hardware only | RunOS S5/APM, X power event, auto-start, viewport, native and pipe, NAT |

Native for MyNES means no x86 CPU selection. Ship two hosts with seven x86 and eleven x64 VM DLLs including the preview. Existing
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
  wrong arch, dependency absence, ABI mismatch, package identity mismatch, duplicate actions,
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
