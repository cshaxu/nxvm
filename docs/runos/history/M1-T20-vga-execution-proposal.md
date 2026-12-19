# T20 bounded execution

## Bounded VGA execution

1. Classify [T13](../history/M1-T13-vga.md) misses by instruction, exit,
   translation and device work. Reconcile the [study](../etc/m1-vga-access.md)
   with the shipped 1744 operands and 616 exits. Include the late IRQ and
   NMI and divergent trace cases.
2. Define supported instructions and transient state. Evaluate direct
   continuation and owner-approved software execution. Extract reusable
   decode or operation semantics from x86-core-soft where justified into
   a shared internal dependency. Never link one backend against the other.
3. Implement the profitable path in the WHP executor. Keep VP authoritative
   at boundaries. Enter only on proven patterns. Commit each operand once.
   Resume at the exact next instruction on unsupported work.
4. Guard code, mappings, paging, permissions, flags, faults and partial
   progress. Cut for DMA, time, IRQ, NMI, cancellation and reset.
   No persistent second CPU, silent fallback or guest modifications.
5. Check architectural state, ordered bus trace and rendered frames,
   including interrupted paths and self-modifying code.
6. Ship and measure the matched helper against 60.350 to 30.758 ms
   history and 5x challenge. Report exits and actual SP2 boot separately.

First automate [scope](../../rules/EXECUTION.md#runos-integration-boundary).
Use the [ledger](../history/M1-T20-vga-execution.md).
