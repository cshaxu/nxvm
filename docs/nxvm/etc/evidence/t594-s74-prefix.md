# T594 S74 Primary prefix dispatch

[Probes and patches](t594-s74-prefix.json) at bdc1f86ac. No PGO in
the compared CPU objects. No tracked runtime changes in this S.

## Ownership

ExecFetchBoundary resets the record and ExecPrefetch copies the
currently available bytes from the instruction start. Up to the first
non-prefix opcode the primary decoder only advances sequentially by one
byte at a time. Use this original count, since later misses extend oplen.
Keep the 286 ten-byte rule, the existing V30 EIP limit, a valid queue and
a linear address at or above the queue start. A wrapped sixteen-bit IP
ordinarily produces a large unsigned displacement and misses. The
artificial retained queue at FFFFFFFCh with five bytes caught both
widths of the initial offset-only proposal when the linear address
wrapped below the queue. Exclude that variant.

Both corrected variants go through the normal read on a miss.
One caps available bytes before the loop. The split variant checks
the 286 and linear constraints only after a prefix. The original first
byte already passed ExecPrefetch. The real queue remains page bounded.
Neither variant caches across instruction boundaries. REP still
refetches as required, dispatches the actual prefixes, advances time
and admits interrupts. Preview and ModRM reads stay in their existing
owners. No attempt to skip the full 4,891,659 refills measured in
[S71](t594-s71-dispatch.md).

## Differential

Use match.py for the initial control then revise.py measure and
reverse.py. Run check.py and repeat.py after revision, split.py
measure then splitcheck.py and focus.py. Archive with receipt.py
then archive.py. All run from the repository root with the scripts
in the same disposable directory.

Both corrected versions matched the baseline's full fixture for
146,880 refreshes per width across eight profiles plus 108 post-change
checks. The injected limit violation was detected five times per width.
The same headers, memory callbacks, diagnostics, timing and asynchronous
entry participate in each pair. For 66 F3 AB, run 64 iterations and
three interrupted runs. At iteration 21 IRQ was acknowledged with
43 left, replacing the first opcode with NOP ended at 101h with 44
left, and transfer failure recorded a fault and stopped with 44 left.
The corrected branch reused 250 non-initial bytes over 127 rounds.
These controls overlap across versions and widths.

## Cost and decision

The nine Machine FAT12 cases per run match S72 instruction counts,
ticks and final results. Mean process CPU seconds for two executions
per build, compared within each group only.

| Variant | x64 original to candidate | x86 original to candidate |
| --- | --- | --- |
| Capped ABBA | 6.016 to 7.438 | 7.945 to 8.820 |
| Capped BAAB | 6.109 to 6.734 | 10.227 to 10.242 |
| Split ABBA | 7.734 to 7.875 | 8.297 to 8.898 |

An initial reverse harness omitted the source path variable during
receipt writing. Exclude that incomplete attempt. Builds and controls
overlapped some timings. Do not infer isolated instruction costs from
these runs. The capped version adds work before every primary loop.
Its x64 linked ExecIns retained the same entry and D8h stack reservation
but moved the first dispatch call from 14004F3B1h to 14004F534h.
Code layout and scheduling remain confounders.

Same-executable O3 fixture means in elapsed milliseconds, 524,288
refreshes per trial, original, capped, split then reverse order.
NOP and ES NOP reset EIP each round. STOSD repeats in groups of 64.
All compared full fixtures matched after each workload.

| Width | NOP | ES NOP | REP STOSD |
| --- | --- | --- | --- |
| x64 | 158.5 / 172.5 / 142.5 | 168 / 172.5 / 158.5 | 294.5 / 313.5 / 281 |
| x86 | 194 / 197.5 / 190.5 | 223.5 / 214 / 220 | 366.5 / 358 / 359 |

Retire the capped version. Select split_patch (+8/-3) for S75 with
an omission comparison. It removes repeated copies and avoids the
unconditional cap. The x86 mixed result (+7.25%) still warrants a
matched integrated check. No end-to-end speedup claim. No boot,
desktop, full-suite or release run in S74.
