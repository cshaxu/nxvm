# M0 T4 PC Board

[Proposal](M0-T4-pc-board-proposal.md)

| Stage | Result |
| --- | --- |
| S1 | Accepted 4c2430f09 |
| S2 | Accepted dd307ee63 |
| S3 | Accepted ff39e291f |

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

## S3 and task acceptance

A traced HOST_SERVICE DMA grant and channel 4 cascade. B programmed the
primary 8237 through actual guest I/O, source channel 0 to destination 1.
Clear destination 0520 and status 0522 on each boot. C verified count,
bounded status polling and TC bit extraction. Main added process accounting,
qualified the console and published stripped AMD64 WHP 0.0.0004 SHA-256
b9d13358b7498abd50c9829c827ce844984c519ff348fe0a2af60c04f2fbab52.

Scoped Large passed the console script directly and 12 remaining CTest
cases once. Released a/m/p/r/b/r/a/m/q path produced DMA=6655 TC=1,
A20=A55A, IRQ1=2, IRQ12=3, 1E9E, 080500 and CMOS 0700 on both boots.
Reset paused partway through DMA at 0349 with destination and TC zero.
This validates ordered transfer and terminal count, not cycle accuracy.

### Exclusive deployment measurements

After Running, wait 3 s, send p, wait 300 ms after Paused, send r,
wait 300 ms after Running and send q. Node monotonic request-to-line
latencies include pipe and scheduler costs. Times and host process CPU
at first pause are printed by the uninstrumented executable. One warmup
and three serial samples. No other builds or tests scheduled.

| Sample | Guest s | Active host s | CPU % of one | Pause ms | Resume ms | Stop ms |
| --- | --- | --- | --- | --- | --- | --- |
| Warm | 3.074 | 3.087 | 16.2 | 32.96 | 15.91 | 0.48 |
| 1 | 3.051 | 3.062 | 14.8 | 15.79 | 15.92 | 16.00 |
| 2 | 3.033 | 3.045 | 16.4 | 15.98 | 16.18 | 16.07 |
| 3 | 3.050 | 3.061 | 11.2 | 15.90 | 15.86 | 15.98 |

### Seven gates

1. Handle external input, binding, failed wake and lifetime boundaries.
2. Emulator serializes input. Board owns devices and Core owns elapsed ticks.
3. Reuse public mapper, DMA and timer owners. Synthetic beats moved to tests.
4. Production delta +389/-104 since 764f205ed. Session command selection
   retains the most branching. Split monitoring from commands for POST.
5. Guest assembly has annotated offsets. Trace names identify each IRQ,
   memory marker, CPU unit and guest-time basis.
6. Median idle CPU 14.8%, 11–12 ms drift at first pause. PIT1 refresh
   is a suspect, not an attributed cost. Keep [follow-up](../states/TODO.md).
7. Product scenario covers Board integration. Link tests and neutral
   lifecycle cases remain separate. P57 unchanged.

S3 and T4 accepted at ff39e291f. Diskless AT timer, DMA, keyboard and mouse verified. Firmware qualification next.
