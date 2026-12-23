# WHP I/O and VGA execution

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission.
Start after T23 closes and before [native devices](../history/M1-T26-devices-proposal.md).
Keep both T23 boot targets in T23. Allocate the task number at admission.

Delivered as T24 S1 through S11 with four workstreams.
Use the [T20 exit counts](../history/M1-T20-vga-execution.md#s8-acceptance)
and [T21 painting intervals](../history/M1-T21-display.md#actual-vga-painting)
as historical context. Keep a separate cost, change, validation and
remaining-gap record for each workstream. Do not credit one gain twice.

## Scalar port I/O

1. Profile the accepted Windows 2000 SP2 and XP SP3 paths. Separate
   isolated IN and OUT, repeated reads, existing continuations and REP.
   Count exits, register operations, device callbacks and host CPU time
   per completed operand by direction and width. Use T23 records where
   comparable. The earlier scalar trial regressed, so identify the cost
   before selecting a replacement.
2. Evaluate direct scalar handling in x86-core-whp using validated exit
   state. Cover immediate and DX ports, 8/16/32-bit data, preservation of
   unaffected register bits and exact instruction advancement. Route
   each operation through Machine once. Fall back before any side effect
   on unsupported forms. Never replay an accepted transfer after failure.
   Preserve faults, debug state, IRQ boundaries, device time, cancellation,
   string I/O and MMIO. No firmware, driver, frozen tree or Soft changes.

## Bounded continuation coverage

In x86-core-whp rank chain breaks by site, frequency and time. Extend
safe high-cost scalar, MMIO and mixed sequences using shared decode and
CPU semantics. Report eligible and completed operations, chain lengths,
native exits and register traffic for equal work. Test faulting pages,
self-modifying code, maps, interrupts and partial progress. Resume at the
first uncommitted instruction. Never raise budgets to hide missed events.

## VGA device processing

Profile the shared x86-nxvm adapter separately from VP and frame costs.
Reduce redundant planar address, mask and latch work where state allows.
Preserve read side effects, plane selection, write modes, register changes
and scanout. Verify latch state and pixels, boot art and progress motion,
shutdown drawing and both VGA/linear transitions. Report drawing intervals
against the T21 200 ms and 100 ms challenges separately from total boot.

## Machine scheduling

Attribute per-transfer dispatch, time publication, mapping and interrupt
checks to their actual owners. Remove proven redundant work only while
preserving Machine ownership, Soft timing and backend API parity. Exercise
IRQ at operation 19, DMA arbitration, map changes, cancellation, reset
and device deadlines. Report CPU per transfer and control tail latency.
Keep policy out of shared execution code and retain all eight frozen trees.

## Joint exit

Verify matched unit and real VP cases, including side-effecting reads,
   partial register updates, port order and error propagation. Exercise
   both graphical cold boots, PCI enumeration, IDE and input on the
   delivered preview. Report CPU, wall time and exit count separately.
   Require a measured real workload gain with unchanged guest work and
   no unexplained regression. Do not infer a QEMU ranking. Apply the
   [performance checks](../design/PERFORMANCE.md#m1-performance-acceptance-after-t12)
   and RunOS integration boundary.

## T24 convergence ledger

S12 reports executor time and cost per attempted step excluding translation.
S13 reports native exits, useful bus work and translation cost. Both track
installed menu, CPU and shutdown against individual historical bests.
Additional exits are acceptable when they reduce end-to-end cost.

Owner target: no performance loss against QEMU on any comparable
metric. Keep one row per guest, workload and metric, never an aggregate
score. Start with QEMU WHPX on the same Windows host, one VP, 128 MiB,
the same firmware where possible, matching disk state, guest settings,
resolution, driver and completed work. Record version, acceleration,
machine, device and caching differences. TCG and unmatched paths are
separate. Never attach a writable reference image or add a VHD.
Use existing evidence first. No independent warmup or historical rerun.

For throughput and useful frames require RunOS/QEMU >= 1. For time,
latency tails, CPU cost, exits per equal operation and resource use
require <= 1 when comparable. Compare zero directly. Report spread,
noise and absolute deltas. A theoretical cost bound is a design check,
not an observed pass. No offsetting regressions. Report each unmeasured
or unmatched row explicitly. Preserve the absolute RunOS challenges.

| Batch | Required unit and evidence | Owner and initial disposition |
| --- | --- | --- |
| S1 inventory | Both installed graphical boots to interactive menu. Identify exit paths and external reference availability. | RunOS, [guest counts observed](../history/M1-T24-execution.md#native-exit-census), reference deferred to joint review |
| Scalar | IN and OUT by width, immediate and DX, repeated versus isolated, REP separate. CPU, exits and register calls per operand. | WHP, [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) and [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) and [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) and [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits), [S6 continuation and memory exits](../history/M1-T24-execution.md#s6-continuation-and-memory-exits), [S5 scalar retirement](../history/M1-T24-execution.md#s5-scalar-retirement) and [S4 direct ports](../history/M1-T24-execution.md#s4-direct-scalar-ports-and-machine-overhead) |
| Continuation | Per eligible scalar, MMIO and mixed site, stops, coverage, IRQ19, faults, remap and restart. | WHP, S3 joint qualification and [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) and [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) and [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) and [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits) |
| VGA | Planar, register and latch effects, visible pixels, animation and shutdown painting versus linear transitions. | x86-nxvm, S2 planar access and [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) and [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) and [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) and [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits) |
| Machine | Dispatch, deadline, maps, IRQ, DMA, reset and cancellation per transfer and control tails. | WHP Machine, S2 service interval and [S11 continuation stops](../history/M1-T24-execution.md#s11-continuation-stops) and [S9 and S10 joint acceptance](../history/M1-T24-execution.md#s9-and-s10-joint-acceptance) and [S8 string and dispatch results](../history/M1-T24-execution.md#s8-symmetric-strings-and-dispatch) and [S7 scalar and exit results](../history/M1-T24-execution.md#s7-scalar-cost-and-remaining-exits) |
| Joint | Both releases, boot, shutdown, idle CPU, input, controls, drawing, disk, CPU, RAM and drift. Preserve the [scorecard](../design/PERFORMANCE.md#challenge-scorecard). | RunOS, [S3 joint evidence](../history/M1-T24-execution.md#s3-bounded-continuation-and-joint-delivery) and [residuals](../history/M1-T24-execution.md#s3-review-and-disposition) |

Use direct evidence for accepted cells. Require a reason for inapplicable
cells. Record a named receiver and admission condition for deferrals and
a specific prerequisite for blocked cells. Resolve all mandatory cells
before closure, including the joint exit above. Missing QEMU evidence
blocks parity claims. Keep working on measurable RunOS improvements.
