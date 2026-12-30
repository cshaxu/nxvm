# M5 T618 Unified frontend refactor

## S1 admission

At 266037a7f6 the owner directed a single NXVM.EXE with A and a selected
App DLL with the required B/C/D components. P1 admits the [design review](../proposals/m5-unified-frontend.md).
The [active packet](../states/CURRENT.md#active-packet) owns execution.
No implementation or release change at admission.

## S1 audit

Three parallel read-only reviews covered the Windows host ABI, five PC
bindings and three specialized Apps. Coordinator rechecked the paths,
Ninja inputs and binary evidence independently at e9d3afb7af. See the
[design](../proposals/m5-unified-frontend.md#s1-recommended-architecture)
and [coverage ledger](../proposals/m5-unified-frontend.md#proposed-delivery-ledger).
The owner prefers no A edits and allows necessary Emulator adaptation.
No need to alter Emulator has yet been demonstrated.

### Evidence boundaries

- Read both existing Release compile databases (1129 x64 and 1033 x86
  records, including tests and tools) and 18 product LINK_LIBRARIES
  records. The cached trees predate some current RunOS changes. No build,
  new map, guest run or fresh ABI proof here.
- CMAKE_NM defined text prefixes in all 13 PC images show A, B, D,
  Base and exactly the intended Soft or WHP. RunOS retains Hotkey and
  Hardware without Debug, Machine or Product. Its cached runos.exe.map
  shows hotkey_policy.c and hotkey.c at lines 57 to 60 and Product calling
  Session at 88. MyRaidenII retains A, Base and Soft. Both MyNES images
  are stripped. Both composition objects reference emulator_product_run.
  Their link inputs and source support A-only use. No claim of complete
  archive extraction for binaries without maps.
- A read-only x64 nm -u survey of cached App and B/C/D objects found
  71 distinct A-prefixed references (41 Lib, 5 KVM, 25 Emulator). MyNES
  touched 31, MyRaidenII 27, RunOS 41, ibmpc-product 14 and nxvm-machine
  20. Prefix counts overlap across consumers. They are not the export
  list. Resolve actual references after LTO, inline expansion and variant
  selection. Review any exported data, forwards and CRT dependencies.
- PC source chain is app-*/main.c through nxvm-product/composition/startup.c
  and ibmpc-product/entry.c. Both keep automatic storage through a synchronous
  call. The other three interactive calls are in app-mynes/product/composition.c,
  app-myraidenii/product/composition.c and app-runos/product/main.c.
  emulator/product/composition.c owns creation, configuration and unwind.
  emulator/session/session.c dispatches KVM first, then unhandled hotkeys.
  kvm/session/session.c owns interface and fullscreen preference.
- RunOS machine/session.c uses a separate publisher and Machine on the
  pipe path, including a distinct firmware input. Its optional NAT module
  uses the EXE directory. Keep NAT separate from VM selection. Preserve
  DPI and QoS setup before first window, native handle checks and existing
  redirected output. X sends a power event with pause fallback. Exit on
  shutdown completion, not every STOPPED notification.
- Audit lib/types/memory_interface.h inline allocation, app-*/product/config.c
  storage reads and nxvm-product/composition/ini.c document release before
  DLL adoption. ibmpc-product/CMakeLists.txt attaches A publicly to Hotkey
  and Command and also uses private storage links. Static library PRIVATE
  does not prove exclusion from a final link. Replace fixed main assertions
  in cmake/nxvm/verify_integration_ini_boundary.cmake only with equivalent
  per-backend ownership and launch tests. Keep standalone checks independent.

### Eight design checks

| Gate | Disposition and proof obligation |
| --- | --- |
| Performance | No new frame copy proposed. Measure imports, cold start, CPU, memory, frame timing and incremental invalidation before cutover. |
| Complexity | Single active DLL, one public query, one synchronous launch. No runtime backend switch state. |
| Boundaries | Process and A in EXE. App, B/C/D policy and guest in DLL. Loader rule still needs a decision. |
| Simplification | Preserve Product, monitor, Session and KVM dispatch. No duplicate host service table or cloned event loop. |
| Dependencies | Verify import-only A edges and no outer EXE members. No SoftPC workspace dependency. |
| Test ownership | Host tests exercise rejection and failure. Each of the eight Apps owns parity for every listed variant. |
| Delivery | Extend existing three entries and scoped validation. Retain T616 isolation and current release matrix until new gates pass. |
| Symmetry | Matching app-* source, test and target names. Common ABI with explicit width and engine differences. |

### Decisions before implementation

Approve or revise the loader exception versus upstream Lib, lockstep EXE
imports versus independent ABI, per-width layout and 18 VM variants,
configuration separation and text versus native menu scope. Preserve the
current no-DLL rules until the owner approves a coordinated rule change.
Current S1 outputs are a design and migration plan only.
