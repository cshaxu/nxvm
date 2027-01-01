# Single-vCPU execution, clocks and scheduling

The owner approved this task as the next admission after
[T44 Glass qualification](m2-glass.md) closes. Assign the identifier at
admission. Keep graphics defects, release and recovery in T44.
Take the [S28 callback findings](../history/M2-T44-glass.md#s28-p71---listener-drain-and-single-vp-handoff)
and the S29 ledger. Separate late timer callbacks from cancellation,
runnable delays and missed DWM sampling opportunities.
Use its final evidence to select remaining work on one VP before
[combined NT6 acceptance and M1 regression](m2-acceptance.md).

Reduce the cost of running the guest and the time runnable work waits.
Separate missing guest submissions from delayed completion, scan and
host presentation. A cycle without a new submission alone cannot identify
the cause. Preserve hardware timing, guest services, workloads, ambient
DPI, clock progress and the shared Soft and WHP Machine contract.
Exclude SMP, guest-specific shortcuts and changes to frozen components.

## Candidate stages

1. Attribute time to VP execution, exits, Machine, devices and host waits.
   Align guest ready and running intervals with submissions and display
   deadlines. Separate thread CPU, WHP call wall time and VP runtime.
   Report overlap and unexplained time without summing nested intervals.
2. Measure exit handling, register traffic, translations, cancellation
   and re-entry per completed operation. Remove demonstrated redundant
   work while retaining IRQ, DMA, fault and stop boundaries.
3. Reconcile software continuation costs with native re-entry by workload.
   Preserve the existing execution cores and choose by total cost per
   useful operation. Report exits separately from elapsed time.
4. Trace RTC, PIT, PM timer and QPC against host time across boot, load,
   idle and resume. Separate drift, deadline lateness and delivery phase.
5. Trace PIC and APIC assertion, wake, acceptance and guest service.
   Check masking, acknowledgement, pending requests and reset.
6. Reduce redundant Machine wakeups and deadline work around HLT.
   Verify device ordering, prompt control response and idle CPU.
7. Resolve Vista long stalls by correlating background work, storage,
   timer reads and CPU availability with window movement. Establish
   causality per stall before changing a hot path. Keep normal services.
8. Qualify Windows 2000, XP, Vista SP2 and Windows 7 SP1 on one VP.
   Check boot to interactive Start, settled shutdown, input, idle,
   clocks and applicable display workloads. Hand the evidence to the
   combined gate with original media and configuration distinctions.

Plan each stage from the previous findings. Group commits by ownership
for evidence, affected shared mechanisms and tests, RunOS integration
and documented disposition. Reuse comparable T24, T36, T38, T40 and
[T44 records](../history/M2-T44-glass.md). Do not rerun historical builds.
Use targeted checks during implementation and one affected Windows
qualification with RunOS integration and release measurements.

## Targets and closure

Apply the [performance matrix](../design/PERFORMANCE.md). Compare equal
work with minimal native WHP where a valid reference exists. Target at
least 98 percent of integer throughput and 95 percent each for sequential
RAM, random RAM and paged access. Report pure VP and HLT overhead separately.
Target static desktop CPU at most 2 percent of one core and absolute QPC
error at most 0.1 percent. Record host load and guest background activity.

At S8 P2 the owner removed the native 1080p requirement. Test both Glass
desktops at 60 Hz with overlapping moving windows at the actual client
size. Record host DPI, visible area and guest mode separately.
Keep historical measurements tied to their original modes. Target at least 59.5 distinct visible updates per second,
p95 and p99 intervals at most 18 and 22 ms, fewer than 0.1 percent above
33.3 ms and no steady interval above 50 ms. Target visible input p95 at most 30 ms and complete resize redraw
p95 at most 200 ms. Preserve T44 input, resize,
flip and recovery gates. Report the worst burst and sampling limitations.

At admission create one ledger in task history covering the eight stages
above by mechanism, guest, workload and lifecycle transition. Link each
entry to its measurement, regression owner and disposition. Require direct
proof or justified non-applicability for mandatory coverage. Record any
blocked prerequisite and the receiving task for explicitly deferred scope.
Missing required proof, unexplained regressions or correctness failures
block closure. Record missed challenges with cause and disposition before
handoff. Keep combined acceptance and optional dual vCPU separate.
