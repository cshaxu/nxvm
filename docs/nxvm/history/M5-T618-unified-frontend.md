# M5 T618 Unified frontend refactor

## S1 admission

At 266037a7f6 the owner directed a single NXVM.EXE with A and a selected
App DLL with the required B/C/D components. P1 admits the [design review](../proposals/m5-unified-frontend.md).
The [original packet](#s1-brief) records the admission scope.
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

## S1 closure

P1 e9d3afb7af admitted the task. P2 b0657b4106 delivered the design,
consumer ledger and three parallel audits with independent coordinator
review. Four documentation gates, RunOS governance and diff checks passed.
The P2 remote matched. P3 closes design only. T618 stays open pending
owner review. No executable, build, release or product behavior changed.

## S1 brief

### M5 T618 S1 Frontend and backend contracts

| Field | Required record |
| --- | --- |
| Identifier Mode | New M5 T618 S1 after [T617 closure](../history/M5-T617-shared.md#task-closure). |
| Admission And Approval | Owner requested the unified Windows executable and DLL refactor and specified the A versus B/C/D split. Admit design first. |
| Objective | Define the host, VM DLL, configuration, lifetime, ABI and migration contracts for all eight Apps. |
| Non-goals | No production edits, package forks, release replacement, Linux build or RunOS task changes in S1. |
| Reference Baseline | 266037a7f6 after RunOS T44 S28 P5. Current fixed Windows receivers remain authoritative. |
| Candidate Proposal | [Unified Windows frontend](../proposals/m5-unified-frontend.md#s1-design-review). |
| Files And ABI Surface | NXVM proposal, history and states. Inspect Shared A through D, five PC Apps, RunOS, MyNES and MyRaidenII, their tests, tools and targets read-only. No ABI change yet. |
| Applicable Rules | [Reading set](../README.md#task-reading-set), system architecture, UI, roadmap, source policy, shared execution, architecture, coding and documentation. Resolve no-DLL and fixed release conflicts before cutover. |
| Verification | Trace actual links, callbacks and object ownership per App. Review eight quality gates, loader failures and release parity plan. Four documentation checks, RunOS governance, LF, diff, push and remote verification. |
| Expected Markers | A only in EXE, B/C/D only where required in VM DLLs. One monitor and KVM session owner, explicit per-App policy and width matrix. |
| Asset Needs | Existing source and records only. No new media or binaries. |
| Reporting Requirements | Architecture diagram, consumer table, ABI comparison, startup and teardown, rule changes, proposed migration order, tests, risks and owner decisions. |
| Stop Conditions | Conflicting owner work, ambiguous ABI ownership, lost product behavior or changes outside approved design scope. |
| Exit Criteria | Reviewable design and migration plan with all eight consumers accounted for and outstanding decisions explicit. Obtain design approval before implementation. |
| Original Owner Request | NXVM.EXE selects an App DLL through NXVM.INI. Frontend owns A, assembly, cooked monitor and VM KVM session. Backends own B/C/D, menus, shortcuts and product logic. |
| Similar-Issue Sweep | Check all process entries, duplicated A runtimes, monitor and session loops, callback lifetimes, backend variants, configuration and publication paths. |

## S2 contract review

The owner accepted the S1 direction with a [flat delivery](../proposals/m5-unified-frontend.md#selection-and-identity),
[single configuration](../proposals/m5-unified-frontend.md#single-configuration) and
[App verification scope](../proposals/m5-unified-frontend.md#app-verification-scope).
The executable selects the backend. nxvm32.dll and nxvm64.dll denote
the default PC guests. The sample section syntax and auto selection are
proposals. Keep unchanged A and isolate Windows bootstrap as proposed,
subject to the coordinated normative rule update before implementation.

Read the five PC profiles, MyNES and MyRaidenII defaults and the RunOS
reader. PC memory_kib and path plus mode differ from RunOS memory_mib
and a separate mode. Preserve effective settings by explicit conversion.
Check the underlying shared fixture consumers, including MyOB300 desktop
support used by PC110. Build rules and installed files remain unchanged.

## S2 closure

P1 7db0d37121 verified on master. Matched all eight app-* roots to
18 distinct names, 7 x86, 7 ordinary x64 and 4 WHP. Two host names and
one settings file are shared. Four documentation gates, RunOS governance,
LF and whitespace passed. P2 closes the planning step only. The next
implementation requires the coordinated rule changes described in S1.
No receiver or selection behavior has changed.

## S2 brief

### M5 T618 S2 Flat deployment and configuration contract

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S1](../history/M5-T618-unified-frontend.md#s1-closure). |
| Admission And Approval | Owner approved the design with flat assets, one INI and targeted App verification. |
| Objective | Align the proposed receiver names, unified configuration semantics, DLL selection and integration scope before implementation. |
| Non-goals | No source, build, test, artifact or normative rule edits. Do not change any installed configuration. |
| Reference Baseline | 4f24c16bb4 with two proposed host widths and eighteen VM variants. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM plan, status and history only. Inspect existing product readers, deployment and graph selection. No actual ABI edit. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check all eight product IDs, widths, engines and collision-free paths, configuration migration and targeted test examples. Four documentation gates, RunOS governance, diff and remote check. |
| Expected Markers | Two EXEs and eighteen backend DLLs directly in assets, one nxvm.ini, no separate App INIs, unchanged component boundaries. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Reviewed contract and test migration plan with no runtime edits. |
| Original Owner Request | Use nxvm32.exe and nxvm64.exe, flat DLL names with 32, 64 or whp suffixes, one grammar and meaning in nxvm.ini and isolated testing for private App changes. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S3 contract correction

The owner superseded the S2 selection and namespace examples. See
[selection](../proposals/m5-unified-frontend.md#selection-and-identity) and
[configuration](../proposals/m5-unified-frontend.md#single-configuration).
Keep package coverage outside the host graph. Both the configuration
schema for guest settings and any optional helper belong to the DLL.
An add, remove and reselect test with unchanged host bytes is required
before implementation acceptance. No product changes in this step.

## S3 closure

P1 a16cd7a9b5 verified on remote master. Checked the eight current App
roots, eighteen distinct delivery names and both alternative INI examples.
Four documentation gates, RunOS governance, LF and diff checks passed.
P2 closes design correction only. Runtime, graph and binary invariance
tests await implementation. T618 remains open.

## S3 brief

### M5 T618 S3 App-independent host and direct DLL selection

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S2](../history/M5-T618-unified-frontend.md#s2-closure). |
| Admission And Approval | Owner requires App additions and removals without any EXE changes. |
| Objective | Align the proposed receiver names, unified configuration semantics, DLL selection and integration scope before implementation. |
| Non-goals | No source, build, test, artifact or normative rule edits. Do not change any installed configuration. |
| Reference Baseline | 95028c7c51 with two proposed host widths and eighteen VM variants. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM plan, status and history only. Inspect existing product readers, deployment and graph selection. No actual ABI edit. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check all eight product IDs, widths, variants and collision-free paths, configuration migration and targeted test examples. Four documentation gates, RunOS governance, diff and remote check. |
| Expected Markers | Literal DLL basename, one unqualified machine section, opaque machine fields and an invariant EXE acceptance test. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Reviewed contract and test migration plan with no runtime edits. |
| Original Owner Request | Select a DLL by filename, remove the secondary selector, forbid App-prefixed sections and keep all App knowledge outside the EXE. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S4 configuration ownership

The owner superseded the proposed separate presentation section and
machine-only view. The [configuration contract](../proposals/m5-unified-frontend.md#single-configuration)
reserves [vm] for the host and delegates all remaining sections to the
chosen DLL. New sections must work without rebuilding the frontend.

## S4 closure

P1 810710cc66 verified on remote master. Both examples place all host
settings in [vm]. Checked eight App roots and eighteen filenames. Four
documentation gates, RunOS governance, LF and diff checks passed. Runtime
section forwarding and isolation remain implementation tests. T618 stays open.

## S4 brief

### M5 T618 S4 Single frontend section

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S3](../history/M5-T618-unified-frontend.md#s3-closure). |
| Admission And Approval | Owner assigns only [vm] to the EXE and every other section to the selected App. |
| Objective | Align INI examples, validation ownership, launch view and isolation tests. |
| Non-goals | No source, build, test, artifact or normative rule edits. Do not change any installed configuration. |
| Reference Baseline | fa94f318ea with two proposed host widths and eighteen VM variants. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM plan, status and history only. Inspect existing product readers, deployment and graph selection. No actual ABI edit. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check all eight product IDs, widths, variants and collision-free paths, configuration migration and targeted test examples. Four documentation gates, RunOS governance, diff and remote check. |
| Expected Markers | Only [vm] belongs to the host. Forward all other sections without a host schema. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Reviewed contract and test migration plan with no runtime edits. |
| Original Owner Request | Put console_control and all other frontend settings in [vm]. Let each App own all remaining sections. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S5 closure

P1 ff640f5d7a and P2 e8a6ae7c86 verified on remote master. Reviewed
the header independently with the host implementer. All four guide
gates, RunOS governance and diff checks passed. All eight products keep
their delivery rows. The former fixed release remains installed.
Eight checks for this design batch follow.

- Performance and complexity. One startup query, no hot-path dispatch.
  No new control-flow branch in a guest or A.
- Ownership and reduction. One descriptor, one settings view, no
  per-guest frontend tables or separate CPU selector.
- Direction and tests. Only scalar types enter the launch header. S6
  owns the independent host fixture and ABI negative cases.
- Execution and consistency. Isolate each variant under the same query
  name and run the complete integrated Windows gate at S15.

No runtime evidence claimed. The ABI uses an exact revision and matched
native layout. Compiler, loader and guest validation remain in S6 onward.

## S5 brief

### M5 T618 S5 Windows backend contract

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S4](../history/M5-T618-unified-frontend.md#s4-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Set the Windows ABI, assembly, product ownership and release rules for eight Apps. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | 6ab87cca5d with two proposed host widths and eighteen VM variants. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM design and task records. Shared execution and architecture rules and src/nxvm_backend_interface.h for all eight Apps. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check all eight product IDs, widths, variants and collision-free paths, configuration migration and targeted test examples. Four documentation gates, RunOS governance, diff and remote check. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Reviewed contract and test migration plan with no runtime edits. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S6 closure

P1 3d0c40716f, P2 d057a20a08, P3 bcb36b8fa2, P4 1e5050e213 and
P5 04b6a9834c verified on remote master. Both Release hosts passed
config and loader (4/4) plus both foreign-width negatives. Verified
the 272 exports per width and no guest implementation in either EXE.
Impact, publication, owners, desktop data, headers and nxvm-product
manifest and corpus passed. A local RunOS declaration first failed the
ownership gate. Moved the prototype to the launch header and rechecked.

Performance and complexity. Single pass at startup, bounded duplicate
checks for at most 512 records. No guest dispatch on the frame path.
Ownership and reduction. One loader, [vm] parser and A implementation.
Direction and coverage. Graph reviewed across 7 x86 and 11 x64 modules.
Isolated unknown, missing, removed, invalid and incompatible DLLs.
Efficiency and consistency. Private outputs exclude host refresh. Two
stamp cycles changed host bytes as expected. Standardized width naming.
No installed change. Module graphs alone do not qualify guest behavior.
S7 through S11 must finish guest entries before integrated compilation.

## S6 brief

### M5 T618 S6 Windows host and build graph

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S5](../history/M5-T618-unified-frontend.md#s5-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Build the shared frontend, service exports, backend graph and isolated loader tests. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | e8a6ae7c86 with two proposed host widths and eighteen VM variants. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | Shared app-host src/test, ABI, root CMake, gates and tools. NXVM, MyNES, MyRaidenII and runos product build and tests bind eight Apps to the host. NXVM task records. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Build both hosts, inspect exports and graph, exercise unknown DLL, config, wrong width, missing and ABI errors. Verify each real DLL at its migration step. Four documentation gates, RunOS governance, diff and remote check. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Host isolation and targeted loader gates pass. Real guest tests follow in S7 through S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S7 closure

P1 561a5f56ea and P2 c690a0cbe5 verified on remote master. Both
widths passed config, composition and battery failure (6/6), NROM text
and graphics (20000 slices, 526 frames each, no trap), controller and
real host monitor start, pause, resume, stop, eject, rejected restart and
exit. Invalid section and missing ROM rejected. The first x86 load failed
on an undeployed libgcc dependency. Static compiler support corrected it.
Checked PE, one export, import source, link maps and stamp on both DLLs.

Performance and complexity. No repeat INI traversal. Reviewed production
subset 314 to 296 lines and 11 to 10 functions. No timing claim.
Ownership and reduction. Only cartridge validation remains in the App.
Direction and coverage. Header check passed. Keep original diagnostics
and add real product launch with private ROM. Efficiency and consistency.
Host bytes stable across private rebuilds, same ABI on both widths.
The remaining cartridge matrix is part of S15.

## S7 brief

### M5 T618 S7 MyNES backend

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S6](../history/M5-T618-unified-frontend.md#s6-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | MyNES backend. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | S6 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. MyNES src/test, Shared owner media, bindings and PE checks. Select the same host contracts on both widths. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Test the MyNES DLLs, configuration, real cartridge and input with both hosts. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S8 closure

P1 f3887c8fd7 and P2 04c695b59a verified on master. The default PC
produced nxvm32.dll, nxvm64.dll and nxvmwhp.dll. All three passed PE,
timestamp, imports, map and single-export checks. Both hosts launched
the renamed software DLL with a decoy CWD and exercised INFO, SPEED,
help and exit. Both standalone nxvm-product suites passed 9/9 after
fixing an output role name in the fixture and rerunning the boundary gate.

Performance and complexity. Startup processes four bounded slots once,
without a second file read or delimiter scan. Ownership and reduction.
Only the entry bridge depends on the host ABI. Hardware-independent
settings live in the PC package. Direction and tests. Test-only fixture
reads stay outside production. Added reordered modes, orphan modes,
old path syntax and display tests. Efficiency and symmetry. One fixture
shape for all five Apps, one entry for all default PC variants. WHP
guest behavior and the full matrix remain for S15.

## S8 brief

### M5 T618 S8 Default PC module and PC settings

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S7](../history/M5-T618-unified-frontend.md#s7-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Default PC module and PC settings. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | S7 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. NXVM default App, PC CMake and configuration fixtures. Shared nxvm-product src/test, host bridge and ownership checks serve five PC backends. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Build both software widths and x64 WHP. Check host imports, unit configuration, startup and device bindings. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S9 closure

P1 14f01a168c and P2 2e64fd8b1a verified on master. All ten DLLs
passed PE, map, import, timestamp and export checks. WHP execution
boundaries passed. Thirteen targeted integrations passed including XT
and AT identity, AT console lifecycle, PC110 CMOS, composition and
firmware cases. Desktop data and header checks passed.

Performance and complexity. Fixed bindings remain direct with no new
selection branches. Ownership and reduction. All four Apps use the
same PC bridge. No local INI selection. Direction and tests. Host
remains independent. Preserve private media, CMOS paths and both
widths. Efficiency and symmetry. No other guest rebuild was needed.
Real desktop checkpoints remain in the final matrix.

RunOS T44 S28 was still recorded during S6 to S8. The coordinator
missed this restriction before running targeted host, MyNES and PC
integration checks. Further foreign integration was paused at S9.
The owner then explicitly authorized this migration without editing
RunOS records. Apply the exception to T618 only and retain all
RunOS checks together with unrestricted Windows Large.

## S9 brief

### M5 T618 S9 Four PC backend migrations

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S8](../history/M5-T618-unified-frontend.md#s8-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Four PC backend migrations. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | S8 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. NXVM XT, AT, PC110, OmniBook entries, CMOS, PC tests, build and gates. Shared PC staging and owner-media tools support the same matrix. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Compile ten DLLs. Check imports, PC identity, isolated CMOS and controller paths. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S10 closure

P1 c8eceae3c4 and P2 ba79d5c3af verified on master. Both widths
passed machine configuration, product configuration, composition and
real Window integration (8/8). Verified twelve input digests, start,
pause, resume, stop and exit. Both DLLs passed map, stamp, host
imports and single export checks. Optional archive script syntax
checked only. It now requires the matching backend for product runs.

Performance and complexity. Borrow thirteen paths for synchronous
launch. Reviewed C/H subset 397 to 337 lines, functions 13 to 11,
static branch estimate 90 to 62 excluding generated query. Ownership
and reduction. The machine resolves paths once. The host parses INI.
Direction and tests. Window-only product still rejects Console and
keeps its own control bindings. Negative tests cover foreign fields.
Efficiency and symmetry. Stable host hashes and the same launch
contract on both widths. No A changes.

## S10 brief

### M5 T618 S10 MyRaidenII backend

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S9](../history/M5-T618-unified-frontend.md#s9-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | MyRaidenII backend. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | S9 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. MyRaidenII source, tests, launch probe and fixtures. Shared test ownership and owner media. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Exercise both DLLs, actual image set, Window, input, PE and negative configuration. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S11 closure

P1 2c2810bd9b shipped the WHP backend. Ten distinct x64 checks passed including power, pipe, storage and three guest display probes. Native initially failed after fullscreen because the virtualized reader sampled physical pixels at a different scale. Matching the product per-monitor-v2 DPI fixed it with unchanged assertions and deadline. Graphics, linear and native passed together in 15.97 s. PE imports, link map and single export checked. Full guest matrix remains for S15.

Review covers performance (no extra guest copies), complexity (edited production C/H static estimate 380 to 349, peak 54 to 44), ownership (power and firmware remain local), reduction (1112 to 1074 lines), direction (callbacks without frontend configuration in Machine), coverage (negative syntax and guest tests), efficiency (reuse private launch setup) and symmetry (same literal filename contract). T44 and RunOS documents unchanged.

## S11 brief

### M5 T618 S11 RunOS WHP backend

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S10](../history/M5-T618-unified-frontend.md#s10-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | RunOS WHP backend. |
| Non-goals | No installed file changes, Linux builds or A changes. |
| Reference Baseline | S10 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. runos product, unit and integration fixtures, private tools and CMake. Shared ABI and gates as needed. Retain T44 and user media without editing RunOS documents. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Exercise WHP link, console and pipe, power, post, display and storage contracts. Complete guest matrix at S15. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Existing tracked settings and source only. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S12 closure

6e659ecf55, 923a128165, 15d6b5ee86 and 1efb2a019b consolidate seven tracked startup files. Integration INI boundary passed. All seven fixtures select literal x64 DLL names. The installed default selects nxvm64.dll and roots both overlay inputs at the new location. Private RunOS state was untouched.

Review covers one startup read, no conditional filename inference, [vm] ownership, seven retired configurations, backend-only machine fields, independent fixture coverage, cheap static checks and matching section names. No change to guest execution or the frozen layer.

## S12 brief

### M5 T618 S12 Unified configuration

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S11](../history/M5-T618-unified-frontend.md#s11-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Unified configuration. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | S11 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. Shared root assets/nxvm.ini and retirement of seven tracked startup files across NXVM, MyNES and MyRaidenII. MyNES integration sample. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check relative paths and INI boundaries. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S13 closure

e0958ee704, d1a40a3d05 and 81c5b1aef2 verified twenty candidate recipes and identities. A premature read during x86 relink failed and passed once the writer finished. Targeted x64 7/7 and x86 3/3. Component header and build graph checks passed. Isolated install checks used actual candidates and four negative cases. The review simulation covered eleven further negatives. Corrected the stale twenty-owner expectation to include host. Application, impact, publication, coverage, owners, partial and handoff probes passed.

Review covers incremental scope, an explicit active-packet grant for joint Large only, build-owned inventory, one canonical variant list, no App list in the executable, failure probes and post coverage, isolated dual-width verification and symmetric names. The grant expands coverage while retaining RunOS and leaves its task record intact.

## S13 brief

### M5 T618 S13 Qualification and delivery graph

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S12](../history/M5-T618-unified-frontend.md#s12-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Qualification and delivery graph. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | S12 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. Shared delivery, scheduling, image inventory, owner media and test gates. NXVM static checks and PC probes. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Test graph, inventory, impact and qualification boundaries. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S14 closure

acd69a2098, db3d005810, af89a6f9bb and 5c2966b5f3 align startup instructions and rules. All four documentation checks and RunOS governance passed. Git compared the six A source/test trees and RunOS documents to 6ab87cca5d with no differences.

Review covers no runtime cost or control flow, clear configuration ownership, removal of obsolete launch instructions, literal filenames without host dispatch tables, fixture links, a single release recipe and consistent architecture suffixes. Owner authorized full Windows integration without modifying RunOS records. S15 will retire unchanged old images alongside their verified replacements.

## S14 brief

### M5 T618 S14 Release cutover instructions

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S13](../history/M5-T618-unified-frontend.md#s13-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Release cutover instructions. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | S13 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. Shared README and release rules, NXVM and arcade and console asset guides. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Check references, external paths and frozen trees before qualification. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |

## S15 closure

T618 completed the Windows cutover. The host consumes [vm] and loads
a literal adjacent DLL of matching width. All eight Apps own their
machine settings and policies. Only assets/nxvm.ini is tracked as startup
configuration. Preserve any private legacy RunOS settings as user data.
No automatic conversion of private settings or media was attempted.

The approved joint Large included all RunOS cases without editing RunOS
documents. The earlier S6–S8 scope oversight recorded above was covered
by the integrated rerun. Six A trees and RunOS documents matched 6ab87cca5d.
No Linux products were built.

Initial build and candidate checks took 467.751 s. Automatic approval
declined removing the previous releases before validation. After checking
all twenty candidates and the original Git blobs, the coordinator preserved
the eighteen prior images in the local evidence archive and verified them
by SHA-256. The old files left Git in the matching release commits.

First full attempt stopped at the automation helper prefix. Corrected
the frontend test function name. The next attempt exposed three overlapping
RunOS native probes and a PC110 restart timeout. The independent and
official RunOS probe, host and backend code sections matched. Applied
the existing native desktop lock to graphics, linear, native and SP2.
Wait for the new Monitor prompt after reset or stop before sending
the next command and report status and console on failure. No timeout
extension or removed pixel, power or guest expectation. The old PC110
trace lacked sufficient information to prove the precise race.

Full run run-d64deb31-d6d5-47c0-856e-05c427ee353f on d174e8ae84 plus the
reviewed test changes passed in 254.822 s including cached build 24.390 s,
publication 0.526 s and tests 210.524 s. The 194 batches produced 1551
executed cases and 90 equivalent registrations. The exact multiset matched
1432 units, 171 integrations and 38 checks. No integration exclusion.
All twenty service and four WHP link checks passed. The installed digest,
committed blob and tested receipt agreed for every image.

| P | Delivery | Commit |
| --- | --- | --- |
| 1 | Shared frontend pair and helper naming | f621ab3f3e |
| 2 | Thirteen PC DLLs and Monitor synchronization | f22afc0845 |
| 3 | MyNES pair | d0e8271c4d |
| 4 | MyRaidenII pair | ec519277a3 |
| 5 | RunOS WHP and native desktop lock | 90102f422b |

P2's subject miscounts the DLLs as twelve. The actual inventory is
three each for NXVM, MyOB300 and MyPC110 plus two each for My5160
and My5170. All five reviewed trees were pushed and checked against master.

Eight-point review covers no duplicate host A implementation, literal
selection without product branching, host versus backend ownership,
retired private launchers and settings, imports through the host service
boundary, matched loader and guest tests, scoped App selection and cached
verification, and consistent names and widths. Product preview limitations
remain. This qualifies the registered suite, without a gameplay claim.

All 22 receipts archived. The reviewed scratch graph contained 1675 files.
The cleanup tool reported one unrelated pre-existing rc232-m0 directory
at the shared root after archiving and removing owned outputs. Preserved
that directory. The current scratch directory was empty on recheck,
usage 8314553854 bytes under the 10240 MiB cap. The prior images and
the tool-generated Git registration sentinel remain with local evidence.
Keep caches and evidence per repository retention policy.

## S15 brief

### M5 T618 S15 Full Windows release and closure

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation of T618 after [S14](../history/M5-T618-unified-frontend.md#s14-closure). |
| Admission And Approval | Owner approved S5 through S15 at 6ab87cca5d with one final Windows Large and per-S eight-point review. |
| Objective | Full Windows release and closure. |
| Non-goals | No user-state edits, Linux builds or A changes. |
| Reference Baseline | S14 accepted implementation recorded in history. |
| Candidate Proposal | [Unified frontend](../proposals/m5-unified-frontend.md#selection-and-identity). |
| Files And ABI Surface | NXVM task records. Shared EXEs and matching per-owner DLLs with retirement of superseded images. Correct qualification failures at their source. No edits to RunOS documents. |
| Applicable Rules | NXVM reading set, architecture, coding, UX, roadmap, execution and documentation. Retain the existing release and verification gates pending cutover. |
| Verification | Owner-approved unrestricted Windows Large. Exercise every affected graph including all RunOS integrations and review each owner before push. Four documentation gates, RunOS governance and remote checks. |
| Expected Markers | One query, version and width check, one host A provider and DLL-owned B/C/D. |
| Asset Needs | Tracked inputs and existing owner-local verification media. |
| Reporting Requirements | Identify proposed syntax, exceptions, scope escalation and remaining implementation work. |
| Stop Conditions | Conflicting owner work, ambiguous product selection or weakened test obligations. |
| Exit Criteria | Targeted proof and eight-point review. Integrated Windows qualification at S15. |
| Original Owner Request | Implement S5 through S15 continuously in parallel with frozen A, intact gates and coverage, final Large, push and clean tree. |
| Similar-Issue Sweep | Five PC Apps, MyNES, MyRaidenII and RunOS including WHP, storage modes, resource roots, preview and shared changes. |
