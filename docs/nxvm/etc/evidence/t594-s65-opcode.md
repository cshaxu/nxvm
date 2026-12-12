# T594 S65 - Initial opcode delivery

[Source selection](t594-s64-fetch.md) and [release records](t594-s65-opcode.json).

The CPU source in 04eda887f matches the SHA-256 of the uninstrumented
S64 candidate. ExecIns reuses the delivered byte on the initial primary
iteration only when prefetch is valid, length is nonzero, EIP is unchanged
and V30 addressing needs no truncation. The existing local tracks prefix
continuation. No new persistent state or interface. The original reader
still owns subsequent bytes and all ineligible cases. Memory and timing
callbacks, faults, NEC emulation and breakpoint order are unchanged.
Production +8/-2, manifest +1/-1.

Before feedback, the fixed workload showed 4.92% less x64 process CPU
time and 0.40% more x86 time on average. S64 found zero byte or exception
mismatches on 13,941,945 eligible visits per width. This removes duplicate
decoder bookkeeping, with no claim of fewer guest bus accesses.

## Qualification

The three focused CTest cases passed per width with feedback disabled.
Trained both Release trees. The first x64 feedback configure failed when
the temporary driver passed a relative profile path resolved twice.
Reconfiguring with the absolute directory succeeded using the trained
data. Both attempts are in the record. Published all sixteen binaries
from cached Ninja graphs and checked PE width, product and version bytes
and deployed hashes. Each strict matrix retained all 497 rows.

| Release | Unit | Integration | Skipped |
| --- | ---: | ---: | ---: |
| x64 | 718 | 48 | 0 |
| x86 | 717 | 48 | 0 |

## MyPC110 release observation

The S64 observer sampled the native client every ~300 ms on a private
desktop with child affinity mask 4, isolated copies and unchanged inputs.
Both releases reached 640x475 CRC 68a22286 and passed pause, resume and exit.
Times in seconds from start, one observation per width.

| Release | Starting PC DOS | Pen prompt | Process CPU to prompt |
| --- | ---: | ---: | ---: |
| x64 | 24.335 | 47.902 | 41.000 |
| x86 | 29.113 | 53.681 | 50.953 |

Compared with [S63](t594-s63-boot.md) pinned S62 x64, elapsed time rose
4.624 s while process CPU fell 0.875 s and process cycles fell from
83.58 to 81.67 billion. Elapsed minus process CPU grew from 1.403 to
6.902 s. Process CPU includes several threads, so this difference cannot
identify a wait or its cause. The earlier x86 observation was unpinned.
No stable release acceleration established. No manual RDP or calibration
input in this check.
