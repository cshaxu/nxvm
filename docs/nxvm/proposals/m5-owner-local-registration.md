# Owner-local build and test registration

## Reason and scope

Mixed discovery remains after
[T601](../history/M5-T601-verification-throughput.md) and
[T602](../history/M5-T602-variant-delivery.md). Preserve their actual
deliveries and failures. Both tasks missed the end-to-end separation
objective. Splitting execution batches after aggregate discovery does
not satisfy it.

At 2c5ccf815, tools/shared/qualification.js discovers entire CTest trees
and requires matching aggregate registrations. tools/shared/owners.js
partitions the selected cases later. Receipt run-c6e2a099-d26e-4fbc-a82b-225817dbc6ec
listed 728 entries for x64-default and executed 5 there. The x64-runos
list held 607 for 28 executions. Listed counts include unselected cases,
not duplicate executions. S17's 187.698 s discovery is a historical
observation, not a steady cost or proof of cause.

## Candidate stages

1. Inventory all Windows registrations, fixtures, labels, ownership,
   tool checks and real dependency edges. Map old cases to exactly one
   registration owner per required ABI and variant. Include the eight
   packages, nine Apps and repository checks. Keep separate standalone
   package, link parity and composition checks where behavior differs.
2. Separate configuration targets and CTest registration at source.
   Remove mixed default, common and profile inventories and their
   aggregate parity requirement. Include RunOS and inspect all WHP
   variants. No renamed mixed lists, full-tree discovery followed by
   filters, or duplicate inner tests. Reuse Ninja objects and caches.
   Preserve frozen trees. Escalate any upstream blocker with evidence.
3. Compose full delivery from owner inventories. Use ABI and backend as
   dimensions. Bind discovery, coverage, invalidation and recovery to
   each affected owner. Check cross-owner fixture dependencies and recovery after a second
   failure. Keep shared resource coordination, outward
   selection and per-product release proofs. No hand-built case lists.
4. Verify the mapping, timing and failure recovery using existing history
   and normal Windows acceptance. Record gaps and evidence at closure.

## Exit conditions

- No aggregate test graph required for configuration, discovery,
  execution, coverage or recovery. Inspect generated registrations on
  cache misses and hits. Each list contains only its owner's cases even
  before selection. Explain every difference between registered,
  selected, executed, equivalent and reused counts.
- Private App changes with valid dependencies neither build nor enumerate
  unchanged inner tests or other Apps. Verify Soft-only, WHP-only,
  shared changes and a single failed case. Preserve the RunOS boundary.
- Reconcile every original case, fixture and property against its receiver.
  Block closure on any missing, ambiguous or redundant registration,
  weakened assertion, false reuse or unaccounted release. Include
  repository checks, x86 and x64, 19 releases and the RunOS preview.
- Report discovery, build, publication, unit, integration and recovery
  costs by owner, elapsed time and cumulative work separately. Reuse
  historical data without control runs. No new benchmark requirement.
