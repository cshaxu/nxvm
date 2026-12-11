# M5 T594 - Shared x86 execution architecture and latency

S34 is accepted and closed after pushed delivery `8fb6f808d`. T594 remains open;
there is no active S packet.

[Proposal](../proposals/m5-x86-execution-latency.md) |
[S34 delivery](../etc/evidence/t594-s34-instruction-reuse.md) |
[History](../history/M5-T594-x86-execution-latency.md)

Five S33 instruction designs are integrated in X86 Core. Both architectures
pass 134 focused CPU tests, the matched no-PGO workload, and full qualification
of 716 unit plus 48 integration tests without skips. All sixteen EXEs are
published and verified; PC version remains 0.5.0594, MyNES 0.0.0044 and MyRaidenII
0.0.0007. Shared implementation is `fc7c24ff5`; target-specific artifact commits
and exact receipts are linked by the delivery evidence.

Production changes +48/-109 without new public interfaces, helpers or state.
No general throughput percentage or new MyOB300 Windows desktop improvement is
claimed. The opcode research dispositions are implemented, retained or rejected;
there is no unowned candidate from S33. Further performance work requires the
next bounded S packet against this integrated baseline. Owned S34 scratch has
been removed, persistent caches and user media/configuration remain intact.
