# T594 optimization disposition

The execution target remains the original T594 target. An accepted
simplification moves into one coherent batch when existing contracts and
relevant workloads support it. A dry run or staged patch does not count
as delivered source. P8 (`78ceeedc2`) is the release baseline for the five
remaining changes.

## Published before the cumulative batch

- S2 shipped timing-prefix boundary reuse, the guarded plain-page proof
  for writes, unused provider-conversion removal and refresh reuse.
- S3 shipped owner-local 8042 snapshot reuse and RTC arithmetic.
- S4 shipped raw-route lower bound, replacement ordering and the exact
  identity clock conversion.
- S5 shipped per-Machine decoded page geometry reuse.
- S6 shipped the chip-owned nearest PIT deadline aggregate.
- S7 P1?P4 shipped exact dynamic System Card range coverage at 8f0dfd357.

See the [task history](../../history/M5-T594-x86-execution-latency.md).

## Cumulative S7 delivery

The batch contains clipped address decode, idle DMA and absent storage
dispatch, smaller rational-clock state, the compact 8042/keyboard repeat
snapshot, on-demand CPU formula observations and removal of repeated
timing-result initialization. The 24-byte clock control and older
8042 layout-only trial are superseded. The source delta is recorded in
the [cumulative review](t594-s7-cumulative-reductions.md). The [verified receipt](t594-s7-cumulative-results.json) records the
full publication, test and performance evidence.

## Remaining production changes under review

| Change | Decision and evidence |
| --- | --- |
| 486SX prior stack dependency | Skip previous opcode work when there is no SP dependency. The mask proof covers 262,144 cases. The CPU-only mix improves on both widths and real PC110 firmware is within 1% on both. |
| Rational-clock narrow bound first | Place the existing width check before the denominator comparison. Two million arithmetic cases per width agree. The strict combined prefix moves by at most about 1.6% in CPU median, below a material regression in the observed tests. |
| Machine CPU bus reset fallback | Only the raw reset fetch needs the unsupported-to-backing retry. The existing routed reader already owns ordinary fallback. Immutable ROM, inspection and transaction tests pass on both widths. Reject the unrelated transaction-deferral variant. |
| EGA unchanged field phase | Skip blink-mask work when the already-computed field phase is unchanged. The isolated condition passes EGA and Compaq status tests and the fixed default NXVM board workload on both widths. |
| MyOB300 System Card query fragments | Resolve once per fragment for query and discarded write. Existing reads retain byte delivery. The direct matrix has 3,960 cases and Machine routing 4,158 cases on each width, with identical outcomes. Reject the bulk transfer and forced-inline forms. |

These five changes form one patch on top of the exact current source.
It applies cleanly and touches six production files (+42/-31) and two
manifests (+5/-5). The manifest delta covers only changed files. Strict compiler
syntax checks and 11 targeted tests passed per width. The two initial x86
PGO cold-DOS pairs showed a +22% and +5% elapsed change with approximately
+1% worker CPU per retirement in each pair. A subsequent instrumented pair
changed the direction of the elapsed result (4.478 to 3.819 seconds), while
worker cycles per retirement rose 2.24%. The 95th-percentile Core interval
decreased from 15.11 to 6.65 ms in that pair. Interval lengths alone do not
identify whether a worker was descheduled or waiting. The fixed firmware
trace agreed across the pair. These PGO runs are secondary release evidence.
The primary decision uses matched Release builds before PGO training.

### Primary comparison before PGO

Both sides used the current Release Ninja graph with the same GCC and LTO.
The two members normally compiled with PGO (`cpu_instructions.c` and
`memory.c`) were replaced in both arms with objects compiled without
profile flags. The baseline was P8, and the candidate applied all five
changes. The linked probes used the same host logical processor, DOS input
and existing observer. The pair order was reversed between host widths.

| Metric | x64 P8 to candidate | x86 P8 to candidate |
| --- | ---: | ---: |
| Fixed firmware, seconds | 2.754 to 2.748 | 3.817 to 3.814 |
| DOS prompt, seconds | 46.136 to 44.594 | 61.657 to 54.572 |
| First DIR to prompt, seconds | 3.400 to 3.662 (+7.7%) | 4.763 to 4.393 (-7.8%) |
| DIR worker CPU per retirement, ns | 860.3 to 918.0 (+6.7%) | 1189.1 to 1168.6 (-1.7%) |

