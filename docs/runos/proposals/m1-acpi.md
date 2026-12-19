# ACPI and power

Keep the shipping PIC profile available. Do not advertise unimplemented
hardware, sleep states or OS support. Do not alter pinned ROMs.

1. Establish table transport on the shipping SeaBIOS, inventory resources
   and validate guest discovery independently of OS setup.
2. Implement fixed power registers, PM timer and SCI with reset,
   wake and shutdown ownership. Test device transitions and time.
3. Deliver coherent AML and tables with APIC routing, reset and
   handoff. Check all pointers, checksums and implemented resources.
4. Exercise firmware, timer, SCI, wake, S5 and reset from real guest
   code. Verify legacy guests and hand OS takeover to XP.

Use [M1](../design/ROADMAP.md) and [scorecard](../design/PERFORMANCE.md).
Require scoped Windows releases, original checkpoints and failure
evidence. Missing hardware behavior blocks the corresponding claim.
