# T594 S172 input and first DIR

[Raw observations](t594-s172-input.json) extend [P1](t594-s172-pairs.md).
Rechecked each tested x64 executable against its P1 hash. Unchanged
production code and timing. Each diagnostic used an isolated desktop,
Standard confirmed before start, the P1 warm-up and alternating order
and the same exclusion of pair zero. All times in milliseconds.

## AT Console

Kept the P1 monitor, A prompt, 1100 ms wait, pause, resume, Y and exit.
For the X test send twelve single key down/up pairs, waiting for each
longer echo. Sleep 100 + 7 times the zero-based index in ms before each
subsequent key. Use QPC and a high-resolution one-shot timer due after
1 ms between reads. Each key triple gives time from send start to send
return, last negative observation end and first positive observation
end. These are external Console observations. A read is not atomic
with its timestamp. Keep complete per-boot traces. Repeated keys within
one boot are correlated. One published pair two attempt had extra text
before the probe's first key. Retain the failed local log, exclude that
attempt and rerun the pair in the same order.

| Link | First positive X per boot | Median of 36 | Median read interval |
| --- | --- | ---: | ---: |
| Plain Soft | 14.578, 12.195, 6.661 | 12.364 | 1.506 |
| Plain WHP | 17.252, 16.727, 16.939 | 18.090 | 1.472 |
| Published Soft | 13.643, 17.352, 8.904 | 10.079 | 1.512 |
| Published WHP | 48.453, 31.709, 49.123 | 19.298 | 1.763 |

Published send medians were 0.312 and 0.295. Every published first
WHP echo was later than its paired Soft echo. The original 20 ms sleep
and coarse timestamp obscure the size of the difference. A delay
persists with finer sampling. Console writes alone cannot account for
the observed median gap. Separate input dispatch, guest service and
presentation before assigning cause. Keep the regression open.

## MyOB300 DOS

Recreated the disposable [S100 fixture](t594-s100-dos.md) using the
current FAT16 constants. The copied AUTOEXEC stops before Windows
and prints OB300-DOS-TIMING. Verified the original card, original disk
and derived DOS image against the S100 hashes. Keep 2048 KiB, fresh
process, no CMOS seed, Console controls, read-only disk and inherited
affinity mask 4 per [S105](t594-s105-advance.md). Press F1 at the
firmware prompt. Type DIR CONFIG.SYS one character at a time after
the marker and DOS prompt, requiring each echo. Key times include the
30 ms hold. Measure from Enter to the CONFIG SYS entry and 690 bytes,
then 15341056 free and a following prompt. Verify pause and normal exit.
GetTickCount64 with 10 ms polling gives coarse samples. Process cycle
deltas are host work across threads. No instruction counts inferred.

| Link | Boot median | Key median | First DIR in order | File to prompt in order |
| --- | ---: | ---: | --- | --- |
| Plain Soft | 28594 | 234 | 1859, 2610, 2672 | 1719, 2438, 2062 |
| Plain WHP | 25844 | 70.5 | 266, 203, 234 | 219, 141, 78 |
| Published Soft | 18453 | 203 | 1546, 1375, 1609 | 1343, 1250, 1531 |
| Published WHP | 23281 | 157 | 266, 203, 172 | 78, 46, 47 |

Published WHP booted more slowly in this DOS workload. It met the
one-second first DIR threshold in all three measured runs. Soft missed
in all three, including 2.41 to 2.96 billion process cycles after
the entry appeared. S100's order-reversal result remains relevant.
These observations cannot separate FAT processing from storage and
scheduler work. Do not transfer the WHP result to Soft, x86 or the
Windows desktop. The earlier plain tests overlapped a host file search
during part of the batch. Retain the timing spread and avoid attributing
cross-build differences solely to PGO.
