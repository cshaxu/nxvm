# M2 T46 WHP nested faults

## S1 mapping and cost ledger

Admission 2951dbd2ad after T45. Follow the [proposal](../proposals/m2-whp-nested-faults.md).
Existing Core WHP maps new portions of the sorted GPA inventory and
immediately advises writable identity RAM runs of at least 2 MiB.
The dirty flag fallback can reach that code and must be excluded.
Unchanged portions survive a revision. Private management windows can
replace plain RAM and a recreated VP starts a new counter lifetime.
Never keep a region pointer across refresh.

The [reset record](M2-T45-single-vp.md#s5-p5-display-completion-pic-masking-and-reset)
separates 46.962 ms mapping and 315.588 ms advisory work for 2046 MiB.
Preserve the [optical first-touch benefit](M2-T35-throughput.md).
The archived 5ec41c7b90 diagnostic has seven verified files. Its
nt5-zero-results.txt SHA-256 is
433de1ca4a929843283f83d90ea9f262d151b04603fb81e4eb74b8f403385c0f.
Only summaries survived. Times below overlap.

| Installed x86 guest | Existing evidence | Required observations |
| --- | --- | --- |
| Windows 2000 SP2 | Zero thread elapsed 1752.38 to 667.81 ms, VP calls 1684.59 to 383.70 ms, nested 86071 to 5571, nested time 293.40 to 19.24 ms including a separate 264.219 ms preparation in elapsed time | Distinguish zero-thread samples and whole launch. PFN gaps prevent an exact byte count. |
| XP SP3 | [P3 lifecycle](M2-T45-single-vp.md#s8-p3-published-lifecycle-observations) only | Capture pressure, work, response and lifecycle. |
| Vista SP2 | S8 P14 attributed only 4.001 ms nested time in a 238.179 ms stall | Check Glass and idle separately. |
| Win7 SP1 | T45 driver changed after P3 | Preserve installed 1.18 and label historical comparisons. |

Microsoft [GPA advice](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvadvisegparange)
and [VP counters](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvgetvirtualprocessorcounters)
are API references only. No external code imported. Host process faults,
guest page fault intercepts, nested intercepts, user exits and VP runtime
are separate populations. Aggregate counts do not identify a GPA.

At 18 to 32 ms per 128 MiB in the archived experiment, 512 KiB
corresponds to roughly 70 to 125 microseconds. Use a fraction of the
actual deadline budget, measure elapsed work and charge it once. Bound
both traffic and repetition. Disable advice on failure and stop on
poor evidence. Record observed overruns since the host call cannot
be preempted by the executor. No guest-specific production triggers.

## S1 disposition

The owner delegated sequencing. Combine the three remaining proposal
stages in S2 to keep implementation, tests and one affected release
together. No S1 implementation or new timing claims.
