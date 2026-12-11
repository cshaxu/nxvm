# T594 S45 initial MyPC110 observation

Status at initial observation: research in progress; no production repair or performance claim.
Subsequent investigation is recorded in [S45 design and comparison](t594-s45-pc110-design.md).

S44 closed at f6ee76add. This observation uses its actual x64 MyPC110
publication, current DSTN CMOS and current PersonaWare disk configuration,
with private copies on a never-switched desktop. No calibration key or pen
input was synthesized. The full-client checkpoint CRC is 68a22286 (640x475):
the Japanese driver asks the user to indicate the upper-left end of the PAD.

The first unsampled observation shows Starting PC DOS at 57.921 seconds
and the pen prompt at 77.707 seconds (76.984375 seconds product CPU).
The immediately preceding image still shows driver loading, not the prompt.
Its observer/child are no longer live, but the final receipt is missing;
the exit reason is unknown and lifecycle validation is not claimed for it.

A second, explicitly instrumented run reaches the identical prompt at
74.895 seconds and passes pause/resume/same-window/normal-exit checks.
All six original inputs retain their hashes. Sampling reports zero failures
and 0.685254 seconds total suspension. These timings are not a speedup:
there is no code change and instrumentation/run variation differ.

The existing owned host sampler observes one CPU-active native thread.
Addresses are mapped to the exact published PE symbols, correcting ASLR.
ExecIns, execution refresh, Machine scheduling and clock/device advancement
are prominent in both phases. This identifies investigation owners, not
removable work or exclusive CPU percentages. Inlining affects attribution.
Next inspect repeated boundary/scheduler/device work and its required
observable boundaries before selecting a repair; do not bypass firmware,
change clock accuracy or blame the pen device from the waiting screen.

The paired JSON contains initial counts and input hashes. Raw frames,
observer provenance and sampling remain in task-owned build/t594-s45 while
research is active. x86, no-PGO candidate comparison and repair regressions
have not run. S45 remains open.
