# T594 S33 - Host arithmetic width review

Research baseline: `b2a8a9eb0`; production remains unchanged. This record follows
the grouped F6/F7 paths into their arithmetic owners rather than treating a
shorter group dispatcher as a throughput improvement.

## IDIV: avoid unnecessary host-wide division

80386 PRM printed pages 17-61/62 specify AX divided by an 8-bit operand,
DX:AX divided by a 16-bit operand, and EDX:EAX divided by a 32-bit operand.
Division truncates toward zero; quotient overflow/divisor zero raise DE before
publishing the quotient/remainder. The manual source identity is recorded in
[the S33 receipt](t594-s33-manual-sources.json).

`_a_idiv` currently stores all three forms' operands in `lib_i64 dividend` and
`divisor`, so even the byte and word forms perform 64-bit division/remainder.
The no-PGO/no-LTO instruction object disassembly confirms this is not optimized
away: x86 has three `___divmoddi4` call sites in `_a_idiv`; x64 emits three
64-bit IDIV sites. This is a host arithmetic-width issue, not guest timing or
an instruction-set gap.

The bounded design casts the operands to `lib_i32` at the division and remainder
expressions in cases 8 and 16 only (+4/-4 lines). It keeps the current storage,
all fault guards, NEC quotient-range distinction, result publication and timing
observations. The 32-bit guest form still needs 64-bit arithmetic and is unchanged.
No new helper, table, API, host assembly or persistent state is required.

Safety argument:

- Byte form: the signed dividend is at most 16 bits and divisor at most 8 bits.
  Even -32768 / -1 fits signed 32-bit host arithmetic; the existing guest
  quotient-range check then rejects it.
- Word form: the signed dividend fits 32 bits and divisor 16 bits. The existing
  explicit minimum-32-bit / -1 guard runs before division, avoiding host signed
  overflow. Other results fit signed 32 bits before the existing 16-bit guest
  quotient-range check.
- Remainder is calculated only after the same division/range guards. Signed
  truncation and remainder sign are unchanged. Register aliases and memory
  reads are evaluated by existing callers before this owner runs.

The isolated experiment reuses the existing integer multiply/divide matrix,
V30 multiply/divide test and fault-event regression on both host architectures.
The integer matrix already includes minimum dividends, negative remainders,
overflow, mode/code/address-width variations and source-read failures. A new
parallel test framework or another exhaustive arithmetic test is unnecessary.
Results and candidate disassembly must be recorded before selecting the design.

### Screen result and receiver design

The [receipt](t594-s33-idiv-width-screen.json) records all twelve successful
regression executions (three existing tests, two arms, two architectures).
Candidate disassembly confirms the two narrow forms now use 32-bit native IDIV
on both host widths. x86 retains exactly one `___divmoddi4` call site for the
32-bit guest form; the other two are gone. x64 similarly retains only one
64-bit IDIV site. The [isolated patch](t594-s33-idiv-width-experiment.patch)
is +4/-4 and remains uninstalled.

Disposition: selected for a bounded implementation receiver after S33 research
review. Change only these four expressions in `cpu_instructions.c` and its
manifest entry. Reuse the existing integer/V30/fault matrices; verify final
state and timing observations through their production entry before release.
Do not change quotient bounds, flag policy, source access, fault handling or the
32-bit guest path. No extra test framework is needed. This selection is based
on range analysis, unchanged guards, existing regressions and generated-code
improvement, not a claimed whole-machine throughput percentage. Publication
still requires the receiver's normal Shared qualification and artifacts.

## Do not invent a second divide implementation

Unsigned `_a_div` already uses narrower host operands for the byte/word forms.
Its 32-bit guest form requires a 64-bit dividend. The x86 object uses a combined
`___udivmoddi4` call for that form, so source `/` and `%` do not by themselves
prove two software divisions. Likewise the current signed helper is combined
division/remainder. The selected lead removes unnecessary width, not an alleged
duplicate quotient/remainder operation. No manual long-division algorithm or
lookup table is proposed.
