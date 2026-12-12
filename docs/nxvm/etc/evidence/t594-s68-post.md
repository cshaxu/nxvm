# T594 S68 - MyPC110 before Starting PC DOS

[Probe sources, counts and observer receipts](t594-s68-post.json).
Baseline 27da05f22. Built private x64 Release objects for cpu_instructions.c
and memory.c without profile feedback and linked ahead of the cached
archives. Reused the [S67 harness](t594-s67-post.json) and the [S66 private
desktop observer](t594-s66-worker.json) with mask 4 on the child. For the
second probe replace the first script from the obj=build(src,s) line
through EOF with second_probe_delta[1]. Archive each observation before
the next run as the observer writes times.json in both cases.

| Instrumentation | First DOS s | Pen s | Exit and unchanged inputs |
| --- | ---: | ---: | --- |
| Execution and bus counts | 23.523 | 42.508 | Pass |
| Also count empty cache sets | 23.500 | 42.153 | Pass |

Both reached 640x475 CRC 68a22286 and passed pause, resume and exit.
The dominant thread used 40.922 and 40.938 CPU seconds through the pen
prompt. Observer wall time begins with start. The guest probes record
process clock milliseconds from a different origin. Instrumentation
and screen sampling affect time. These are workload observations.

## Work distribution

Each checkpoint spans 262,144 CPU refresh calls, including repeat
continuations. All shared operation counters matched through round
68,681,728. The following fixed intervals end within firmware polling
before DOS, independent of observer scheduling. Times are differences
of process clock readings in the second run. The first 10 intervals
are excluded from the differences to avoid launch time.

| Checkpoints | Elapsed ms | Work inside interval |
| --- | ---: | --- |
| 10 to 29 | 5,476 | 4,891,953 dword stores and 4,908,480 prefetch refills |
| 32 to 62 | 6,616 | 4,939,896 bus write completions and 19,774,505 cache lookups, zero STOS |
| 63 to 104 | 5,208 | 2,534,912 reads of port 61h |
| 104 to 134 | 3,015 | 1,568,447 reads of port 3F4h |

Intervals include other operations. PC totals only accumulate addresses
below 1 MiB with at least 4,096 visits per interval. F603E accounted for
at least 4,980,736 visits. No attribution of the second interval to a
particular opcode without finer evidence.

## Decision

By round 35,127,296 there were 50,736,658 lookups, 192,990,679 way
tests and 41,955,515 empty-set lookups. Empty sets alone accounted for
167,822,060 tests. By round 68,157,440 only 193 more empty lookups had
occurred. The opportunity is concentrated before DOS.

1. In x86-core CPU replace the four scattered valid fields per set by
   one authoritative four-bit mask. Return a miss immediately on zero.
   Use the same bits for TR4, replacement, reset, fills, failed writes,
   snoops and test-register access. Preserve invalid tags/data, LRU, preview
   ownership and hit order. With 128 sets and four naturally aligned
   24-byte lines per set, moving validity into 128 bytes saves an
   estimated 1,920 bytes per context. Check actual layout on both widths.
2. In _kma_write_bus avoid the completion lookup for unbuffered writes.
   cpu_bus.c returns before consuming cache_hit in this case. All
   5,486,288 such lookups were also empty. Do not count them twice.
   Retain post-callback lookup for buffered writes and the original
   lookup for cache data updates. CD alone cannot prove no valid lines.
3. Preserve real fetch, I/O, interrupts, timing and device progress.
   [Controller evidence](t594-s67-post.md) rules out simply suppressing
   errors. Use the existing cache tests and matched dual-width workloads
   before a production decision. No speed percentage inferred from counts.

This research step changed no product, release, public contract or media.
No x86 run, production qualification or interactive RDP test in S68.
