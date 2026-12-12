# T594 S71 - CPU work before PC DOS after S69

[Intervals, controls and scratch code](t594-s71-dispatch.json).
Baseline baf30a6aa. The S68 harness replaces CPU instructions and Machine
memory with x64 Release objects without profile feedback. Run profile.py
from the repository root with the scripts in the task scratch directory,
then report.py. For the second probe use confirm.py through the link step
and verify.py with the explicit diagnostic executable, then archive.py.
The first confirm.py observer selected the released binary because its
filename substitution changed the observer search string too. Exclude
that launch from counts. The two observers overlapped on one affinity
mask, so do not compare host times. The control's hash differs from the
diagnostic hash. The two measured runs used isolated copies of the same
media and configuration.

## Findings

Each row counts a fixed range of CPU refresh calls. The primary byte is
the last primary dispatch in the round, 100 hex denotes no dispatch.
Write completions include asynchronous work before returning to Machine.
This distinction explains the high write count on OUT. No sample provides
exclusive time for an opcode.

| Round interval | Measured work |
| --- | --- |
| 2,621,440 to 7,602,176 | 4,892,290 AB rounds, 9,783,912 prefix visits on AB and 4,891,659 AB refills with an in-range PC different from the expected sequential PC |
| 8,388,608 to 16,252,928 | 26,553 writes to port 15EEh, 26,553 Intel SMM entries in those EE rounds, 26,553 completed state-image reads |
| 16,515,072 to 27,262,976 | 2,614,320 E4 rounds, 2,536,985 JE, 2,535,761 CMP and 2,535,078 AND rounds |
| 27,262,976 to 35,127,296 | 1,568,624 EC rounds, 1,569,070 LOOP, 1,571,363 JE and 1,571,126 AND rounds |

In the second interval 3,398,784 of 4,939,896 completed writes (68.8%)
occurred inside the SMM save loop. For restores the counter counts 128
dwords per completed 512-byte image, not external bus cycles. This is
exactly the same number of restore dwords. It does not imply SMM owns
68.8% of elapsed time. The ASMI port binding is in pc110_config.c.
The CPU saves and reads back via the ordinary physical memory path.
The firmware binding changes a 64 KiB memory view on each edge.

Through round 35,127,296 the confirmation probe counted 37,417,188
writes to the instruction byte record for which length already covered
the range and the previous bytes compared equal. Another 576,841
operations did not meet both tests. Counts include all callers of
_s_read_cs, not only execution. Equality is a measurement, not a safe
runtime predicate for bypassing reads.

## Optimization order

1. In cpu_instructions.c, ExecPrefetch initializes the instruction record
   from the available prefetch suffix. _s_read_cs copies bytes from the
   same queue and writes them back to the record. Eliminate redundant
   recording for a proven same-range hit, retaining the existing read,
   length faults and recording on a miss. Check instruction start, segment
   changes, invalidation, wrapped offsets, 286 length limit, V30 and
   preview. Never add a per-read comparison of the data to achieve this.
2. In _kma_invalidate_cache_range the large range path still visits four
   tags per set, including empty sets. Use S69 validity masks to skip
   empty sets. Preserve bus invalidation, partially overlapping lines,
   prefetch invalidation and the short range path. Measure populated
   sets before claiming a saving. Investigate the physical routing and
   cache-fill decisions per SMM dword separately. No bulk memory copy
   across device callbacks, no bypass of SMI or entry/restore ordering.
3. Reuse decoded facts only after validating fetched bytes. _kdf_skip
   advances the expected PC while ExecFinal rewinds EIP for a continuing
   REP. A range hit alone does not preserve observable refetch, faults,
   timing or self modification. Keep port reads and device advancement
   in the [S67 controller investigation](t594-s67-post.md) intact.

Use short identical guest workloads with feedback disabled, compare
state, guest ticks and bus observations before grouping production
changes. Reserve full PC110 and release qualification for the chosen
batch. No production, firmware, test or release changes in S71.

## Verification

Both instrumented runs matched all logged per-opcode counters through
68,157,440 rounds. Both reached DOS 67ceedb2 and pen 68a22286. The
excluded release launch hit the 180 s exact-image limit. Its a1363b2c
pen image had the same lower 474 rows as the instrumented reference
and a full grey top row, matching [S70](t594-s70-capture.md). Preserve
the failure. All three passed pause/resume/exit and original hash checks.
No x86, direct desktop, PGO comparison or repository-wide run.
