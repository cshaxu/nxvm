# M5 Non-frozen component quality

## Outcome

Repair verified violations of the [seven review gates](../../rules/CODING.md#seven-review-gates)
in all remaining shared packages and Apps. Keep product behavior, supported
architectures, guest timing, error order, media and deployment contracts.
No new product features, platform ports or x87 implementation.

Freeze both src and test for lib, emulator, x86-debug and x86-ibmpc,
including manifests and local build files. Compare all eight Git subtrees
with the admission baseline at every exit. Read public contracts and run
affected tests. Reuse existing inner operations. If a fix requires editing a
frozen tree, record the exact caller and contract and stop that change for
owner review. No outer copy, bypass or weaker check.

## Coverage ledger

Baseline 242e3b25656c87b87b6e39046f6c680d083a4416. Each row below is a
proposed S and a regression responsibility. Start each row open. Record
its disposition and proof in the [task history](../history/M5-T600-component-quality.md)
under the same ID. Only [Current](../states/CURRENT.md) admits execution.
Review new, moved and removed files against this inventory at every handoff.
Record scope changes and revisit affected earlier rows before proceeding.

For each row enumerate tracked production, test, setup, tool and build
inputs and the real consumers. Record path or edge, responsibility, gate,
precondition, normal behavior, failure and teardown, test owner, before
and after evidence, status and receiver. Accept with proof or mark
inapplicable with a reason. Blocked findings name their prerequisite.
Any transfer needs an explicit receiver and owner disposition. Open
violations and unsupported claims prevent acceptance. A passed build
cannot substitute for this review.

### Batch one, directory order

Order by exact component directory name, pairing src and test once.
Counts are baseline tracked files in the pair. For app-runos count its
own root. Include related registrations and tools by responsibility.
Trace incoming and outgoing includes, calls, callbacks, target links,
generated inputs, private layouts and test fixtures. Fix the local
violations and wrong-way edges now. Record shared extraction candidates
with all callers for batch two.

| S | Component | Files | Specific proof in addition to all seven gates |
| --- | --- | ---: | --- |
| S1 | app-my5160 | 12 | XT binding, ROM validation, DMA deadlines and boot observer ownership |
| S2 | app-my5170 | 17 | AT construction, firmware mapping, reset and Setup acceptance |
| S3 | app-mydeskpro386 | 58 | D4 routes, parity, failure rollback and Model 40 boot |
| S4 | app-mynes | 101 | Core, Machine and Product ownership, input and snapshot transitions |
| S5 | app-myob300 | 21 | System card, board, power, pointer and backend handoff |
| S6 | app-mypc110 | 59 | DSTN, storage, power and device scheduling |
| S7 | app-myraidenii | 58 | V30 binding, board, frame and input responsibilities |
| S8 | app-nxvm | 102 | Firmware generation, default AT binding, display and restart |
| S9 | app-runos | 6 | Colocated build, checks and test graph. No executable at baseline |
| S10 | x86-core-base | 52 | Neutral contracts, physical memory, ports, time and invalidation |
| S11 | x86-core-soft | 231 | CPU, FPU, Machine, fault order and instruction timing |
| S12 | x86-core-whp | 18 | Native VP, exits, cancellation, mapping and cleanup |
| S13 | x86-nxvm | 476 | Chips, board variants, Machine and Product. Reconcile vertical graph |

S13 exit requires a reconciled module and package graph for production,
tests and build selection, including indirect and reverse callback edges.
Separate construction-time binding from runtime dependencies. Retain
one state owner and one route per behavior. Resolve cycles, private access
and unjustified outward edges before horizontal consolidation.

### S14, Windows automation review

The owner inserted this review after batch one. Apply the
[tool order](../../rules/EXECUTION.md#command-and-automation-tools) to
repository automation and generated commands. Remove redundant launches,
check script policy, retain justified native probes and verify cleanup
safety and both Windows build graphs. Keep product inputs unchanged.
Resume the layer reviews only after separate admission.

### Batch two, outer to inner

Each S owns one source layer. Migrate all callers and their tests in the
same reviewed change series, splitting commits by target. Record the old
and new graph and prove equivalent results and failure ordering. Remove
superseded paths. Distinct machine, timing or platform semantics need
explicit justification. An independent App may skip layers.

| S | Layer | Horizontal review and permitted extraction |
| --- | --- | --- |
| S15 | Nine Apps | Remove sibling imports and copied fixtures. Move common PC behavior to x86-nxvm. Preserve App identity and hardware facts. Keep non-PC Apps independent. |
| S16 | PC family, x86-nxvm | Compare board variants, chip adapters, Machine and Product. Move shared board logic to board-base and neutral execution responsibilities to their Core owner. |
| S17 | Execution backends, Soft and WHP | Compare dispatch, lifecycle, mapping, transfer completion and error paths. Share identical contracts and operations through Base. Keep native VP and software execution separate. |
| S18 | Core Base | Reconcile peer modules, eliminate duplicate routing and redundant validation. Reuse existing inner public capabilities. No dependency on a backend or App. |

Require concrete callers with the same semantics, lifetime and failure
contract before extraction. No generic manager, second dispatch path,
cross-package private fixture or forced dependency on PC code. Verify
backend selection through the composition root and the actual link graph.

### Batch three, integrated review

| S | Scope | Exit proof |
| --- | --- | --- |
| S19 | Whole repository within the frozen boundary | Reconcile all preceding rows against final source, tests, shared setup, root registration, CMake, tools, presets, manifests, documentation and release inputs. Repair remaining cross-component violations and recheck consumers. |
| S20 | Final reconciliation | Audit the cumulative union, verify identical final inputs against Large results, resolve any exceptions and close T600 after publication and remote review. |

Include test/setup, test/tools, root test helpers and product-specific
tooling. Trace each shared mechanism once across the final graph, including
failure injection, ownership of test cases and missing or duplicate
registrations. Check frozen packages by identity and public consumption only.

## Verification and acceptance

Apply [scope and depth](../../rules/EXECUTION.md#verification-tiers) and
[measurements](../../rules/EXECUTION.md#round-measurements) at each round.
For each changed function include additions, removals, decision totals and
peak complexity under one counting method. Record actual size changes,
removed and retained paths, correctness markers, timings and regressions.
Preserve negative cases and real integration coverage. Reuse equivalent
evidence once. Require Large across the final S impact at each S exit and
the cumulative T union at S20. Reconcile supported Windows lanes with the
[release matrix](../../rules/EXECUTION.md#required-release-variants),
including the 19-file check for Shared production changes. Keep RunOS
checks separate. Require final seven-gate judgments, graph and file
coverage, actual diff review, remote identity and a clean worktree.
