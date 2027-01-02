# Architecture Rules

Use the public [Architecture Governance skill](https://github.com/cshaxu/skills/blob/main/architecture-governance/SKILL.md).
The concrete component and composition map belongs to the selected product's
`docs/<product>/design/ARCHITECTURE.md`.

## Non-Negotiable Invariants

- Dependencies flow only toward more neutral, declared capabilities. No
  dependency cycle, reverse dependency, or peer-to-peer integration may hide
  behind an aggregate target, adapter, callback, global, or test helper.
- Every mutable state, namespace, registry, route, conflict decision, dispatch
  path, public operation, and stateful construction or failure boundary has one
  explicit owner, mechanism contract, and production path. Equivalent variants
  share preparation and publication ownership; distinct paths require a
  documented semantic, layout, lifetime, or host-capability difference. A
  legacy or adapter path cannot become a second truth source.
- A public cross-module interface never exposes mutable internal layout or a
  raw CPU, RAM, port, device, executor, or session pointer. It uses an opaque
  handle, copied snapshot, or bounded typed operation with explicit lifetime
  and failure semantics.
- Only an approved composition root integrates independently owned
  capabilities. Platform adapters report through their contract and do not
  mutate guest state or select implicit current state.
- Product-visible behavior changes require owner approval and before/after
  evidence.

## Peer ownership

The ten synchronized trees pair Lib, KVM, Emulator, x86-debug and ibmpc-product with their tests.
Lib INI depends only on Types. Emulator Snapshot uses Machine and Lib Storage.
Apps own configuration policy and explicitly select snapshot support.
Apps select individual leaves. Each edge requires a declared dependency.
Keep the separate Core and Board graph in each product map.

Never move an outer capability, concept, policy, callback, constant or
type definition inward to simplify sharing. Types holds neutral values.
Each component defines the options and operations it implements. Outer
owners embed those options and supply their own policy at composition.
Reject mirror types, translation without a semantic change and lower
headers that know their consumers.

Common logic owns portable behavior and sequencing. Platform providers
own native resources, calls and failure translation. Keep peer contracts
symmetric for construction, publication, failure outputs and teardown.
Apply these boundaries to public and internal includes, build visibility,
fixtures, checks and documentation as well as production calls.

## Test ownership within L0 through L3

There are exactly four functional test levels. Subdivide responsibility
within each level by the production dependency graph. These distinctions
do not create additional levels, suite entry points or execution barriers.
Build foundation prepares selected resources and owns all infrastructure
self-tests across L0 through L3. Keep portable checks with their packages
and count each obligation once. Apply these rules across repositories.

1. Lib owns reusable checker mechanisms. Integrators invoke the public
   package checks directly with declared inputs, including in joint runs.
2. Each production owner declares its permitted direct providers once,
   including any platform or ABI differences. Keep declarations independent
   of the actual edges they constrain. Derive unit permissions from the
   exact production owner. Declare fixtures and test support separately.
   The package supplies these facts to the same inward checker in standalone
   and joint builds. Outer layers select packages and add only their own
   assembly contracts. Never teach a lower checker its consumers' names.
3. Inspect real production, test and build inputs.
4. Do not duplicate portable checks in consumers or repository scanners.
5. Exercise artificial checker violations when changing the checker,
   outside routine suites. Preserve actual product and tool failure tests.
6. Enforce ownership and dependency contracts without fixing incidental
   implementation details such as helper call counts.
7. Verify behavior with unit tests at the owning layer.
8. Run each identical check once per invocation. Keep distinct inputs,
   contracts, toolchains and ABI-sensitive evidence separate.

A verifier checking real component
inputs is an owner gate. Product error handling remains with the product.
Keep these responsibilities distinct even in one process. Report repository-wide
delivery constraints separately from test counts. See [verification depth](EXECUTION.md#verification-depth).
Product evidence grades and timing model levels have separate meanings.

- L0 runs independent Class A (lib, kvm, emulator, exe-nxvm) and
  Class B (x86-debug, ibmpc-product) tests and gates. Keep these twelve
  source and test directories byte-identical with the accepted SoftPC
  revision and runnable locally without downstream packages.
- L1 owns public Class C (x86-core-base, x86-core-soft, x86-core-whp)
  and D (ibmpc-hardware, ibmpc-machine) units. In both public tiers,
  test leaf logic, state
  transitions, limits and failure outputs at their source. Test a
  composed unit for the decisions and connections it adds. Keep
  packages independently runnable with their declared dependencies.
- L2 owns private App units. Within each App, test private
  operations first at their owner, including parsing, transitions,
  boundaries and error details. Test the enclosing module for its
  own coordination and product policy. For example, test option
  rejection and the diagnostic at the configuration unit, then test
  how the startup policy handles that failure. Do not repeat the
  option matrix or the public component's tests.
- L3 owns integration. Within L3, use the narrowest real interaction
  for contracts between components, then cover product assembly and
  host or guest interaction where each introduces a distinct risk.
  At the widest scope exercise representative user workflows and
  assert visible results. For example, prove EXE and DLL compatibility
  at loading, then check that a user can start, operate and exit the
  selected machine without replaying the loader failure matrix.

Exercise lower layers as needed without repeating their assertion matrices. Keep a negative scenario outside
only for a distinct risk such as loader compatibility, real host
failure, recovery across owners or a user-visible diagnostic.
Put exhaustive combinations, contrived inputs and fault permutations
at the smallest faithful boundary. Before thinning an outer test,
establish equivalent inner coverage and retain each distinct outer
obligation.

When a wider test or user finds a defect, identify the first violated
contract. A missed inner defect is a coverage gap at that owner. Add
or strengthen the smallest regression there, demonstrate failure before
the fix and success afterwards, and recheck the original path. Record
the discovery, owner, regression and results with the fix. Where the
failure requires real composition or cannot be reproduced in isolation,
document why and test the narrowest faithful interaction. Record any
unverified reproduction and remaining gap explicitly. Never substitute
a mock for a required real-system observation.

## Windows entry ownership

Repository composition owns three thin CMD entries. Shared facilities own
tool binding, graph selection, receipts, cleanup and validation. Product
adapters supply product requirements to composition. Neutral facilities
never depend on a product. Products and components have no dependency on
delivery tools or the test supervisor. Keep one matrix and one implementation
of each build, classification, execution, reconciliation and publication path.

- `tools/build.cmd` defaults to all production Release variants. Support
  one product and unattended --no-pause. Require only relevant dependencies.
  No tests, publication, Git operations, Node or process supervisor prerequisite.
- `tools/test.cmd` builds candidates and all test support independently.
  Default full runs both classes. Small and unit run all units, integration
  runs all integrations. Every mode runs checks. Use build-tree candidates,
  preserve the installed tree and never write Git state.
- `tools/delivery.cmd` alone coordinates [delivery](EXECUTION.md#verification-tiers).
  Build, publish and test stages share the same implementation as continuous
  qualification. Bind the [affected set](EXECUTION.md#verification-scope)
  to every stage. Do not configure or deploy unrelated products for a
  private App delivery. Review, commit and push require explicit separate actions.

## Source And Research Admission

- Imported or derived source requires provenance, preserved copyright notices,
  authorization, focused verification, and separate review for an independent
  third-party notice. Research, proprietary binaries, and third-party firmware
  do not become a product dependency or release input without an owner-approved
  decision.

Detailed source, license, firmware, media, ROM, and research handling belongs
to the selected product's `etc/operations/policy/source-policy.md`.

## Windows VM bootstrap

T618 permits only exe-nxvm bootstrap to use native Windows module
validation, restricted loading and export lookup for the selected DLL.
Keep general platform services in Lib. The shared launch header at
src/exe-nxvm/nxvm_backend_interface.h is the only composition ABI between host
and VM entry targets. No sibling App includes or private A copies.
