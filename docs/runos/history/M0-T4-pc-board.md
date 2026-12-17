# M0 T4 PC Board

[Proposal](../proposals/m0-pc-board.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4c2430f09 |
| S2 | Active |

## S1

A provided the public AT plan, B the real-mode monitor and C checked
deadline and reset semantics. Main integrated both, moved the synthetic
clock into its test and used the next Machine deadline, returning to
the VP between overdue edges. Board owns attachment lifetime. Use its
reset policy (A20 initially masked over the second MiB) and verify the
guest enable path in S2. This differs from T3's neutral Machine.
Port 61 and DMA arbitration still need qualification.

Scoped Large x64 Release passed 13/13. Stripped AMD64 0.0.0004 imports
WinHvPlatform and WinHvEmulation. SHA-256
a33d19e8380eb7c8c17160fd93ca8f9386f35cc5c718edabd5c0a90d15cec68c.
The deployed console p/r/b/r/q reported IRQ0/IRQ8 257/5 at 2580473055 ns,
0/0 at 10378132 after reset, then 389/8 at 3890562703. CMOS 0700.
The reset sample addresses the review concern about stale counters.
P57 unchanged. No FDC or HDC configured.
