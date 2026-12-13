# T594 S104 - Sequential immediate consumption

[Reproduction, selected patch and counts](t594-s104-advance.json).
Base 7d0b08c21. Private builds used the current Release CPU compilation
command without profile flags. Link the instruction object before the
CPU and FPU archives, with the archived fixture, first without LTO and
then with -flto=auto. No product or owner media changed.

## Selection

Select E (+51/-68) for production qualification. Replace the adjacent
opcode advance and immediate decode in 33 direct byte sites and the Jcc
generator. The shared helper only consumes a byte immediately after an
unprefixed opcode. Other widths keep the existing two steps.

ExecPrefetch copies a valid suffix at instruction entry, bounded by page
and segment. The current IP must equal entry IP. A recorded suffix must
include both bytes and still end at the original prefetch end. A crossing
read extending that record fails the test. No transfer occurs between
the two advances on a hit. Both bytes fit all instruction-length limits.
Profiles that mask IP after advance require IP below FFFFh. Protected
architecture profiles advance full EIP. Advancing by two writes the same
final expected position once. An immediate assignment zero-extends to cimm.
Other cases keep opcode advance before the existing read, preserving
the intermediate IP on bus activity and exceptions. No new data field,
clock, table, product branch or in-memory switch.

## Tests

A baseline, B guard EIP below FFFFh on all profiles, C low IP not FFFFh,
D shared helper retaining both advances, E profile-specific wrap rule.
C does not exclude a noncanonical wide legacy EIP. Do not use it.
F is an instrumented E with a private runtime toggle guarding the
combined operation. The same executable takes argument A for original
steps or B for combined admission. This toggle is absent from E.

Boundary fixture, 20240 rows per run, all eight explicit profiles.
Includes end of page and segment, retained or invalidated suffix,
modified backing memory, second read failure injection, prefix length
and port paths. Compare the recorded results and the bus callback's
IP, expected position and immediate. The signature matches A on both
widths for B/C/D without LTO and B/E with LTO. It is a comparison of
observed fields, not a proof of every possible fault. No raw guest trace.

Each loop ran 500000 refreshes with timing capture on AM386SXLV. Fixed
state and ticks matched across all groups. Records contain medians of
thread cycles, percent changes and raw sample digests in fixture order.
ABBA twice per separate build and three times within F. The first three
loops are taken JNZ, alternating JZ/JNZ and ADD/CMP/JNZ. The rest include
segment override, NOP/JMP, register-only indirect branch, prefixed JNZ
and memory with indirect branch.

| Comparison | x64 sum of medians | x86 sum of medians |
| --- | ---: | ---: |
| B no LTO | -15.72% | -0.39% |
| C no LTO | -15.92% | +10.91% |
| D no LTO | -4.11% | -0.56% |
| B LTO | -12.26% | +0.40% |
| E LTO | -1.79% | +0.07% |
| F same image | -0.06% | -4.06% |

C's x86 regression includes a 15.43% increase on register-only indirect
branches that never execute the helper. The x86 primary dispatcher moved
from 455F00h to 455FA0h and refresh from 45A0B0h to 45A210h. Separate
builds change placement and compiler decisions. They do not isolate
instruction latency. The precise microarchitectural cause is unproven.
E's register control was +9.49% on x86. It also regressed 7.23% in F
without code relocation or use of the new path. Treat that as unresolved
run variation. Within F the first three loops used 1.94/2.04/3.92 percent
fewer cycles on x64 and 7.46/7.23/10.80 percent fewer on x86. Other loops
had mixed signs. Select for less work and smaller source. No general
speedup or deployed latency claim. Follow with integrated verification.
