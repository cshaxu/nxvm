# WHP nested page fault reduction

T46 follows [T45](m2-single-vp-performance.md), before the
[VM comparison](../history/M2-T47-comparison-proposal.md).
Reduce the cost of first writes to ordinary guest RAM without stalling
the machine for a bulk population pass. Keep one VP and the existing
[performance targets](../design/PERFORMANCE.md).

## Evidence and limits

At 5ec41c7b90 a private Win2000 SP2 Overlay probe observed 86,071
WHP nested page fault intercepts in a 1,752 ms zero-thread sample
window. Refreshing 1,792 MiB in one synchronous pass gave 5,571
intercepts in 668 ms including 264 ms of preparation. The latter
pause rules out shipping that approach. The probe used a guest-specific
trigger solely for attribution. Neither a cold-boot gain nor a specific
Hyper-V eviction policy was established. PFN spans can skip pages.
Keep these samples separate from release results.

## Candidate stages

1. Record a convergence ledger by guest and workload. Reconcile existing
   T45 evidence, initial GPA population, remaps and later first writes.
   Separate host faults, guest faults, WHP NestedPageFaultIntercepts,
   VP runtime and exits to userspace. Establish a safe measurement
   interval and a latency budget against the next device deadline.
2. Implement bounded preparation in x86-core-whp for eligible mapped
   writable RAM. Review initial population as well as repeat work.
   Use measured pressure, available time and mapping ownership to choose
   ranges. Aggregate counters cannot identify individual GPAs. Compare
   preparation cost with avoided stalls, back off without benefit and
   avoid recurring idle scans. Bound each call and total work per turn.
   Yield for input, interrupts, stop and reset. Record overruns.
3. Verify content preservation, mapping changes, cancellation, teardown,
   unsupported advice and failures. Retain normal demand access when
   advice is unavailable. Exclude ROM, MMIO, framebuffer, aliases,
   parity, dirty tracking and special windows. No guest signatures,
   fixed addresses, boot delays, OS or disk detection, guest edits,
   new public ABI or Soft timing changes.
4. Qualify the release on each installed guest and hand off measured
   gains, neutral cases, regressions and remaining limits separately.

## Acceptance

Use the [protected disks](../etc/operations/policy/source-policy.md#local-test-disks)
serially in Overlay on the same Windows host. Cover Windows 2000 SP2,
XP SP3, Vista SP2 and Windows 7 SP1, x86, one VP, 2 GiB. Record release
identity, disk digest, host load, memory pressure and guest configuration.
Reuse comparable historical evidence. Flag missing baselines explicitly.
Keep diagnostics distinct from release measurements.

For each guest report process creation to interactive Start, settled
shutdown to exit, idle CPU, working set, memory first-write throughput
and latency after idle. Include the Win2000 zero thread and Vista and
Windows 7 dual-window Glass frame pacing and input latency at ambient
host DPI. Record actual client dimensions, guest mode and visible area
under the [T45 sampling rules](m2-single-vp-performance.md#targets-and-closure).
Record sample counts, p95, p99 and worst stalls where supported.
Report nested counts and time, preparation calls, bytes, CPU and wall
time, longest uninterrupted pause and net workload change. Never sum
overlapping counter domains or infer application gains from fewer faults.

Require a demonstrated net benefit on affected workloads, bounded latency,
all four guest records and no unexplained regression. Keep the existing
functional gates, affected Shared consumer qualification and eight review
gates. Consolidate validation after implementation. Hand the qualified
release and comparable measurements to the VM comparison.

## Owner disposition

[T46 S2](../history/M2-T46-nested.md#t46-closure) closed on bounded
preparation replacing the bulk pause. The owner explicitly accepted
higher cumulative cost and transferred the original net-gain question
to the comparison. Retain the original criteria above for context.
