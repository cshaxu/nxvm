# M0 T4 PC Board

[Proposal](../proposals/m0-pc-board.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4c2430f09 |
| S2 | Accepted dd307ee63 |
| S3 | Active |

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

## S2

A wired 61h without RAM parity monitoring and public KVM keyboard and
relative mouse conversion. B added actual A20 alias probes and IRQ1/12
handlers. Main wired input through Emulator and added measured timing on
pause and stop. Active host seconds exclude pause. Guest seconds reflect
Machine time since reset. IRQ rates count actual guest deliveries.
No retirement guarantee is available for HOST_SERVICE, so no IPS estimate.

Scoped Large x64 Release passed 13/13. Deployed AMD64 WHP 0.0.0004
SHA-256 c26b54c79deb5e2d3f6bc68e9134aa0740acbb188cf5e7fed1cea888ff5cbf22.
Before and after reboot a/m produced keyboard 1E9E (two IRQ1), mouse
080500 (three IRQ12), A20 A55A and CMOS 0700. Guest/host seconds
3.290/3.302 and 4.367/4.368. Reset can pause inside startup before HLT.
Review found PIT1 refresh edges may increase idle CPU. Measure during S3.
Frozen trees unchanged.
