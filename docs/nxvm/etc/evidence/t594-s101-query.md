# T594 S101 - Cold versus warm DOS disk-space work

[Fixed histograms and hashes](t594-s101-query.json). Source 1e7bd2c50.
Use the [S100 controlled disk and SPACE.COM](t594-s100-dos.md) unchanged,
including both consecutive DOS queries and a subsequent DIR. Recompiled
private copies of CPU, instructions, Machine, scheduler, memory and HDC
without profile use. The published products were not altered.

Check CD 21 at file offset 33 before launch. The assembled offset
corrected a draft estimate before running either guest. At executor entry
match IP 0121h, AH 36h and DL 3. Stop before IP 0123h on return to the
same CS. Both calls return 1 sector per cluster, 29,962 free clusters,
512 bytes per sector and 31,906 total clusters. The 15,340,544 free bytes
agree with the directory observation. Both widths completed both calls,
DIR and CAP pause. Data is aggregate only.

| Metric | Cold x64 | Cold x86 | Warm x64 | Warm x86 |
| --- | ---: | ---: | ---: | ---: |
| CPU refreshes with nonzero timing | 3126485 | 3126485 | 2145 | 2145 |
| Guest ticks | 13343416 | 13343416 | 11823 | 11823 |
| Read callbacks | 123 | 123 | 1 | 1 |
| Scheduler slices | 3261964 | 3261864 | 2283 | 2278 |
| Shortened slices | 135479 | 135379 | 138 | 133 |
| CPU interval share | 58.6% | 57.6% | 61.6% | 65.1% |

The cold query reads LBAs 65 through 188 except 69, once each. The warm
query reads 64. These lie within the first FAT, sectors 64 through 190.
Instruction timing alone accounts for elapsed guest ticks, with no added
event or external wait ticks. This does not exclude polling instructions,
host I/O or device processing. Do not subtract these counts as host time.
Absolute entry ticks, scheduler phase and some histogram bins differ by
width. No claim of matching every instruction.

Among positions seen at least 1000 times, ED800h through EDFFFh account
for at least 2,762,063 refreshes on either width. Several positions run
about 31,908 times, consistent with a per-cluster loop. First bytes
70h through 7Fh account for 532,289 / 532,287 refreshes and segment
overrides for 404,521 / 404,520. Prefix counts are not the underlying
instruction histogram. Select generic sequential opcode and operand
fetch for short branches and prefixed instructions as the next study.
Preserve per-byte fault, fetch and prefetch boundaries. Do not skip
guest scans, retime the machine or modify the DOS disk.

## Receipt schema

Calls list ordinal, CS, AX, BX, CX and DX. Counts list start and end
guest ticks, all refreshes, nonzero-timed refreshes, host TSC deltas
inside refresh through timing capture and between calls, CPU, event
and external guest ticks, sector reads, HDC advances and service helper
calls, scheduler slices, shortened slices and their total source ticks.
Last three slots unused. O is instruction record first byte, P linear
position with at least 1000 hits, S read LBA, all decimal keys.
Fenced TSC intervals exclude post-refresh histogram updates but include
probe and scheduling noise. They guide attribution only. No raw traces,
physical desktop, new production or release throughput claim.
