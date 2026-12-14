# T594 S155 - ModR/M decoder selection

[Receipts](t594-s155-modrm.json). Against 29c5b5a62, select C for
production qualification. No change to published code in this investigation.

## Selection

A repeats base, segment and GPR selection across displacement cases.
B shares those decisions but keeps a generic variable-width copy and
destination tracking. C uses an eight-entry 16-bit base table and
fixed-width copies to cr and crm. Neither is an architectural register.
The actual write path still records 486 dependencies. The byte table
selects AH through BH separately. All GPR offsets are within the first
32 bytes. For SIB the index is sampled before fetching displacement and
the base afterwards. A missing base keeps DS or its override. The BP,
EBP and ESP defaults use SS. MOV CR can still ignore mod bits.

C is +114/-585, net -471 lines. The decoder section in the private x64
object shrinks from 4464 to 2176 bytes. Constant-time selection remains
constant time. No new mutable state, instruction cache or public API.

## Checks

Compile the CPU instruction translation unit using the recorded release
flags without profile use or LTO, link the recorded CPU fixture probe
against existing x64 support archives. Replace the function through the
start of the next _kdf_modrm with selectedReplacement, LF terminated.
Across 8086, 8088, 186, 286, 386, 486SX, V30 and Am386SXLV the
per-profile rolling digests agree for 70,144 cases (1,392 fault or stop
observations included). All 256 ModR/M and SIB bytes are exercised,
not every Cartesian product. Of 80 additional injection attempts, 71
triggered the failing bus callback. The failure digest is cumulative.
The eight existing CPU tests in the receipts passed with C and assertions.
An initial dual-image check compared blank lines introduced by Windows
text translation. Rechecking raw process output resolved the harness error.

## Cost and limits

Observations are profile, workload, guest ticks, final EDX. Each cycles row
is one arm in order, using QueryThreadCycleTime. Modes 0/1/2 are register,
16-bit memory and 32-bit SIB. Compare medians of the eleven-case sums.
All matched ticks and EDX within each experiment and returned to IP zero.

- B separate images showed 486 losses up to about 26 percent. Relocating
  only the decoder section reduced those losses to 0.5 to 9.7 percent.
  In one binary with a test-only selector all three reversed direction.
- C separate images (ACCA twice) reduced aggregate cycles 2.35 percent
  but 486 SIB increased 12.86 percent. Holding the surrounding executable
  fixed and interleaving ACCA four times per case reduced aggregate cycles
  6.23 percent and 486 SIB 12.82 percent. Am386SXLV SIB rose 1.58 percent.
  This control uses two non-inlined decoder bodies with the same caller,
  short batches and identical initialization. It changes code generation.

The sign depends on placement and measurement conditions. These observations
do not isolate a hardware cause or promise a boot speedup. Retain the
simpler implementation for the six standard-speed x64 release pairs,
watching PC110 in particular. Require both widths to compile and pass
unit tests. No x86 performance or integration comparisons.
