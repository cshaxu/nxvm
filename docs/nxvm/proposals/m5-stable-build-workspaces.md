# Stable build and test workspaces

First M5 candidate by owner direction. Allocate the numeric task at
admission. NXVM coordinates Shared tooling and the affected App fixtures.
Follow [Build Tree Hygiene](../../rules/EXECUTION.md#stable-scratch-paths-and-handle-lifetime).
Keep the frozen packages, product behavior, release matrix and acceptance
coverage intact.

## Evidence and intent

The audit counted 1,389 run directories among 1,693 top-level build
directories. This measures path churn, not leaked handles. In
tools/shared, entry.js assigns a run identity and qualification.js reuses
CTest slots within that run. NXVM_TEST_OUTPUT also points at the evidence
directory. RunOS windows.cjs and test/tools/owner_media.js stage binaries
in fresh directories. recovery.js consumes progress, manifests, logs,
JUnit and hashes across attempts. candidates.js can still need an initial
EXE. Overwriting all run data would break those consumers.

## Candidate stages

1. Separate immutable receipts from disposable output. Keep unique logical
   run IDs and traceable recovery chains. Reuse build/current paths by
   owner, configuration and leased slot. Isolate simultaneous cases within
   a slot. Include standalone entry points and conflicting sessions.
2. Migrate the shared scheduler, CTest workspaces, CMake staging and App
   fixtures. Close streams and handles, release working directories and
   wait for child exit before recycling. Keep product media in place.
   Preserve genuine multi-instance tests and documented tool constraints.
3. Check new unmanaged paths and enforce lifecycle cleanup at slot release
   and round exit. Extend clear_build.js with ownership-scoped verification.
   Its whole-tree --require-clean cannot decide another session's ownership.
   Block success on unexplained residue. Preserve the original failure.
4. Prove reuse on success, failure, timeout, cancellation, interrupted
   ownership and repeated recovery. Exercise simultaneous jobs, locks,
   stale output rejection and candidate publication. Inventory existing
   residue separately. Reclaim only reviewed, unreferenced disposable
   files. Protect caches, active jobs, user files and required evidence.

## Acceptance

Use focused lifecycle checks and one coordinated Windows acceptance for
the affected targets. Report distinct paths, retained files and bytes,
owned process handle counts where observable, cleanup time and residual
owners. Demonstrate bounded scratch growth, valid failure replay and no
cross-job writes or deletions. Missing evidence, stale results, unsafe
ownership or unexplained growth block closure. Record any retained path
with reason, owner and release condition. No blanket purge or extra
performance comparison run.
