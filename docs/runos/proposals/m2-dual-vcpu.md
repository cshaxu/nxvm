# Optional dual vCPU for RunOS

Planned T47 remains at the M2 queue tail after
[T46 combined single-VP acceptance](m2-acceptance.md). Assign
a number at admission. Preserve the one-VP machine as the default and
[T38 measurement reference](m2-network-startup.md). No SMP credit
toward its target. [Vista ready threads](../history/M2-T38-startup.md#s6-vista-runnable-work)
motivate a trial. Exit samples do not predict speedup.

1. Establish the x86 machine contract, single socket topology and
   capability negotiation. Reject unsupported counts explicitly. Verify
   the installed Vista HAL in Overlay before drawing compatibility
   conclusions. Keep the Soft and WHP consumer API identical.
2. Give each VP its own execution, interrupt and continuation state.
   Match CPUID, fw_cfg, MADT and distinct local and I/O APIC IDs.
   Verify INIT, SIPI, IPIs and per-processor interrupts.
3. Coordinate one partition clock, deadline, DMA and device ownership.
   Quiesce both VPs for mapping, reset, pause and destruction. Prove
   memory ordering, atomicity and page-table validity before permitting
   speculative execution alongside another writer.
4. Validate two concurrently executing VP counters, guest processor
   enumeration, contention and recovery, normal Start and S5. Measure
   Vista RTM and Windows 7 SP1 wall and CPU time, input latency and idle cost against existing
   single-VP evidence. Retain Win2000 and XP single-VP functionality.
   For both NT6 guests record Start and settled X to exit with matching RAM, NAT, no optical media and normal learning. Report the [T40 gap](../history/M2-T40-performance.md#t40-closure) separately from any SMP gain. Keep original media unchanged. Serial alternation is insufficient.

At admission establish a ledger covering topology, interrupts, memory,
time, failure cleanup, guest evidence and single-VP regression. No
implicit guest-specific selection, HAL replacement or claimed speedup
without measurement. Use affected Windows delivery and RunOS integration.
