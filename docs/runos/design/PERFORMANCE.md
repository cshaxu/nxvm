# Execution and performance

## Full-speed policy

Run guest computation without emulating a historical MHz limit. Guest time
tracks elapsed unpaused time at a normal rate. Do not add mechanical seek,
rotation or bus wait delays solely for historical fidelity. Preserve register
transitions, interrupt latching, controller completion and guest-visible
timer behavior. No speed UI or implicit Turbo mode.

Keep three quantities separate. A host service budget requests a wakeup.
Executor service ticks measure work inside the call. Guest time also needs
an explicit policy for waits outside the call. Only Machine advances devices.

| Boundary | Required behavior |
| --- | --- |
| Enter | Process pending control and due events. Derive the next wake from board deadlines and a bounded control interval. Avoid an instruction budget for WHP. |
| Exit | Complete the operand and account for measured service once. Recompute deadlines after writes that change them. A zero-tick return is valid. Never charge a requested budget as elapsed time. |
| Idle | HLT waits for a deliverable event or control. Account for idle time once, outside measured service. Respect masked HLT, NMI and reset. Never spin on a pending masked IRQ. |
| Late delivery | Reconcile elapsed time and overdue edges using device-specific latch and coalescing semantics. Preserve fractional remainders. Do not equate cancellation latency with a guest deadline. |
| Pause and resume | Freeze guest progress during user pause. Rebase the host anchor on resume. Test suspend and host scheduling gaps separately. |
| Present | Decouple display publication from VP execution. Target 60 Hz presentation initially. Drop obsolete presentations while retaining authoritative video state. |

## Optimization order

1. Reuse stable direct RAM and read-only ROM mappings. Count actual remaps
   separately from revision checks. Keep watched, aliased and VGA device
   accesses observable. Invalidate affected mappings before the next entry.
2. Measure port exits, REP operand counts and timer arm/drain costs. Keep
   current per-exit return and callback lifetime guarantees until a shared
   change proves equivalent ordering under cancellation and reset.
3. Measure I/O commands, host reads/writes, flushes and bytes separately.
   Coalesce only within valid command and durability boundaries. PCI IDE
   DMA is a later transport for the same media provider.
4. Measure display conversion and presentation independently. A linear
   framebuffer helps only when the active guest driver actually uses it.

## Round measurements

Apply the [seven review gates](CODING.md#seven-review-gates) from the first
executable change. Before each round select the smallest repeatable
workload that exercises the change, its correctness marker, work count,
baseline revision and limits. Repeat for each implementation P and each
experimental revision used for a decision. Never defer this to M1 or M2.

- Start with launch through the verified RAM signature and HLT. Measure
  wall time and process CPU time per completed run. Add an affected-path
  metric such as exits per operand, bytes per second, idle CPU, wake
  latency or frame time as soon as the path exists.
- Use the comparison controls below. Record host, build, commands, inputs,
  units, sample counts, failures, median, spread, absolute and relative
  change where defined, and tail latency for responsive paths. Link raw
  samples. Keep diagnostic counters separate from release timings.
- The first working path establishes a measured baseline. For a changed
  workload remeasure the common subset and label incomparable results.
  Never assign zero cost to missing data. Investigate regressions, retain
  failed samples and repeat noisy comparisons within the declared budget.
  Missing measurements, unexplained regressions or inconclusive required
  comparisons block acceptance.
- For documentation, tools or build-only rounds time the relevant check,
  tool or build and record its scope and result. Explain why guest timing
  does not apply. When runtime behavior is affected, measure it as well.

## Evidence at every milestone

Use the same host, build settings, guest inputs, firmware hashes and
observable endpoint. Separate cold and warm starts. Report repeated samples,
median and spread. Compare uninstrumented release runs with counters off
before attributing gains. Never combine historical standard-speed scores
and unrestricted throughput in one ranking.

| Workload | Record alongside elapsed time and host CPU time |
| --- | --- |
| Reset to POST, firmware disk read and first prompt | Guest markers, disk bytes, VP entries, exits by reason, IRQs and map changes |
| Integer and memory loop, IN/OUT and REP I/O | Verified result, work units, bytes per exit, host time in timer and completion paths |
| Idle and sustained computation | Guest clock drift against host active time, wake count, input and stop latency, pending interrupts |
| Text and graphics | Reference image or cell hash, produced and presented frames, input response, MMIO exits |
| Disk persistence | Readback hash after reset and process restart, footer integrity and error behavior |

A faster result with lost IRQs, drift, incorrect pixels, lost input or
different persisted bytes fails. Set numeric budgets after obtaining a
repeatable baseline. Keep separate baselines for RunOS and
[historical products](../../nxvm/etc/evidence/t598-s2.md).

## Evidence carried into M0

- [Timer lifetime](../../nxvm/etc/evidence/t595-s10.md) permits reuse
  across exits. Test expiry and cancellation through VP recreation.
  A 1 ms control cap does not imply 1 ms delivery precision.
- [T598](../../nxvm/etc/evidence/t598-s2.md) measured a 35.73% paired
  median reduction for 40000 checked real-mode text reads. The gain
  removed redundant translations. There were still 4096 exits for
  4096 device reads in the Board probe. Scalar polls and HLT remain
  risks. HLT consumed 93.94% of one logical CPU in that product test.
  Measure idle and busy control response before committing to firmware.
- [T599](../../nxvm/etc/evidence/t599-s1.md) verified visible 640x480x32
  guest pixels and nine host-side mode combinations. The mapped pass
  avoided all 4096 store exits. At 1080p a cursor update converted
  1024 pixels but commit still cost about 1.05 ms. Full redraw conversion
  rose 1.1%. Queue-to-Window ACK p95 fell from 1.444 to 0.900 ms.
  Measure actual paint separately. None of these figures is a RunOS SLA.

## Qualification gates

In M0 collect synthetic compute, sequential and random RAM, time drift,
busy stop, masked halt, IRQ and NMI wake baselines. Add POST and reset
markers with firmware. Record the host, power policy and loaded profile.
Set repeat count, noise rule, useful improvement, regression thresholds
and response limits before comparing candidates.

In M1 repeat the controls on the complete DOS machine before NT work.
Add scalar polling, REP INS/OUTS, IDE PIO command, sector and flush
counts, VGA text and graphics, candidate LFB, frame consumption and
actual paint. Record wall and CPU time, throughput, exits by reason,
idle occupancy and median, p95 and maximum response. Compare identical
guest work serially, alternate order after warmup and retain failures.
Report absent LFB support explicitly. VGA remains required.

In M2 repeat against each Windows installation and its own baseline.
Separate driver takeover, sustained workload, application response,
clock drift, persistence and shutdown. An unexplained regression or
inconclusive comparison cannot establish acceptance.
