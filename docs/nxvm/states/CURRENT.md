# M5 T594 - Shared x86 execution architecture and latency

S44 is accepted and closed at pushed delivery `f32a310a1`. T594 remains open;
no S packet is active. [Proposal](../proposals/m5-x86-execution-latency.md).

| Task | Retained progress |
| --- | --- |
| T594 S44 | Four redundant CPU entry clears removed, with eight lines strengthening existing tests. Both architectures pass all 716 unit and 48 integration cases. Sixteen current EXEs are published, verified and pushed; owner inputs are unchanged. [Evidence](../etc/evidence/t594-s44-scratch-receiving.md). |

The paired unprofiled desktop receiving preserved outputs and lifecycle. x64
showed no gain (63.121 to 63.980 seconds); x86 measured 104.055 to 81.491 seconds.
These are single-pair observations, not a general performance qualification.
The earlier synthetic layout sensitivity remains documented. No Lib/Emulator
source, timing model, public interface or mouse gain changed.

The owner directs the next S45 to MyPC110 start-to-pen-calibration waiting
latency. Measure that actual guest checkpoint and attribute its cost before
selecting a repair; do not substitute DIR, skip the firmware wait or lower timing
accuracy. Further scattered MyOB300 micro-optimization is not the next scope.
No owner decision is pending. T594's overall performance goal is not complete.
