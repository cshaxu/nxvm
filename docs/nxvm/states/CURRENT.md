# M5 T594 - Shared x86 execution architecture and latency

S46 is accepted and closed at pushed delivery `b69b2df4b`. T594 remains open;
no S packet is active. [Proposal](../proposals/m5-x86-execution-latency.md).

| Task | Retained progress |
| --- | --- |
| T594 S46 | Lazy asynchronous access-timing isolation integrated in Shared source b28c26e36. Both architectures pass all 716 unit and 48 integration cases; sixteen EXEs deployed, verified and pushed. Real released PC110 reaches the pen-location prompt in 75.168s x64 / 98.920s x86; pause/resume/exit and input preservation pass. [Evidence](../etc/evidence/t594-s46-event-access.md). |

Source/test C/H delta is +68/-17 (net +51), including production +28/-15.
No public API, persistent state, Lib/Emulator or App source changes. MyNES and
MyRaidenII receiving publications are 9047a5038 and 650b56275. All owner inputs
remain unchanged; task scratch and obsolete profile counters are cleaned while
current profiles/Ninja/ccache remain. No manual RDP or pen-calibration completion
claim is made. S45's no-PGO comparison is separate from release receiving times.

PC110 boot is still slow; T594's performance goal is not complete. The next
planned S47 remeasures the integrated path and attributes remaining CPU/Machine
clock/deadline/device-advancement work against the same real endpoint before
selecting a cohesive optimization. No firmware shortcut or reduced guest timing
is admitted. No owner decision is pending; automatic next-S admission applies.
