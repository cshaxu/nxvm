# M5 T601 Windows verification throughput

[Proposal](../proposals/m5-verification-throughput.md) · [Current](../states/CURRENT.md)

## S1 admission

The owner promoted the existing verification study on 2026-12-17.
T600 closed at a73dfd127. RunOS paused independently at f25839838
after T9 S4 P1. Preserve its work, evidence and next part.
S1 P1 admits a single ordered implementation effort. The proposal records
the investment order and measurement design. No implementation, measured
improvement or change in acceptance requirements is claimed at admission.

### Reference observations

The [S22 receipts](../etc/evidence/t600-s22.json) give 390/349 s for
x64/x86 builds, 304.59/278.77 s for units, 208.36 s for default integration
and 3,013 s elapsed through media. This was a shared refresh with a
boundary timeout and a missed MyPC110 setup prompt. Account for the
31.40 s recheck and the 235 s observation limit. The 16.76 s sample
is the last changed frame, not the elapsed timeout. The previous five
lane sum excludes additional mandatory work. Establish comparable
clocks before claiming savings.

SoftPC M9 T106 S27 recorded a 20.85 s Types selftest under Kitware
4.4.1. NXVM recorded 75.56/76.31 s under WinLibs 4.3.3. The shared
registrations agree by name (80 + 23 + 12 + 10). Different host load,
scheduling and cache state prevent causal attribution. The earlier
50 matching script commands, 86 normalized candidates and 48 similar
specialized targets overlap. They are leads only. The strict matrix
also pulls 23 integration executable targets into each width. Count
actual Ninja edges and elapsed critical work before changing scheduling.

### Review

Admission affects NXVM planning and status only. No runtime, ABI,
asset, provenance, license or distribution change. Review the packet
against the prior allocation, candidate, owner request, seven gates,
measurement controls and documentation checks. Keep x87 next in
the pending product order.
