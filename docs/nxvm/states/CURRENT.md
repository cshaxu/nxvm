# M5 T594 - Shared x86 execution architecture and latency

S38 is accepted and closed after pushed delivery `5d6e9d0f1`.
T594 remains open; no S is active between acceptance and S39 admission.
[Proposal](../proposals/m5-x86-execution-latency.md) |
[History](../history/M5-T594-x86-execution-latency.md) |
[Delivery](../etc/evidence/t594-s38-handoff-reuse.md)

## Current runnable baseline

The two screened instruction-handoff reductions are integrated. Both architectures
passed complete builds, 716 unit and 48 integration tests each, with no failure or
skip. All sixteen products are published, committed and pushed; their PE widths,
versions and individual publication hashes are verified. Eleven INI/CMOS inputs
remain unchanged. The last MyOB300 x64 output lock was resolved by closing its
exact process and copying the already-built EXE, without rebuilding or retesting.
All task scratch is removed; stable Ninja and ccache trees are retained.

## Next receiving step

S39 investigates the owner's smooth-but-sluggish OB300 mouse and slow Windows
program-launch report. Separate final pointer travel from input-consumption delay;
trace Window scaling, OEM counter mapping and the original guest driver. Reuse
existing desktop observation to measure launch latency separately from desktop
startup. Do not mask guest execution cost by increasing gain or adding App-specific
CPU shortcuts. Admit its packet before making implementation or test changes.
S37's no-PGO fixed-work improvement is not a measured Windows desktop speedup.
