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
   Only Lib may implement host loader primitives. Coordinate any new A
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
