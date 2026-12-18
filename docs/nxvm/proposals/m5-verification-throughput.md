# Windows verification throughput

## Outcome and clocks

Aim for a repeatable **under 600 seconds** for repository Large on the
normal warm Windows developer build. Use one external monotonic clock from
the first preparation, configure or inventory command through the last
required x86/x64 Release build, specialized gate, full unit suite on each
width, x64 integration and result reconciliation. Include mandatory
profile, media, native, WHP and RunOS work for the selected scope. Count
all waits, retries and setup within that interval. Do not prebuild outside
the clock. Preserve a separate full-delivery clock through publication,
deployed checks, restoration and final receipts, including any overlap.
Report push latency separately. A five-lane subtotal cannot stand in for
the full scope.

Report unchanged warm, representative incremental and shared rebuild costs
separately. Compare identical starting cache states and replay the same
change on both sides. Use isolated inputs for invalidation trials and keep
the eight imported trees untouched. Label toolchain transition costs.
The target applies to warm runs. Always report incremental and delivery
times alongside it. Never infer the result from summed test durations.

## Cached Windows linking

Next T601 continuation after RunOS T12 S4 hands off the clean tree.
Prioritize the linking part of item 4 below. Shared owns build graph
and delivery tools. Keep product code, ABI, frozen trees and guest
behavior unchanged. Return the tree to RunOS before T12 LBA48.

At 26ca149a7 the cached Windows run
`run-3c668775-6f90-4e10-9464-1fdcb0ecd62c` reported 1138.221 s in
the build stage, 42 C object actions and 972 executable link actions.
The stage includes configuration and checks. Count actions separately
from unique targets. Serial LTRANS warnings alone do not establish cost.

Candidate commits, subject to evidence and target ownership:

1. Attribute relinks with Ninja explanations, graph edges and timings
   by width, profile, root and standalone tree. Separate configuration,
   archive changes, LTO and critical path from summed parallel work.
2. Isolate one cause at a time. Trial narrower proven dependencies and
   measure test link costs separately. Preserve Release LTO, PGO, strict
   flags, standalone closure, freshness checks and required links.
3. Compare warm no-op, test-only and matched HDC implementation edits
   on baseline and candidate. Alternate repeated runs on one idle host
   with identical caches at entry and the same concurrency budget.
   Report elapsed and CPU time, action counts, tails and failures.
4. Retain only repeatable end-to-end gains with matching test inventories,
   complete Windows verification and publication under the clocks above.
   Block adoption on missing coverage, stale output or regressions.
   Otherwise close an inconclusive experiment with the candidate reverted,
   measurements and remaining costs recorded. Do not waive the T goal.

## Investment order

Use the following order within one S. After each experiment rank remaining
work by measured seconds removed from the longest dependent chain per
engineering hour, discounting failure and maintenance risk. Stop expanding
scope when the target is demonstrated. Preserve the smaller implementation
when savings cannot be separated from noise.

| Order | Change to evaluate | Decision and evidence |
| --- | --- | --- |
| 1 | Establish the live inventory and time the existing path. Compare WinLibs CMake/CTest 4.3.3 with Kitware 4.4.1 in job-local environments first. | Use identical GCC, Ninja, ccache, flags, CPU budget and fixture inputs. Check the common 125 names, launch cost, Types and boundary probes. Include cache transition cost separately. Keep the faster compatible pair only after full equivalence. |
| 2 | Chain existing commands without operator gaps. Trace nested checks and collapse proven duplicate source checks. | Compare resolved commands, directory semantics, files, generated inputs, toolchain, flags, profile, binaries, environment, fixtures, media and checkpoints. Record each registration and its execution. Unknown identity runs separately. Keep width-dependent checks and every required link. |
| 3 | Pilot four versus eight background workers, then interleave width pipelines under one measured CPU and memory ceiling. | Partition by writer, temporary files, disks, ports, process handles, clipboard, audio, native input, private desktop and WHP ownership. One writer per tree. Retain serial constraints, isolate negative compilation and run benchmarks exclusively. Reject extra contention, paging or timeouts. |
| 4 | Inspect Ninja links, strict direct compilation, repeated configuration and default/legacy profile builds. | Bundle compatible targets and measure persistent isolated profile caches against the cost of extra links and storage. Keep Release LTO, strict flags, independent package builds, required links and restored defaults. No product graph rewrite without demonstrated benefit. |
| 5 | Reduce the longest remaining media and release waits. | Overlap only proven independent software probes. Preserve CMOS dependencies and actual guest input. Diagnose stalls with timestamps. A changed screenshot, early stop or timeout cannot count as success. Keep all original desktop, CRC, exit and deployed identity requirements. |
| 6 | Reconcile the final schedule against the original and perform repository Large. | Publish raw paired timings, median, range, tail, host CPU and peak memory, failed attempts, exact planned and executed identities, output hashes and the remaining bottleneck. Document one reproducible invocation and the serial fallback. |

## Pilot and acceptance

Keep the [original scheduling controls](../states/QUEUE.md#verification-throughput-study).
Run one warmup and three alternating pairs for the scheduling pilot.
Use narrow matched trials to discard poor ideas before the full comparison.
Only a complete matched Large series can establish the time goal. Require
median below 600 s with all retained candidate runs below the limit for a
repeatable pass. Report every miss and unrun lane. Keep failures in the
ledger and investigate before any repeat. If the target remains out of
reach, report the measured floor and outstanding work for owner disposition.

Follow [execution](../../rules/EXECUTION.md#verification-tiers) throughout.
No relaxed deadlines, dropped tests, prior-run substitutions, global PATH
changes or dependency on another checkout. No changes to frozen components,
guest behavior or release policy. A rule change needs separate approval.
