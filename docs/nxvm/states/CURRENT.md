# M5 T594 - Shared x86 execution architecture and latency

S40 is accepted and closed under the owner's standing automatic acceptance.
Delivery `6d452c5a9` is pushed; Shared implementation is `142debaad`.
T594 remains open, with no active S packet between accepted subtasks.

[Proposal](../proposals/m5-x86-execution-latency.md) |
[S40 evidence](../etc/evidence/t594-s40-prepared-tlb-way.md)

Both widths pass 716 unit and 48 integration tests; all sixteen products are
published and verified, owner inputs are unchanged, and owned scratch is removed.
The next bounded research admission should address remaining generic Windows
execution cost, particularly non-paged memory/execution work. No mouse multiplier
change or measured Windows speedup is attributed to S40's paging-path reduction.
