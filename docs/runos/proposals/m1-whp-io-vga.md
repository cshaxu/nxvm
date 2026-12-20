# WHP I/O and VGA execution

[Queue](../states/QUEUE.md#m1-candidates-after-t12) owns admission.
Start after T23 closes and before [native devices](m1-native-devices.md).
Keep both T23 boot targets in T23. Allocate the task number at admission.

One candidate T with four required workstreams. Plan S at admission.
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
