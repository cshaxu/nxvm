# T594 S161 - Six release profiles after S160

[Counts, image and input hashes](t594-s161-samples.json). Baseline
7f475cac0. All six shipped x64 EXEs matched S160 before running and
before symbol mapping. Standard speed set and queried. Serial,
inherited scheduling on a hidden desktop. For sampling only, use
isolated Window copies with console_control=1 for reliable pause
and exit. The first NXVM Console trial could not receive the pause
line during execution. Discarded its samples and verified cleanup.
No configuration, media, firmware or executable in assets changed.

Use the existing OB300 desktop_native.c sample command, allowing
speed commands in the private copy. Select the busiest child thread
after Machine started and 190 ms, then sample its instruction pointer
with varying 1 to 3.86 ms requested sleeps. Stop sampling at 1.24,
31, 15, 44, 47 and 56 seconds from start respectively. All six
runs paused, exited successfully and had no failed samples. Classify
image-relative addresses in linked .text by preceding objdump label.
Outside includes host calls and other modules. Sampling stalls the
worker and may bias results. Counts approximate where execution was
observed, not instruction costs, caller attribution or time to boot.

| Product | Samples | Outside | Stack helper | ExecInit | Scheduler advance | Clock advance |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| NXVM | 256 | 124 | 0 | 8 | 11 | 3 |
| My5160 | 8865 | 3780 | 2 | 177 | 216 | 194 |
| My5170 | 4341 | 323 | 4 | 205 | 212 | 237 |
| MyDeskPro386 | 12918 | 373 | 56 | 492 | 651 | 718 |
| MyPC110 | 13906 | 221 | 1 | 1064 | 667 | 398 |
| MyOB300 | 16590 | 467 | 73 | 1013 | 626 | 502 |

## Decision

* All 56,876 samples together include 136 inside ___chkstk_ms. No
  S160 public display gate retains a direct probe. The private capture
  still reserves 394152 bytes in the linked frame. The inventory
  records direct calls and nearby EAX constants where available.
  Do not assign all helper samples to a particular caller.
* A specific remaining avoidable probe is in
  x86_core_cpu_execution_preview_lexeme. OB300 reserves 0x43e0
  bytes before validation and the retained-byte scan. DeskPro and
  OB300 have 135 and 166 samples in the function itself. In the
  [earlier transfer study](t594-s151-preview.md), at least 4,830,086
  DeskPro calls could finish early versus at most 316 My5170 calls.
  Check a private split of fallback storage after the existing scan.
  Verify the hot path actually stays small in emitted code and check
  refills, invalid input, extension reads and faults before adoption.
* Clock conversion is larger in aggregate, with 5.5 percent of all
  My5170 samples and 5.6 percent on DeskPro. Examine zero and one
  delivered tick together and the wide arithmetic separately. Preserve
  rational phase, identity, reset and overflow rules. Do not duplicate
  the formula in each board or bypass individual device deadlines.
* PC110 ExecInit offsets 0x781 and 0x6ff have 271 and 215 observations
  directly after REP MOVSL and REP STOS. [S51](t594-s51-integrated-startup.md)
  already tested alternative copy spellings. Retain full restart state.
  NXVM has too few samples to rank small differences. My5160 shows
  868 samples in pacing_target_due plus substantial outside work.
  Do not treat these as permission to change standard speed.

Next evaluate the preview and clock costs in isolated no-feedback
probes. No production diff, release, timing comparison or x86 run
in this research step. Normal documentation and LF checks apply.
