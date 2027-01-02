# Combined NT6 acceptance

Follow [single-VP gap resolution](m2-performance-gaps.md).
Reconcile its results and the [comparison](../history/M2-T47-comparison-proposal.md)
with [Glass qualification](m2-glass.md) and
[single-vCPU performance](m2-single-vp-performance.md) before optional
[SMP](m2-dual-vcpu.md). Earlier records refer to this gate as T45 or T46.
Carry those handoffs forward, including physical display evidence,
Vista timing spread, resize tails, host CPU and recovery findings.
Use the [M2 roadmap](../design/ROADMAP.md#m2--vista-and-windows-7),
[media rules](../etc/operations/policy/source-policy.md#local-test-disks)
and [M1 record](../history/M1-T29-acceptance.md).

1. Reconcile original offline Setup, detached boot and recovery against
   final hardware. Use Vista SP2 and Win7 SP1 for current qualification.
   Keep original RTM Setup evidence historical. Verify storage and boot order, IRQ, DMA, network, PnP,
   sound and input scope against the roadmap. Record missing evidence.
2. Verify inbox VGA, optional RunVBE, WDDM, real hardware rendering,
   DWM and Glass results per guest. Exercise fallback, resize, S5,
   reset and restart. Retain applicable DOS, Win2000 and XP regressions.
3. Apply the [performance matrix](../design/PERFORMANCE.md) including
   matched RAM, workload, actual input, frame timing and resource
   stability. Preserve [single-VP debt](../history/M2-T40-performance.md#t40-closure).
4. Reuse evidence only for unchanged verified inputs. Reconcile failures,
   driver packages, media integrity, release receipts, eight review gates
   and outstanding limitations. Block missing mandatory evidence.

No SMP substitution. Keep the milestone open for remaining admitted
scope or an explicit disposition of optional work.
