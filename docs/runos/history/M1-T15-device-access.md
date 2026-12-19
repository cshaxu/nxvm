# M1 T15 short access and device I/O

## S1 acceptance

P1 b4950bf47. R5. Verified five local bundles against the [recorded
hashes](../etc/m1-vga-access.md#refresh-wiring-and-evidence-inventory).
For joint-research.zip used the original report.cjs byte interval
(190000,740000), zero-based rows [4508,11148) and address, length,
64-bit write accumulator as strings. Against c1, c0/c3/c15 and
s1/s3/s7/s15/s71 match those 6640 records. c7 still fails 200.
No reordered result counts toward equivalence.

First differing record 10828 at 688709, ten bytes, accumulator
4263163191743461347 versus 7553647162128087443. The jump in total
observed bytes from the preceding record is 109 vs 2045. All 716
remaining c7 rows from 10826 through 11541 match c1 80 rows later.
This is consistent with different drawing progress, not proof of cause.
combo21.c logs only closed contiguous writes of at least four bytes.
It cannot identify the first differing single read, register or latch.
Do not relabel this failed stream or admit c7 without a per-operation
trace and deterministic replay.

The archived single helper tests only low address bits, segment
base/limit/presence and selected VP flags. Equal page offsets cannot
prove a mapping. Current store.c independently proves executable code,
writable destination and readable source, A/D and translated page entries,
flat segments and revision. Keep those checks, fresh data, page stops
and the T13 miss filter. No lease across VP re-entry. Other short forms
and all byte loads stay on the SDK before effects.

Private Windows WHP executor fixture under build/t15s1 used 32-bit
paging, virtual 7000h to device 2000h, 256 successive MOV DL,[EBX]
and MOV [EBX],DL pairs with a changing device value. All 512 ordered
transfers matched individually. HLT, EDX CAFEBE1Eh, CF and ZF matched.
This is a deterministic reference for this form only.

c3 and s3 each served 13278 short stores. Explicit translations fell
37288 to 22457 and 36221 to 22728. Window wall 3.779 to 3.364 s but
2.671 to 2.872 s in the second set. c7 served 15822 reads and as
many writes, s7 13838 each. No reliable end-to-end benefit justifies
adding the missing guards and dispatch. Keep the original exclusion.
No production input changed. Use [T14 release](M1-T14-timing.md#s5-acceptance)
c3fac1388. Diagnostic executable retired, keep source for S2.

## S2 acceptance

P1 6711537a4. R6. [Inventory](../etc/m1-vga-access.md) distinguishes
4641747 earlier unprefixed STOSB from the installed logo's 1164941
memory returns with no leading AA/F3. DOS exercised REP 64000 and
mode-1 latches. The Setup sample includes 17981 memory returns but no
corresponding opcode breakdown. No extrapolation between workloads.

Real WHP paged executor. The initial diagnostic incorrectly required
one return per operand. REP 3 completed all three in one transfer.
Retain rep.log. Count and check every callback, independently of exits.
replay.log covers STOS widths 1/2/4, both directions and counts
0/1/3/768 plus 9 with the third operation refused, across two aliases
of the same device. All 30 cases checked addresses, width and byte
order. Successful completion checked count, DI and carry. A refused
callback after two effects returned the device error and poisoned
re-entry. No replay. Each successful nonempty REP took one transfer.

A separate five-byte STOSB crossed from 7FFEh into an absent page.
The first transfer issued two writes. The guest page-fault handler
recorded count 3 and index high byte 80h, installed the next mapping
and returned via IRET. Exactly three more writes then HLT. Overlapping
REP MOVSB from 7000h to 7001h propagated the initial byte through 768
positions with 1536 ordered callbacks, correct SI/DI and dirty PTE.

Keep SDK restart and device routing. No exit count saving available
within the single observed transfer. Raw staging is not equivalent for
observable VGA state. Preserve existing port completion tests for S3.
No production or ABI changes, same T14 deployed preview. Removed local
executables, keep build/t15s2 fixture sources and logs through S4.

## S3 acceptance

P1 2480f7b8e. R9. Ran a private protected-mode paged WHP fixture.
Indexed 0F02h word OUT to 3C4h, routed byte store, IN/OUT at 3C5h,
word IN at 3C4h, another routed store, dword IN/OUT at 1F0h. Each
accepted port operation completed exactly once before the next effect,
with its own width, direction and port. Verified stored values
12340FAAh, 1234BBCCh and 56789ABCh, carry, and HLT. Second execution
refused final OUT. Six submissions, five completions, terminal error
and no replay. Retain mix.c under build/t15s3 through S4. Existing
REP INS/OUTS contract checks remain separate.

[Joint probe](../etc/m1-vga-access.md#joint-port-and-memory-opportunities).
In the installed phase, 53256 of 57512 inspected successors reached
a return. Zero eligible immediate byte memory or recognized DX
transfers. Other 4256 unresolved. In the synthetic barrier case both
separate and joint grants saw 32+16 exits. c15 handled 27412 scalar
writes but saved only 8 ms in its port interval vs c1, s15 saved
22 ms vs s1. Overall windows changed from 3.779 to 3.731
and 2.671 to 3.128 s respectively. No consistent benefit.

whp_port needs a current I/O descriptor. whp_complete uses its exact
port, size and direction. A preceding MMIO exit supplies none of these.
Do not borrow stale completion state or execute through RET. Retain
SDK and T14 preview without a new runtime branch, ABI or release input.
Removed diagnostic executable.

## S4 acceptance

P1 748dbeeea. R10 and R11. In the non-frozen VGA planar path,
check the write mask before deriving a source and logical operation
in a private trial. Same T13 vectors and independent merge oracle.
Both paths passed 131072 cases and eight latch copies. Verified all
four planes and unchanged read latches, dirty generation and 38400
positions per case. QPC µs for one pass per form, not release timing.

| Mode / mask | Routed byte | Early mask | Bulk | Early mask bulk |
| --- | ---: | ---: | ---: | ---: |
| 0 one plane / FF | 1194.3 | 1186.9 | 761.8 | 621.0 |
| 0 one plane / 55 | 1168.8 | 1163.3 | 780.2 | 658.2 |
| 2 all planes / FF | 1299.7 | 1533.5 | 874.8 | 1057.1 |
| 2 all planes / 55 | 1333.5 | 1546.3 | 906.0 | 1100.2 |

Reject. The byte difference scales to about 0.21 ms for the historical
1096419 candidate writes even if all saw the same difference. This is
a scale estimate, not measured boot savings. Four-plane work worsened.
A bulk call is not a replacement for the observed individual callbacks.
No plane layout change, duplicate dispatch or plug-in branch.

S1–4 changed evidence only. Seven gates reviewed. No production guards
or layers added. WHP owns transfer and completion, VGA owns latches
and dirty state. Keep the T13 proof boundary and match src/test scope.
No implementation to ablate in T15. Verified zero diff since c3fac1388
in src/test/assets/cmake/tools and the exact deployed preview hash
from [T14](M1-T14-timing.md#s5-acceptance). Reuse that release, historical
and guest checks and [T13](M1-T13-vga.md#s6-acceptance) Setup evidence
at its original pin. T16 owns joint checks at final pin, including
retained-frame transition, scrolling, Setup and desktop. Original c7
failure remains an exclusion. No new throughput or compatibility claim.
Retain local sources and text evidence in build/t15s1 through t15s4
through M1 review, temporary executables removed.
