# Coding Standard

Use the public [Coding Governance skill](https://github.com/cshaxu/skills/blob/main/coding-governance/SKILL.md)
for naming, readability, consistency, file cohesion, and duplicate-code
judgment. If a change affects ownership, dependencies, interfaces, or adapter
boundaries, also use the public
[Architecture Governance skill](https://github.com/cshaxu/skills/blob/main/architecture-governance/SKILL.md).

The concrete source tree and naming map belongs to the selected product's
`docs/<product>/design/CODING.md`.

## Seven review gates

Historical anchor. S210 consolidates these obligations into the following review.

## Eight review gates

Apply these standards to all Apps, components, tests and tools throughout
development. Fix defects when found. Record the eight findings once at
[task closure](EXECUTION.md#task-audit) against the cumulative numbered
T diff, including all contributors. P and S reviews focus on delivering
and verifying the admitted functionality.

1. **Measure integrated task performance.** Attach the
   [task measurements](EXECUTION.md#task-performance) to the same review.
   Compare matched workloads and variability. Resolve regressions and remove
   optimizations without evidence of benefit.
2. **Minimize cyclomatic complexity.** Report before and after per changed
   function, including extracted helpers, the affected path's decision
   count and the highest function score. Fix the counting method and build
   configuration across both revisions. For manual C review count one plus
   each if, loop condition, non-default case, conditional operator and
   short-circuit operator. Mark additions and removals explicitly. Remove
   avoidable decisions and explain each increase by required behavior.
   Do not move branches into macros, tables or trivial helpers to lower a score.
3. **Components and files.** Check cohesion and state ownership. Explain
   splits and merges. Reunite misplaced fragments and separate unrelated work.
4. **Code simplicity.** Report production and test deltas separately.
   **No defensive programming.** Identify the owner of each precondition.
   Validate external input and guest-controlled ranges at the responsible
   boundary. Handle real allocation, I/O and host failures there. Remove
   speculative guards, repeated validation of established invariants,
   impossible-state rejection tests and silent defaults. Preserve required
   negative tests, capability errors and partial initialization cleanup.
   **No redundancy.** Search production, tests and existing shared owners
   for the same operation. Identify the surviving path and removed code,
   report size deltas and justify any distinct semantics. Reject duplicate
   routing, mirrored state, pass-through helpers and unused scaffolding.
   **Maximize readability and analyzability.** Trace the normal path and
   each real failure or teardown path from caller to owner. Check names,
   units, lifetime, state transitions and observable side effects. Cite
   relevant tests and required compiler and static analysis results.
   Resolve ambiguous ownership, hidden mutations and unexplained diagnostics.
5. **One-way layers.** Trace changed includes, calls, link dependencies and
   callbacks against the product composition map and
   [shared architecture](ARCHITECTURE.md). Check both
   module edges inside each component and public edges between components.
   Record added and removed edges and the state owner. Reject cycles,
   private imports and indirect back edges.
6. **Match tests to source and run each case once.** Use the
   [test plan](EXECUTION.md#test-ownership-and-execution) to prove coverage, unique
   execution, elapsed time and stop conditions. Check obsolete, missing and misplaced cases,
   negative controls and registration. Apply the [test boundaries](#test-boundaries).
7. **Execution efficiency.** Reconcile elapsed time, parallel ownership, cache
   reuse, failed attempts and repeated work. Remove preventable waste.
8. **Architecture and code consistency and symmetry.** Compare peer
   contracts, implementations, construction, failure paths, callers and tests
   against [peer ownership](ARCHITECTURE.md#peer-ownership). Correct
   unexplained differences and document necessary distinctions.

Use the existing T evidence record. Identify baseline and final revision and
link its measurements, findings, corrections and verdict. Explain any
inapplicable check with the actual change surface. Missing applicable
evidence or an unresolved violation blocks acceptance. Recheck the
affected paths after corrections. Milestone qualification remains required.

## Local owner names

For local CPU and NXVM packages and Apps, start file-scope names with
the full package directory converted to underscores. Follow with the
subcomponent path and role. Place test immediately after the package
for test declarations. Include private helpers, types, tags and data.
Use uppercase for macros and enumerators. Keep main. Record required
entry points, external contracts and test substitutes by exact file,
kind and spelling. Do not rename a binding independently of its provider.

Mirror production owners in unit paths without an extra unit directory.
Keep App scenarios under their App integration root. Use the full directory
name for a root target, then hyphenated subpaths. Use package-test-path
for smoke targets and package.path for package CTest names, retaining
relative slashes and underscores in the latter. Prefix App test targets
with app-name-test-. Preserve selector coverage when migrating App IDs.

The repository header gate checks local declaration prefixes in the same
pass. The pending counts and digests in test/tools/ownership.json record
unresolved file, kind and name multisets per source or test root. Reduce
them only with reviewed migrations. Remove empty entries. Never refresh
them to accept new violations. Review deeper paths and macro expansion
with the owner, compiler and configured graph. Upstream pairs retain
their own gates. Apply the local rules in the T613 migration order.

## Component header contracts

Use `_interface.h` for every project header consumed across owners, in
all Apps, components, tests and tools. Check each direct edge, including
edges from interface headers. The suffix identifies a contract. It grants
no access by itself. Respect layer direction, permitted consumers and
narrower support or backend privileges. No private umbrellas, forwarding
aliases, copied implementations or foreign implementation includes.

Keep private headers local. Only same-owner white-box unit probes may
exercise private implementation details. Integration, external unit and
shared test consumers use approved contracts. Keep observations needing
private access in an owner-local fixture and expose only the operation or
result needed. Production cannot depend on test code.

Rename pure contracts in place. Split mixed headers, keeping internal
state private and documenting any representation required for construction
or backend binding. Update callers, builds, manifests and checks together.
Test valid edges, private and implementation imports, and wrong-direction
interfaces.

## Source Discipline

- Use C11 and narrowly scoped, documented platform APIs. Keep repository source
  and code comments in English and prefer ASCII unless the domain requires
  another character set.
- Use clear, searchable names with one meaning per symbol. Keep a cohesive
  file focused on one owner and responsibility; split only when a real
  subsystem boundary exists.
- Use one project type and C-library vocabulary. Do not introduce local scalar
  aliases, a second type facade, or platform SDK types into platform-neutral
  public code. Unsafe input flushing is prohibited; use an explicit capability.
- A public header exposes only the minimum durable capability. Keep mutable
  layouts and implementation helpers private; do not manufacture getters,
  setters, snapshots, wrappers, or facades merely to hide a pointer.
- Prefer an existing clear boundary over a duplicate abstraction. A helper,
  adapter, or compatibility layer needs a named responsibility and cannot
  merely forward the same object.
- Optimize for the simplest correct resulting design, not the smallest local
  diff. When a patch would preserve duplicate production paths, mirrored state,
  split authority, or an avoidable reverse dependency, replace and consolidate
  the affected mechanism at its owner instead of layering a workaround.
- Repair a repeated mechanism defect at its owning boundary; do not add a
  duplicate side path. Separate code needs a real semantic, layout, lifetime,
  failure-boundary, or platform difference. Prefer a bounded owner-local helper
  to a broad framework when it expresses the complete shared contract.
- Treat new code as a cost with a named responsibility. An abstraction is
  justified only when it removes duplicate implementation, state, or dependency
  complexity; a forwarding wrapper or parallel compatibility path is not a
  simplification.
- A replacement removes its obsolete implementation, forwarding layer and
  retired-path tests in the same task, unless evidence names a live caller,
  distinct behavior, and planned receiver. Report the actual code-size change
  and retained paths under the execution rule.

## Constant Meaning And Names

- A default or fallback value has `DEFAULT_` in its name. Do not name a default
  as though it were the actual storage dimension, active value or protocol size.
- A fixed layout, slot stride or resource dimension uses its direct domain
  name, for example `KVM_WINDOW_FONT_HEIGHT` or `X86_VIDEO_TEXT_GLYPH_ROWS`.
  Do not pair an unqualified default with a `MAX_` name for the real slot size.
  The default font height and the fixed glyph-slot height are distinct facts;
  an active frame height is a value, not a third compile-time owner.
- Use `CAPACITY` for buffer capacity, including any terminator or reserved slot.
  Use `INITIAL_` for an initial allocation that may grow. Neither is a default
  user value. `MAX_`/`MIN_` remain appropriate only for actual numeric or
  protocol bounds, not as substitutes for fixed layout dimensions or defaults.
  Platform/CRT vocabulary re-exported by Lib Types preserves its native meaning.
- Review definitions and all callers together, including tests and copied
  contracts. Rename without changing values, array layouts, validation or
  default behavior; remove the obsolete name rather than adding a synonym.

## Windows qualification

Register every test once per tree with a stable owner name, exactly one
execution class (unit, integration or checks), actual command, timeout,
resource locks, supported product, width, backend and profile. Additional
labels describe resources and owners. Classify by behavior. Check the live
CTest plan against independent source, target, ownership and registration
inventories. Compare each selected composite identity with actual passing
JUnit or equivalent results. Reject missing commands, missing classes,
empty requested coverage, duplicate, disabled, skipped or failed cases.
Report static, build and runtime gates separately. Never disguise an
integration as a unit or reduce coverage to improve timing.

Use the environment-provided Node and Kitware CMake/CTest 4.4.1 directly.
Scripts must not preflight, version-check or hash these executables. Keep
project language requirements and propagate command failures.
Validate other pinned helpers by version and SHA-256. Preserve resource locks
and guest isolation. No silent fallback, implicit downloads or swallowed
failures. Record arguments, timings, outputs and exit status and propagate
failure through every parent. Keep permanent positive and isolated negative
tests for selection, dependencies, candidate freshness, publication recovery,
protected files, registration drift, result identity and Git handoff.
Use disposable receivers and local remotes in the configured temporary
workspace for destructive integration checks.

## Test Boundaries

Apply the [ownership rules](ARCHITECTURE.md#test-ownership-within-l0-through-l3)
to each case, including generated code, doubles, helpers and probes.

- Resolve the production owner down to the subcomponent and platform.
  A unit linking a production target consumes its interface. A unit
  compiling that owner's implementation directly inherits only the
  providers permitted for that implementation. Neither arrangement
  grants access to a provider's private state. Keep white-box access local.
- Check resolved includes, compiled sources, objects, direct links,
  transitive interfaces and link options against the declared contracts.
  Link only what the case needs. A shared executable cannot pool the
  permissions of its cases. Keep test-only dependencies private.
- Test portable decisions through neutral interfaces. Keep SDK types,
  native calls and platform fault injection with the platform provider.
  Check width-sensitive layout at its owner. A caller verifies its own
  use of the result without repeating the provider's input matrix.
- Keep units in memory. Units and their fixtures must never write to disk,
  even in a temporary directory. Use controlled inputs and failure injection.
  Real file reads, writes, reopen failures and persistence belong in L3,
  as do real windows (including hidden ones), interactive consoles and
  audio or MIDI endpoints. Build and checker input inspection and runner
  reports are infrastructure work. They grant no file access to unit cases.
- Setup may check prerequisites. Keep each assertion with the owner of the
  behavior. Fixtures must not introduce mirror state, a test-only production
  interface or product-visible behavior. When ownership moves, move the
  assertions, fixtures, fault cases, targets, registrations and related
  checks together. Preserve every distinct failure and observable result.
- Mirror source ownership in the matching test tree. Map each unit to its
  source component and subpath using the product's declared unit layout.
  Map each integration scenario to the App entry point and participating
  modules. Record source, test path, registered case and distinct behavior.
  Integration checks cover interactions.
- Repository components and Apps under src/ use matching roots under
  test/. Mirror `src/app-<machine>/` in `test/app-<machine>/`.
  Keep owner-managed ROM, disk, firmware and media scenarios in the
  owning App's integration tree, outside repository-only units. Use
  `test/app-<machine>/integration/` for App scenarios.
- Follow the [test plan](EXECUTION.md#test-ownership-and-execution) for
  selection, deduplication and budgets.

Product-specific migration records remain in the selected product's supporting
documentation.