All four arms completed DOS, input echo and pause. The fixed firmware run
matched exactly at 2,000,000 instructions, 12,429,020 guest ticks, PC E4FD5
and trace `4b81a34b5fd72b2a`. DOS retirement counts varied by less than 1%
within a pair. The x64 cost difference requires isolation before releasing
the entire batch. One pair per width cannot establish a repeatable regression
or attribute it to an individual change. The x64 no-PGO disassembly does
confirm that ordinary routed reads drop the redundant status comparison
and that the new clock routine drops its callee-saved register spill. The
original clock state reduction remains published as part of P8.

No-PGO receiving receipt SHA-256:
`da27d0b137965aebe6fe744d32c6c4487d5acb83d593643769952939a07903e7`.
PGO interval summary SHA-256:
`ae19398ff5f5a67f6951cd38a1b2ae3aae10be8ff92454b6041ea8e67357b9da`.

## Closed experiments

| Family | Disposition |
| --- | --- |
| Immutable ROM page shortcut and separated RAM entry | Close the existing patches. Real DOS improved in some arms, but the prototypes either regress ordinary RAM, depend on a compiler directive, or lack a proof for moved and overlapping aliases. Preserve geometric eligibility as a possible future design input, with dynamic provider decisions and ordinary RAM performance as required receivers. |
| Terminal route result, early cache-fill proof, partial-claim rank | Reject these tested bodies. In strict x86 PGO the isolated precheck added 8.47% cycles and the terminal consolidation 3.85% on cache fill. Combined figures were unstable. Removing the rank guard increased DIR worker CPU on both widths in its paired run. The clipped-decode fix is independent and stays in the active batch. |
| Opcode table profile binding and CPU reset-address cutoff | Close the measured versions. Isolated short runs looked useful, but strict-PGO neutral ROM added roughly 4% thread cycles to each arm and owner-only also hurt ordinary RAM. The selected Machine reset fallback above is a separate, narrower change. |
| CPU bus timing eligibility and transaction deferral | Close the tested variants. The mixed strict-PGO and PC110 receiving checks did not support adopting the extra call-path changes. Keep the selected scoped Machine reset fallback. |
| Prefetch range, first opcode, record copying and lexical preview | Keep current behavior. A queue-hit witness requires rewriting a byte previously recorded by backing fallback. The proposed first-byte shortcut and alternate prefetch and preview forms add control flow or fail to improve both hosts. On-demand formula preview in the active batch uses the existing observer boundary. |
| Completed-observation fill, string/ALU timing temporaries and write-snoop range | Close the measured forms. Ordinary RAM regressions occurred on the observation and string cases; ALU follow-ons did not improve the string arm, and narrowing the write-snoop arithmetic did not help. Keep the selected timing initialization cleanup, which is independent. |
| PIT/RTC zero-tick Board guards | Reject the current guards. On real PC110 x86 firmware each guard was slower in at least five of six aligned groups; RTC alone was 4.43% slower. Preserve the separately shipped PIT deadline aggregate. |
| PIC delay mask and PIC priority cutoff | Reject both current bodies. The delay mask raised paired DIR worker CPU on both widths and the priority shortcut repeatedly raised x64 cost. |
| Scheduler relative deadlines and output-pointer variants | Close the tested variants. The relative collector regressed x86 in its focused screen. The best output-pointer arm preserved 720 cases per width but the DOS pair moved wall time and worker CPU in opposite directions on each width, with x64 worker CPU higher. The current scheduler remains the owner. |
| Timeline empty ablation and compiler-forced cold dispatch | Keep the existing single heap owner. The first is a diagnostic that omits event behavior; the second adds a compiler directive and helper for mixed, small results. |
| Wider clock product, cast-only clock edit and EGA phase arithmetic | Close these variants. The cast leaves the instructions identical, the wider path was unused by the measured workload, and the EGA phase draft did not improve upon the guard. |

Counter instrumentation, disassembly, receipt checks, benchmark arms and
superseded combinations are evidence for these rows. They are not open
implementation items. The S7 inventory contained 53 patch files, including
earlier revisions and combined forms. Only the six-file delta above remains
under review. Generated files used by running qualification stay available
until it finishes.

The initial cleanup removed 45 inactive generated executables (34,148,926 bytes)
from the rejected PIC cutoff, snoop arithmetic, prefetch ownership, ROM
page bit encoding and empty-timeline experiments. Source probes and
result logs remain as evidence. Cleanup inventory SHA-256: 3f2615178ffb9072c8d5ee519098209f3d72121d24753258ebbf672e2e7623ff.
