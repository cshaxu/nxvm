# Single-VP comparison with QEMU and VirtualBox

Queue after [WHP nested page fault reduction](../proposals/m2-whp-nested-faults.md) and before
[single-VP gap resolution](../proposals/m2-performance-gaps.md). Allocate the number at
admission. Establish which measured limits are specific to RunOS,
correct demonstrated overhead and retain the independent
[performance targets](../design/PERFORMANCE.md).

## T46 handoff

Use [S2](../history/M2-T46-nested.md#t46-closure) as the RunOS reference.
Separate worst stall from total RAM preparation and nested service.
Account for the NT6 driver change, host load, desktop visibility,
Vista input tails and residual nested time. Compare like-for-like
installed systems and keep diagnostic data separate from release results.

## Candidate stages

1. Record the RunOS release, QEMU with WHPX and VirtualBox versions,
   actual acceleration backends, host load, guest drivers and device
   differences. Use the same Windows host, one VP, 2 GiB RAM and
   matched x86 guests. Protect original disks under the
   [media policy](../etc/operations/policy/source-policy.md#local-test-disks).
2. Compare CPU and memory throughput, PIO and MMIO per completed
   operation. Record VM exits where observable. Separate guest work,
   virtualization overhead and waits.
3. Compare disk and optical reads, DMA and network throughput with
   matched data, cache conditions and endpoints.
4. Measure Windows 2000 SP2, XP SP3, Vista SP2 and Windows 7 SP1 from
   process creation to interactive Start and from settled X to exit.
   Use one NAT adapter, no optical media and matched shutdown semantics.
5. Compare hardware Glass on Vista SP2 and Windows 7 SP1 with each
   product's supported accelerated driver. Match the actual guest mode,
   visible area, ambient host DPI and overlapping motion at 60 Hz.
   Separate composition, visible changes, long frames, input response
   and complete redraw after resize. Record unsupported modes separately.
6. Measure idle and loaded CPU, memory, GPU use, stability and recovery.
   Report startup and steady intervals separately, including stalls.
7. Prioritize reproducible RunOS deficits by user impact. Trace causes,
   correct proven costs and verify affected workloads without changing
   guest policy or sacrificing compatibility.
8. Pass the measurements, fixes and remaining gaps to single-VP gap resolution.

## Evidence and handoff

At admission create one ledger by guest, workload and product. Define
timing boundaries, sample counts and comparability before measurement.
Run serially. Reuse verified T44 and T45 results where inputs match.
Keep raw values, ratios for matched cases, p95, p99, maxima and sampling
limits. Target QEMU WHPX execution throughput and VirtualBox desktop
responsiveness or better. Report missing references and unsupported
features explicitly. Shared slowdowns alone do not prove a guest limit.
Retain the 60 Hz target independently of the comparison. Hand off
unresolved items with evidence and owners to [the next candidate](../proposals/m2-performance-gaps.md).
