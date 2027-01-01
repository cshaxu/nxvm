# Windows root verification

Use the [portable test launcher](test-launcher/README.md) for private Windows execution.
Run from CMD in the repository. See the [entry boundaries](../docs/rules/ARCHITECTURE.md#windows-entry-ownership)
and [delivery contract](../docs/rules/EXECUTION.md#verification-tiers).
Use one writer per workspace. The commands report a run-* ID.
Follow [isolated Windows tests](../docs/rules/EXECUTION.md#isolated-windows-tests)
even for a single diagnostic or retry. RunOS tests alone may also use
the user's desktop when selected before launch.

## Local workspace

Create an ignored temp.ini at the repository root before running tools.
Use the assigned dedicated NXVM volume, separate from the RunOS VHDs.
The file uses three lines in this order, with the assigned drive and a positive integer budget in MiB. Only temp.ini sets the budget.

```ini
[temp]
Path=DRIVE:\nxvm
MaxMB=<MiB>
```

Run `node tools/shared/temp.js` to prepare the root and check its budget.
Only .ninja and .ccache belong in build. The shared gate checks logical
file bytes across current, run-* and archive at entry and completion.
Account for peak scratch before starting a job. Keep final product receivers
and external read-only inputs in their established locations.

After all producers exit and any publication recovery is complete, use
`node tools/shared/clear_build.js --finish --tasks-exited --apply run-ID`
with all settled run IDs from the S. This archives the named evidence,
checks staged bytes and removes recognized spent outputs. Resolve any
reported unknown files by owner before closure. When graph fixtures remain,
review the file list from `node tools/shared/clear_build.js --inspect-graphs`
and pass `--graphs=SHA256` before the run IDs only for verified disposable
outputs. A changed file set or digest invalidates the review. Retained proofs and tools
still count towards the quota. Never archive an active resume chain.

The final accepted push and delivery closeout automatically expire superseded run directories
under the qualification lock. Keep the verified push, its test, build, publication,
resume and handoff receipts, App predecessors through the last full repository
acceptance, other checkout indexes and pending publications. Runs newer than
acceptance, unknown content and the tool cache stay in place.
Preview with `node tools/shared/clear_build.js --prune-archive`. After producers
exit, add `--tasks-exited --apply` to perform the same cleanup independently.
An unverified baseline cannot authorize deletion.

```cmd
tools\build.cmd --no-pause
tools\build.cmd mynes --no-pause
tools\test.cmd small
tools\test.cmd integration
tools\test.cmd full
tools\delivery.cmd small
tools\delivery.cmd full all
tools\delivery.cmd small app-nes
tools\delivery.cmd full exe-nxvm app-nes app-5160
tools\test.cmd L0 all
tools\test.cmd L0 exe-nxvm
tools\test.cmd L1 ibmpc-machine
tools\test.cmd L2 app-5160 app-5170
tools\test.cmd L3 exe-nxvm app-nes
```

Use small for units and applicable checks or full to include every
selected integration. Active task headings never filter another App.
The sole explicit scope all means the entire repository within the chosen
layer or suite. A list names one or more distinct product components
(exe-nxvm and/or app-* directory names). Never mix all with names.
Without a scope, test defaults to the complete requested suite or layer.
Delivery defaults to full with automatic change impact. An explicit
target list must cover the proven impact for delivery. Use full all
for unconditional repository qualification.

Build defaults to all. Select a name from [the graph](../cmake/BuildProducts.cmake).
Omit --no-pause for interactive use. Test accepts unit as an alias for small.
For staged PC changes use delivery.cmd build small to omit unrelated
integration support. That publication cannot subsequently qualify full
coverage. An unqualified build keeps all support.

Delivery compares the index, working tree and new files with the accepted
base. The default comes from a local successful full-depth delivery with a
verified final push, scoped to this checkout, branch and origin. The index
in the configured archive/accepted links the push receipt, exact selection and test
run. Inspect baseProof in the impact record. A failed, unpushed or partial
handoff does not advance the base. A history rewrite requires a verified
ancestor. Set NXVM_ACCEPTED_BASE to an explicit accepted full commit ID
only to override the default, for example for cumulative T review.
Missing base, unknown
inputs, global tool changes or an empty selection require the whole matrix.
Private App sources select their own deployment. The four profile PCs
share firmware and fixture wiring. A shared desktop probe also selects
PC110. Known component changes use the union of consumers. Read the
impact record before publishing. Delivery owns all affected variants
of a selected App, including tests linked to a different backend.
Preserve unrelated receivers byte for byte. An owner-level dependency
can select several profiles even when only one actually changes behavior.
Independent test and ordinary build defaults remain repository-wide.

Provide Node and Kitware CMake/CTest 4.4.1 on PATH. NXVM_CMAKE_BIN can select
a tool directory. Invoke directly without checking tool versions or hashes.
Use Ninja, ccache, x64 GCC and i686-w64-mingw32-gcc or set NXVM_I686_GCC.
Retain the approved profile archive and local assets. The standalone hook
is `-DCMAKE_PROJECT_INCLUDE_BEFORE=%CD%/cmake/BuildEnvironment.cmake`.
Testing needs Node, Git, NASM, WHP, native audio, desktop, owner ROMs and
[verified headless-run](nxvm/README.md). Use the [RunOS media inventory](../docs/runos/etc/operations/policy/source-policy.md#local-test-disks) under assets/runos.
No guest assets are downloaded.

Installed assets never select consumers. Changes to App tests alone
qualify private candidates and leave installed images untouched.
A modified release image needs matching publication evidence.

For a complete single App use delivery.cmd app NAME. A trusted baseline
and an isolated impact set are required. Only the selected App is built,
published and tested.
If other work needs qualification use delivery.cmd full. The full and
App commands print a publication ID before testing. For test failure
after progress.json exists, use the staged test continuation below with
that publication ID and the failed Evidence ID. Receipt phases are
disjoint wall seconds. The tests phase includes gates and scheduling.
Do not sum concurrent case times as elapsed time.

For an authorized immediate push after review use
`tools\delivery.cmd commit-push REVIEW_ID TREE "MESSAGE"`.
This replaces the separate commit and push commands for one owner.
The command validates the reviewed index, inputs, products and remote
parent once, checks the resulting tree and parent, writes a separate
commit receipt, pushes the exact ID without force and verifies the
remote. If push fails, inspect the remote and use the printed commit
receipt for the ordinary push continuation when still at the parent.
A commit receipt alone does not advance the accepted baseline.

For staged delivery run the following commands with the ID printed by the
previous step. Keep all graphs and receipts intact. Review the actual staged
diff, use exact paths including both ends of renames, and repeat per owner.

```cmd
tools\delivery.cmd build
tools\delivery.cmd publish BUILD_ID
tools\delivery.cmd test PUBLISH_ID full
git add -- EXACT_PATHS
tools\delivery.cmd review TEST_ID EXACT_PATHS
tools\delivery.cmd review TEST_ID --paths-sha256=SHA256_OF_EXACT_NUL_DELIMITED_GIT_PATHS
tools\delivery.cmd commit REVIEW_ID TREE "MESSAGE"
tools\delivery.cmd push COMMIT_RUN_ID FULL_COMMIT
```

After interruption inspect the release journal and use
`tools\delivery.cmd recover RUN_ID` for an unsettled transaction. Exclusive
links need a common volume. Receivers can temporarily expose a partial set.
Resolve conflicting external writes before retrying. Retain the original
backups and all evidence until reconciliation.

For an interrupted test run, first confirm the entire worker tree has
exited. Then use `tools\delivery.cmd recover RUN_ID --tasks-exited`.
This requires the original coordinator and launcher to be gone. Matching
leased slots move intact into the run's interrupted-slots directory.
Resume only against the original publication. Missing or incomplete
batch receipts cannot satisfy a test.

Discovery checks the actual launcher path and mode for the two geometry
probes, private console probes, PC boot probes and host error matrix.
The PC graphs use the shared host launcher regardless of guest width.

CMD selects the entry, CMake owns target assembly. The shared Node modules
bind tools, inspect PE bytes, reconcile graph-specific plans and JUnit,
journal publication, and bind Git review to a tree. Owner test drivers
coordinate real input, screen and process evidence. Historical timing
reports are diagnostic only. Follow [build hygiene](../docs/rules/EXECUTION.md#build-tree-hygiene).

## Shared and App layers

For a warm Windows measurement use CMD in a quiet workspace.

```cmd
set NXVM_JOBS=8
tools\build.cmd common --no-pause
tools\test.cmd L0 all
tools\test.cmd L1 all
tools\test.cmd app runos
```

These are independent commands. The build command compiles public
libraries without a product, test execution or publication. Build foundation
owns infrastructure self-tests across all layers. L0 runs the independent AB packages including
exe-nxvm. L1 runs the CD packages. Each accepts all or one package.
Component NAME full and component NAME unit run that package's units.
L2 covers private App units for all or selected DLLs. Run infrastructure
units with `tools\test.cmd foundation all`. Inspect foundation.json.
Use portable checks on real inputs. Run artificial checker violations
only when validating a rule change, outside ordinary qualification.
L3 all includes product scenarios and platform integrations (native
audio, desktop, WHP and machine binding). Named products select their
own integrations. Delivery includes applicable repository gates outside
the four test counts. Builds can span additional graphs.

Read layers.json and each selected layer's JSON beside selection.json.
Batches refer to owners.json. activeSeconds counts overlapping test
intervals once within a layer, batchSeconds sums parallel work, and
spanSeconds includes gaps. Layers may overlap. Use the entry receipt for
end-to-end time including preparation, builds and publication.
The App command builds its candidate and test support and runs that App's
whole unit and integration inventory. It does not claim a public pass.

For **one App including the baseline**, run just one stack command.
For **all eight**, use the union once. Do not chain the examples together
or run eight stack commands to time a combined acceptance.

```cmd
tools\test.cmd stack my5160
tools\test.cmd full
```

| App name for build, app or stack | Additional scope |
| --- | --- |
| nxvm | Default PC, x86 and x64, including x64 WHP |
| my5160 | XT and its profile boot |
| my5170 | AT and its profile boot |
| mypc110 | DSTN, Soft and x64 WHP |
| myob300 | Soft and x64 WHP |
| mynes | Console, window and owner cartridges |
| myraidenii | Board and owner ROM set |
| runos | x64 guest and link checks |

The PC family shares CMake fixture declarations. Only selected targets and
their dependencies are requested. App units run on both supported widths.
XT and AT add profile integrations on x64. One Ninja tree per ABI owns all products and
component tests. Every owner contributes one inventory. An isolated
package check validates its independent Ninja dependencies on contract
changes without repeating the same native corpus. For explicit isolation
use `cmake -DPACKAGE_ONLY=ON -DPRODUCT=component -DCOMPONENT=lib -P cmake/BuildProducts.cmake`
with the required package name. Integration,
link contracts and storage probes remain separate. Absolute source manifest
checks share only identical command and property inputs. See owners.json for
the executing case and each covered registration.

`NXVM_JOBS` accepts 1 through 8. Build, test and delivery default to eight slots total across widths.
The standard launcher uses a fresh private Windows desktop for each batch.
Creation failure stops the batch. The launcher never switches the interactive desktop. Use 1 for a serial timing. Discovery and independent
component work use up to four disjoint trees. The aggregate uses the
requested budget. The scheduler leases shared writable profiles and native devices per case. Each occupied slot owns one private CTest root until its child exits. Per-task outputs remain distinct.
Each ABI shares a single final Ninja invocation across selected profiles.
Only unproven timestamp targets require a preliminary pass. One direct
recipe query per ABI binds each target to its own stamp, compile and link.
Specialized gates share the job budget between disjoint ABI trees.
Cache hits for discovery are checked in process. Workers only enumerate
misses. Cleanup validates target syntax and persistent paths before
issuing Windows directory scans.
For dual-width delivery the two architectures share
NXVM_JOBS and write independent trees and manifests. Both must finish
before publication. Set NXVM_JOBS=1 to use one lane. Isolated cartridge
probes share the test budget with other owners. PC110 Soft firmware probes serialize across widths without taking a
host desktop or WHP lease. Only actual host desktop input is serialized. Independent CreateDesktop sessions may overlap. Service checks need no global WHP lock.
Each input scan reports
the path count and elapsed seconds. Its digest retains sorted byte order.
This limits scheduled jobs, not children inside one compiler invocation.

Keep the run ID. Read receipt.json for total time and status, selection.json
for graph, name and class, and each stage JSON, log and JUnit for elapsed
time and exact coverage. A stack has separate l0 and l1 subdirectories.
A partial or failed run earns no combined pass. These test commands do not
publish or grant release credit. Use delivery for formal gates and Git.

### Focused and outward commands

Choose one entry per diagnostic. Build compiles production targets only.
Test includes the candidate or test build. Never prepend an identical
build. A diagnostic command does not publish, authorize a narrower
delivery or prove that unrelated changes are safe to omit.

| Task | CMD example |
| --- | --- |
| Compile one public component | `tools\build.cmd component x86-core-base --no-pause` |
| Check that component's canonical units | `tools\test.cmd component x86-core-base unit` |
| Run its complete unit suite | `tools\test.cmd component lib full` |
| Compile a component and outward consumers | `tools\build.cmd --from ibmpc-hardware --no-pause` |
| Run outward tests | `tools\test.cmd --from x86-core-soft full` |
| Build one App | `tools\build.cmd app-runos --no-pause` |
| Test only one App | `tools\test.cmd app app-nes unit` |

Use lib, kvm, emulator, x86-debug, ibmpc-product, x86-core-base,
x86-core-soft, x86-core-whp (x64 only), ibmpc-hardware or ibmpc-machine. The last five live outside the
SoftPC sync. Test defaults to full for component, app and --from.
An integration-only selection requires runnable cases. --from follows
[consumer edges](shared/layers.js) including test links, never a list
suffix. Standalone packages and aggregate test contracts are distinct.
For private changes do not select stack or public tiers. For mixed changes
use delivery and inspect the automatic baseline. Compare the requested owners
against the affected products, selection and build log before handoff.

On a warm repeat the App entry supplies the fresh timestamp. Check the
Ninja log for unexpected inner compilations. Preserve matching caches
and record missing objects or changed flags before interpreting timing.

### Qualification owners and continuation

Each CTest batch has one owner, graph, ABI and group. See owners.json
for the exact partition. The graph ID identifies
the binary tree only. Each invocation writes its own CTest state under the run. Group compatible probes and independent units in queues of up to 48.
Isolated App delivery pools independent integrations per owner lane.
CTest uses spare slots within the total budget. Retain linked timing
producers together and serialize leased fixtures. App integrations wait
for repository units and their own units. The build consumer graph
selects coverage without serializing unrelated test processes. Shared native desktop, MIDI, firmware and writable fixtures constrain scheduling. Virtualization alone does not. The build checks changed manifest entries before assembly. To continue a failed staged test, use the same
published run and the failed test run, for example

```cmd
tools\delivery.cmd test PUBLISHED_RUN_ID full --resume FAILED_TEST_ID
```

The command rechecks the predecessor and specialized gates. progress.json
records the input and result digest per task. Reuse requires matching
environment, graph, tools, arguments, binary and integration media plus
an intact zero-exit JUnit and matching log. Failed or unproven batches
run again. A complete failed independent unit or integration suite can supply
individual passes through successive retries if original selection, log and JUnit agree.
The retry records a separate JUnit and progress.json maps each contributing source.
Timeouts, dependencies and incomplete evidence invalidate the suite.

For an explicit full continuation of the same repository publication, only
existing runtime checks listed in handoff.js and non-frozen test manifests
may change. Recheck affected proofs, global source checks, tooling gates,
graph, binary and input identities. Other changes require a new build.
No automatic retry. A changed publication starts new evidence.
Keep the original failed run. Use staged delivery for recoverability.

CMake writes registrations.txt with owner, relative directory and count.
Qualification selects these entries before CTest discovery. Owner roots
reference native CTest directories without copying commands. For example,
x64-default.mynes-list.log contains only MyNES registrations. Standalone
package and profile IDs retain the build identifier. Each owner cache
binds CTest and its generated registration files. The repository automation
check consumes effective commands from the selected owner inventories.
Configuration binds the actual Ninja RERUN_CMAKE inputs of each tree in
.configure-inputs.txt, its toolchain, arguments and generated graph. New
glob members invalidate through CMake's generated check. Runtime probes
stay in test identity. Each App passes a timestamp. stamps.json records proof of refresh for
each selected binary. The graph stamp file contains independent records for each
Release entry, touch and link commands, wiring and tool hashes separately
from test registration. A first or invalidated mechanism requires two
builds only for outputs missing that proof. Subsequent delivery validates a fresh stamped executable with
one build. Ninja still checks dependency changes on every build.
Only audited script checks in owners.js normalize disposable probe paths
across registrations. See covers on the executing request. Independent
binaries, ABI and package checks remain separate.

A WHP-private change targets x64 NXVM, MyOB300, MyPC110 and RunOS.
A Soft-private change retains the RunOS test link and capability check
without producing a RunOS preview. App edits restore that App's variants.
Unknown inputs widen scope. Other profiles do not inherit the default
graph's outward test list.

After a failed staged test use the normal resume command first. If inputs
require a rebuild, the last successful publication can explain pending
EXEs only for the same checkout, branch, HEAD and base with matching bytes
and all those receivers already selected by source changes. No pass is
inferred. Modified or unproven outputs require full verification.

## Test residue

Use [build hygiene](../docs/rules/EXECUTION.md#build-tree-hygiene) after
each round. For misplaced legacy test output under .ninja, select only
recognized individual files. Pass --test-output and --reviewed SHA256=path
for each build-relative path to node tools/shared/clear_build.js. Preview
first. Add --tasks-exited --apply only after verifying every producer and
consumer has exited. Preserve configuration, build outputs, CTest cost
data, Git, receipts, compiler cache and all other persistent content.

### Same-run evidence

Each new qualification executes every selected check once per distinct input,
including the first use on a warm build. Share only source-equivalent checks
inside the same run. Keep native ABI and configuration-specific tests separate.
An explicit failed-run continuation requires the same publication and intact
matching evidence. Earlier deliveries never supply passes for a new run.

### Qualification workload

Run `node tools/shared/workload.js run-TEST-ID` after a fresh Windows acceptance and before changing the Ninja trees. It reads existing receipts and compiler databases only. The producers and links fields report graph rules and actual link counts. Each source maps to its actual Ninja compile actions (including potential ccache hits). Each case lists its graph, discovery origin and executing batch. A different execution ID identifies equivalent coverage. Unselected registrations have no batch. Use fresh qualification for execution counts, never infer fresh runs from recovery. Joint full builds reuse the default ABI producer objects. Private builds and standalone packages keep independent inputs.
