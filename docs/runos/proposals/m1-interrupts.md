# Interrupts and timers

Single x86 VP. Preserve the cascaded PIC path for DOS and Standard PC.
Use [performance rules](../design/PERFORMANCE.md#challenge-scorecard)
and the [roadmap](../design/ROADMAP.md). No ACPI takeover, SMP, XP
or new product. Never expose a controller solely via CPUID or firmware.
Keep hardware execution inside Core. Public consumers select capabilities
and link either implementation. Only introduce a shared mechanism for
a demonstrated caller. Verify frozen pins at every shared delivery.

1. Inventory PIC routing, previous costs and WHP capability, reset and
   idle constraints. Select one path on evidence.
2. Qualify local controller identity, masking, priority, EOI, timer,
   wake and reset with real guest code.
3. Route I/O lines with redirection, edge and level state, masked
   updates, EOI, legacy handoff and no duplicate acknowledgement.
4. Validate combined interrupt order, NMI, deadlines, idle and busy
   costs, controls, drift, repeated reset and shipping legacy guests.
   Hand firmware discovery to ACPI and actual OS takeover to XP.

Per stage admit, implement by owner, test affected consumers, review
evidence and deliver. Missing required delivery, stale routing after
reset, lost or duplicate events and unsupported claims block closure.
