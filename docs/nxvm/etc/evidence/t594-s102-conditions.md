# T594 S102 - Conditional decode

Baseline 774b9b890, [S101 query](t594-s101-query.md), [measurements](t594-s102-conditions.json).
A is unchanged. B removes the two forwarding functions between advance,
immediate and offset decoding and the existing skip and code readers.
Each of the 16 SETcc predicates matched both Jcc expressions after stripping
redundant parentheses. Expand each expression at the same three sites with
the original function names. Keep flag evaluation after operand access,
exception returns, width calculation and dispatch order. No new table in
the binary. Private delta +48/-437 in cpu_instructions.c.

The prefix loop already reads sequential bytes directly within the
original prefetch. Operand reads can overlap a crossing read which updated
the recorded bytes. Keep the [S72 checks](t594-s72-record.md) and the
expected linear address used by the next prefetch and bus reservation.
In x64 A the short branch helper calls the segment translation directly.
There is no recursive split to save at that one-byte call site.

## Evidence

Same isolated non-PGO builds and guest inputs as S101. Compare the
complete PE .text virtual range, not the timestamped image. Byte-identical
per width. Fenced TSC and thread cycles span each query including
instrumentation. Hist is SHA-256 over LF-joined O/S/P rows in S101 format.
Schedule records HDC advances and services, slices, shortened slices and
total ticks. Counts are CPU, event and external ticks and sector reads.

| Run | Cold refreshes | Cold guest ticks |
| --- | ---: | ---: |
| x64 A and B | 3126485 | 13343416 |
| x86 A | 3126205 | 13341657 |
| x86 B | 3126205 | 13341644 |
| x86 unchanged A repeat | 3126433 | 13343175 |

The first extra control was interrupted before measurement. Its process
was gone and both remaining media copies matched the fixture hashes.
The completed repeat uses the same A executable. Different entry ticks,
scheduler phase and histograms prevent a cycle-matched x86 performance
claim. Variation occurs even without a code change. This does not isolate
a particular interrupt. All five completed runs agree on DOS results,
the cold 123 sectors, the warm single sector, 2145 warm refreshes and
11823 warm ticks, subsequent DIR and pause. No speedup inferred.

Select B for production qualification on source reduction and identical
machine code. No public change or PGO qualification in this study.
The one-second goal remains open.
