# Build and test architecture issues

## Objective

The owner requests a separate second M5 candidate to eliminate repeated
compilation and testing of the same source across the eight shared packages
and nine Apps. Follow [owner-local registration](m5-owner-local-registration.md).
That work separates inventories. This task removes redundant actions even
when each inventory has a single owner. Keep the [outward deployment rules](../../rules/EXECUTION.md#outward-deployment).

## Candidate stages

1. Trace each source through CMake targets, Ninja commands and dependencies,
   test support, standalone builds, product variants and nested test tools.
   Use existing logs and receipts to rank duplicate work by source, count
   and cost. Separate build requests, cache hits, compiler executions,
   link actions and actual test invocations.
2. Give each equivalent compilation one producer. Share its object or
   library across eligible consumers using existing build mechanisms.
   Avoid duplicate scheduling even on cache hits. Account for headers,
   generated inputs, compiler and target ABI, definitions, include order,
   flags, path-sensitive output, PGO, LTO and instrumentation. Preserve
   independently required package contracts and distinct variants.
3. Consolidate equivalent test invocations and map each covered obligation
   to the recorded execution. Compare binary and script contents, command,
   inputs, environment, working directory, fixtures, lifecycle and purpose.
   A common source path or test name alone proves neither equivalence.
   Keep distinct unit, integration, failure, ABI and backend coverage.
4. Verify clean and incremental dependency behavior using existing evidence
   and scoped Windows acceptance. Check a shared header change, a private
   App edit, a missing object and failure recovery. Rebuild or retest only
   invalidated work. Preserve required independent executions.

Use existing receipts and normal Windows acceptance without separate
warmups, control builds or archival reruns.

## Exit conditions

- One compile per proven equivalent input set and one execution per
  equivalent test obligation. Explain every necessary repeat. Unproven
  equivalence retains the work and an explicit disposition.
- Report per-source and per-owner counts, avoided compiler and test calls,
  cumulative cost and elapsed time. Separate fresh execution, equivalent
  coverage and authorized historical reuse. Do not infer a speedup from
  cache hits alone.
- Reconcile coverage and releases against the prior inventory. Preserve
  frozen trees, Windows ABI and Soft/WHP distinctions, required standalone
  contracts, the 19 releases and RunOS preview. No new product scope.

## Corrective delivery after S1

S2 owns shared producers and Board linkage including the historical PIC cascade.
S3 owns shared test fixtures, CPU tests and verifier work. S4 reconciles
all S1 ledger rows, incremental invalidation and the 20 outputs. Owner
requires one combined acceptance after implementation. Preserve S1 and
all independent build requirements. App budgets remain separate.

## Canonical qualification

Owner approved S5 canonical ABI and standalone packaging contract, S6 all App bindings, S7 single owner inventories and recovery, S8 one combined Windows acceptance after code completion. Compare against S4 by registration, command purpose, ABI and release. Retain actual distinctions, report every repeated action and audit source and test identities per component. No separate benchmark. Follow [Td S205](../../rules/EXECUTION.md#canonical-qualification).
