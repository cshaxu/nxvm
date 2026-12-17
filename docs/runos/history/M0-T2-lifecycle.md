# M0 T2 Execution and lifecycle

[Proposal](../proposals/m0-execution-and-lifecycle.md). Baseline 9a8a82da4.

| Stage | Required proof | Status |
| --- | --- | --- |
| S1 | Busy execution, masked HLT, IRQ and NMI | Accepted e53d0c024 |
| Candidate S2 | Emulator control, idle wait, elapsed time publication and pause | Pending |
| Candidate S3 | Drift, idle CPU, control tails, reset and stale wake checks | Pending |

## S1 hardware service

1. Real budget, pre-entry stop latch, masked re-entry and guest effects.
   No assumption of a strict 1 ms timer. First 1 ms request returned
   11.8312 ms service. Concurrent cancellation belongs to later work.
2. A owns wake tests, B busy checks, C independently decoded actual
   guest code. Main combined the runner and profile without private imports.
3. One profile and one mapping implementation. Source, headers, tests
   and build +205/-14 net +191 for two scenarios and shared setup.
4. Manual CC runos_probe 5 to 4, mapping 2. Main unchanged. Test
   runner and helpers straight-line except sample loop and comparisons.
5. Release strict checks with assertions enabled. Exact HLT PCs
   100C/100C/100E/100F, masked retry zero ticks, NMI then IRQ once.
6. One warmup plus seven correct 67108864-add runs. Median wall 71.206 ms
   (68.1937 to 77.8438), CPU 62.5 ms and service 44.3486 ms.
   Timed call includes first VP entry after reset. Gap is not a device
   drift measurement. Raw wall QPC, process CPU and ns service below.

    busy slice ticks=11831200
    busy qpc_hz=10000000 iterations=67108864 warmup_index=0
    busy sample=0 wall_qpc=745418 cpu_100ns=625000 ticks=47495900 value=1C000000
    busy sample=1 wall_qpc=690634 cpu_100ns=625000 ticks=39697300 value=1C000000
    busy sample=2 wall_qpc=692904 cpu_100ns=625000 ticks=44348600 value=1C000000
    busy sample=3 wall_qpc=681937 cpu_100ns=625000 ticks=43221100 value=1C000000
    busy sample=4 wall_qpc=758304 cpu_100ns=625000 ticks=46865500 value=1C000000
    busy sample=5 wall_qpc=712060 cpu_100ns=781250 ticks=44433000 value=1C000000
    busy sample=6 wall_qpc=778438 cpu_100ns=625000 ticks=46282000 value=1C000000
    busy sample=7 wall_qpc=746426 cpu_100ns=781250 ticks=43849400 value=1C000000

7. Large RunOS x64 Release 10/10 in 6.69 s including one serial service
   case in 1.75 s. No conflict, retry or skipped case. App-only graph.
   No x86 target, media, shared code or release change.
