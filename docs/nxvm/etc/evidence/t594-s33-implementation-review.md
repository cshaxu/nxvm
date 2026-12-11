# T594 S33 - Selected implementation review

Status: research designs screened; production unchanged. S33 remains active
until the complete audit disposition and evidence cleanup are reviewed.

| Design | Production diff estimate | Existing regression owners | Non-negotiable boundary |
| --- | --- | --- | --- |
| Scalar PUSH validation | +6/-1 | Stack, paging, execution faults, protected transfers and V30 stack | Keep whole-frame preflight; underflow checks before logical write, SP after success. |
| Narrow IDIV host arithmetic | +4/-4 | Integer multiply/divide, V30 divide, execution faults | Only byte/word forms; preserve overflow/zero checks and dword arithmetic. |
| Nine identical branches | +18/-90 | Direct flags, prefixes, V30 decimal and conditional repeat | Keep distinct profile semantics outside identical arms; generated code is not identical. |
| BA single decode | +7/-14 | Bit tests, LOCK, prefetch, paging and faults | Preserve operand/RMW width; remove duplicate cold fetch service without fake compensation. |
| 486 permission window | +14/-0 | Port I/O, port strings, paging and faults | Read documented two-byte window before device I/O; retain 386 behavior and existing fault owner. |

Total isolated production estimates: **+49/-109, net -60**, all in
`src/x86-core/cpu/cpu_instructions.c`. Public interfaces, persistent states,
threads and helper count need no increase. The source manifest must follow.
Final actual diff can differ after local style review and combined qualification.

Use existing tests rather than committing the scratch probes wholesale. Durable
additions should target only the uncovered cold BA fetch and permission trailing-
byte/page-split contracts; existing arithmetic and stack tests already exercise
their functional boundaries. No new benchmark framework or per-opcode test tree.

Validation order: apply the reviewed designs together; compile both widths;
run the named CPU tests and timing consumers; compare fixed guest work without
PGO, including final state and ticks with the documented BA/permission changes
explicitly distinguished from regressions. Use structural/source improvement as
its own admission evidence. Do not discard useful cleanup merely because DIR
is unchanged, or claim a speedup from a subsecond permission probe. Then follow
the active publication rules for affected consumers and sixteen EXEs; assess
user-facing PGO artifacts separately from source performance evidence.

Rejected/superseded: first bitmap byte reuse lacks the 486 trailing-byte rule;
blanket removal of entry checkpoints breaks exception/debug/timing ownership;
replacing all stack preflight callers or combining observable port lanes is not
part of this design. Existing parity, shifts, register offsets, TLB/prefetch and
prior descriptor/BSF-BSR reuse are retained, not counted again as new work.

This file defines the bounded receiving plan, not a new task admission or a
claim that the full opcode ISA has been dynamically certified.
