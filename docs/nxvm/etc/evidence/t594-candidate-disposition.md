# T594 optimization disposition

The execution target remains the original T594 target. An accepted
simplification moves into one coherent batch when existing contracts and
relevant workloads support it. A dry run or staged patch does not count
as delivered source. The current batch is frozen for full verification.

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

## Selected for the next coherent increment

| Change | Decision and evidence |
| --- | --- |
| 486SX prior stack dependency | Skip previous opcode work when there is no SP dependency. The mask proof covers 262,144 cases. The CPU-only mix improves on both widths and real PC110 firmware is within 1% on both. |
| Rational-clock narrow bound first | Place the existing width check before the denominator comparison. Two million arithmetic cases per width agree. The strict combined prefix moves by at most about 1.6% in CPU median, below a material regression in the observed tests. |
| Machine CPU bus reset fallback | Only the raw reset fetch needs the unsupported-to-backing retry. The existing routed reader already owns ordinary fallback. Immutable ROM, inspection and transaction tests pass on both widths. Reject the unrelated transaction-deferral variant. |
| EGA unchanged field phase | Skip blink-mask work when the already-computed field phase is unchanged. The isolated condition passes EGA and Compaq status tests and the fixed default NXVM board workload on both widths. |
| MyOB300 System Card query fragments | Resolve once per fragment for query and discarded write. Existing reads retain byte delivery. The direct matrix has 3,960 cases and Machine routing 4,158 cases on each width, with identical outcomes. Reject the bulk transfer and forced-inline forms. |

These five changes form one patch on top of the exact current source.
It applies cleanly and touches six production files (+42/-31) and two
manifests (+5/-5). The manifest delta covers only changed files. Strict compiler syntax checks
passed for all six files on both x86 and x64. The next batch still needs
qualification against the verified cumulative release.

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
implementation items. Generated files used by running qualification stay
available until it finishes.

The initial cleanup removed 45 inactive generated executables (34,148,926 bytes)
from the rejected PIC cutoff, snoop arithmetic, prefetch ownership, ROM
page bit encoding and empty-timeline experiments. Source probes and
result logs remain as evidence. Cleanup inventory SHA-256: 3f2615178ffb9072c8d5ee519098209f3d72121d24753258ebbf672e2e7623ff.
