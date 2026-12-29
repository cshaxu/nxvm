# NT6 WDDM display and recovery

T41 follows [single-VP qualification](../history/M2-T40-performance.md#t40-closure).
Target Vista Ultimate RTM and Windows 7 Ultimate SP1 x86. Preserve one
PCI adapter, VGA, VBE, RunVBE and settled resize. Establish real driver
and presentation requirements before implementation. Verify mode changes,
desktop transitions, fallback and reset on both guests. Preserve the
[offline Setup gates](../etc/display-firmware.md#vista-and-windows-7).

## Delivery sequence

Use the [design](../design/WDDM.md) and [audit](../history/M2-T41-wddm.md).
S2 and S3 delivered through the host prototype and configurable VRAM. Aim for three to six owner-separated changes per
implementation stage. Replan on evidence before committing a wire version.

| Stage | Deliverable and prerequisite for proceeding |
| --- | --- |
| S1 | Research contract, alternatives, local build feasibility and downstream ownership. |
| S2 | Pin an NT6 kit. Prove independent x86 KMD and UMD link, PE imports, INF ranking and package verification. Check host offscreen hardware draw, readback and timings. Keep test modules out of installed guests. |
| S3 | First qualify the [common memory target](../design/WDDM.md#common-memory-target) across NT5 and NT6. Prototype one adapter, one outstanding draw and host resource release. Test synthetic invalid inputs and real pixel output before expanding commands. |
| S4 | Verify control BAR assignment, guest queue, completion IRQ and KMD start, power, enumeration, VidPN, scanout, cursor and unload. Inspect real loader, selected driver and fallback on both guests in Overlay. |
| S5 | Segment accounting, allocation and paging, DMA, patch, submission, fence, preemption and interrupt races. Stress cancellation and reset. |
| S6 | Validate queue submission, buffer transfers and completion through the paired driver. Keep the development renderer separate from the default package until [runtime acceptance](m2-9ex.md). |
| S7 | Event-driven RunGuest modes and resize. Verify real desktop dimensions, complete first paint, pointer and hidden or restored window states. |
| S8 | Recover from TDR, loss, logoff, restart, low resolution, uninstall and S5. Record the actual DWM state. Verify the Basic desktop independently. |
| S9 | Join both x86 guest records, fallback, NT5 and Setup evidence, performance and eight gates. Publish host and guest package separately. Preserve the [Glass gate](m2-glass.md) for T44. |

If S4 needs a working UMD, join the bring-up with S5 and S6. A failed
driver start is diagnostic only. Bring necessary real rendering forward
from the next task when required for the Windows path. No independent
success claim for a stub, manual framebuffer or driver name alone.

## Qualification

Use [operations](../etc/operations/policy/source-policy.md#local-test-disks)
and [measurement rules](../design/PERFORMANCE.md). One VP, Intel NAT,
2 GiB reference, no removable media for timed cold starts. Record exact
driver, OS, RAM and VHD identity. Use Overlay before authorized
persistence. Verify installation logs, loaded modules, real output,
network and normal shutdown. Preserve Setup without guest additions.
Require a matched installed baseline or mark comparison unproven.
Keep S10 memory profiles distinct. No replay of old versions for S1.

Predeclare input and resize sample counts, timing resolution and
regression limits before implementation measurements. Candidate targets
are p95 input within 30 ms, settled size to complete frame within
200 ms at p95, zero unchanged frame submissions, 60 distinct paints/s
on a declared 60 Hz workload. Record CPU, GPU, interrupts, exits, bytes
copied, failure cases and tails. Report boot to interactive Start,
early and settled X to exit and idle cost. Block unexplained regressions.
Use targeted development checks then one affected Windows acceptance
on completed code with RunOS integrations. Do not claim accelerated composition at this boundary. Preserve each failure and its owner. A crash on the normal display path blocks basic delivery.

## Delivery

[T41 closed](../history/M2-T41-wddm.md#s9-disposition) at the owner-approved first display baseline. [T44](m2-glass.md#t41-follow-up) retains the timing exceptions.
