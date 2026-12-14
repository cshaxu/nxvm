# T594 S160 - Defer video stack work until capture

[Release receipts](t594-s160-display.json) and
[controlled mechanism study](t594-s159-pacing.md).
Shared 64d928b5a matches S159 B byte for byte. Production +28/-32,
manifest +1/-1. No test source changes. Replaced the due predicate
with the same check directly inside publish_display. Only the private
capture path needs a full snapshot. Reviewed force, clock unavailable,
time reversal, generation, cursor, validation and unsupported results.
Same number of functions, same public interface, no stored state or
change in callbacks, device timing, frame delivery or machine policy.

## Release observations

Serial x64, standard confirmed before start. Inherited scheduling.
S158 release A followed by S160 B per machine. Same isolated media
and configuration per pair. Time from start to first matching frame
or text confirmed stable for at least one second. One pair per machine.
No statistical or cross-machine aggregate speedup claim.

| Machine | Endpoint | A seconds | B seconds | Elapsed change | Process cycles change |
| --- | --- | ---: | ---: | ---: | ---: |
| NXVM | DOS A prompt | 1.609 | 1.453 | -9.7% | -13.3% |
| My5160 | DOS Setup | 35.281 | 35.281 | 0.0% | +0.9% |
| My5170 | DOS Setup | 20.485 | 18.360 | -10.4% | -10.8% |
| MyDeskPro386 | DOS Setup | 77.359 | 51.343 | -33.6% | -32.9% |
| MyPC110 | Digitizer prompt | 55.063 | 52.778 | -4.1% | -5.1% |
| MyOB300 | Windows Program Manager | 95.992 | 73.846 | -23.1% | -23.5% |

The four DOS probes used Console. Setup also responded to Enter.
PC110 and OB300 used hidden native Window captures. PC110 reached
the earlier DOS signature at 30.846 / 27.475 seconds and matched
full final CRC 68a22286. OB300 matched full CRC c67671e0 with process
CPU 93.766 / 71.953 seconds. My5160 shows no elapsed benefit, with
small additional process work in this pair. Do not attribute the
entire elapsed change to the isolated stack check. No interactive
RDP or x86 performance comparison.

## Qualification and decision

Three focused tests per width. Reused S158 CPU feedback with matching
hashes, cached publication of 16 EXEs in 519.46 seconds. Confirmed
committed bytes, PE widths, product and version, deployment hashes,
41 unchanged non-EXE files, four manifests and 497 strict entries per
width. Full units 718 x64 and 717 x86 passed. Initial x64 integration
47/48. MyNES native Window timed out waiting for runtime_processed at
native_window_smoke.c line 205 (3000 ms). Its link graph does not
include X86 NXVM. Exact full x64 rerun 48/48, no skips, unchanged
budget. Cause of first timeout unresolved. No x86 integration run.

Retain this shared simplification. No app-specific workaround.
The controlled cost fell, five paired times decreased and none
increased. Future whole-machine comparisons keep all six standard
x64 endpoints, with CPU cost reported separately.
