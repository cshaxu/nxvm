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

## S2 bounded advice

S1 P2 2c51989841 admitted S2. Base ead3699f3d for delivery.
One existing active grant can prepare at most 128 pages of plain,
writable identity RAM. Exclude folded addresses and special loans
including dirty fallback. Re-read the current regions on each slice.
A revision behind the cursor can miss an optional hint. It cannot
cause a stale backing access. Reset the walk with the new VP.
No synchronous full-map advice or retained loan pointers.

Budget one page per eight remaining microseconds, skip grants below
256 us. Allow at least the measured call cost before another initial
slice and seven times cost during refresh. Charge elapsed host time
on early cancellation. A running host call is not preemptible.
Unavailable advice or failure leaves demand paging. Failed counter
queries disable refresh. After the initial walk, sample cumulative
nested time at most 32 times per second on eligible grants only.
Two successive intervals at least one eighth busy permit one further
walk. The first cold interval ends it. No background timer or worker.
A busy counter cannot identify an address or prove that refresh helped.

### Development evidence

An initial Win2000 observation had 32 overruns among 5193 calls,
30 on grants below 256 us. The longest call was 6.324 ms.
An obscured taskbar and subsequent hidden probe result pixels invalidated
early runs. Moved to a private desktop and a top-row result marker.
No foreground activation or topmost change on the user's desktop.
Discard those failed measurements. No old build rerun.

Private instrumented DLL, protective Overlay, single VP, ACPI,
2 GiB RAM, 256 MiB video, NAT. After 60 seconds without interaction,
a guest probe on a data floppy wrote 128 MiB and checked every word.
Guest QPC, 128 one-MiB chunks per system, one launch each.
No timer fallback. Idle includes background work. This development
version still used the longer interval after initial slices.

| x86 | Idle core % | First write ms | MiB/s | p95 / p99 / max ms |
| --- | ---: | ---: | ---: | --- |
| 2000 SP2 | 6.795 | 45.687 | 2801.7 | 0.499 / 1.024 / 1.094 |
| XP SP3 | 7.369 | 99.864 | 1281.7 | 1.115 / 1.287 / 1.292 |
| Vista SP2 | 24.114 | 71.770 | 1783.5 | 0.892 / 1.449 / 5.371 |
| 7 SP1 | 7.290 | 51.007 | 2509.4 | 0.556 / 0.699 / 1.008 |

Vista finished the initial walk at 10.379 s. About 243k nested
intercepts fell in seconds 3 through 8. Shortening only the initial
cooldown finished at 2.653 s with 12305 intercepts in that interval.
Workloads differ by probe media and host load. Do not extrapolate
a boot delta or claim a repeatable idle improvement.

### Candidate counters

Instrumented DLL SHA-256
18ab87cb6f9b2e82dc69f3d4328545f2c6063258df7e3c27a7610232eb12fadd.
No probe floppy. Process to Start and shutdown in seconds.
Counters through the final sample overlap. Runtime includes hypervisor
time. Guest page fault intercept counters read zero, which does not
measure all guest faults. Host process faults include soft faults.

| Guest | Start / X to exit | VP calls | Runtime / hypervisor ms | Nested count / ms | Host faults |
| --- | --- | ---: | --- | --- | ---: |
| 2000 | 18.281 / 0.608 | 179651 | 5041 / 1712 | 11403 / 102.87 | 599912 |
| XP | 7.861 / 4.336 | 231837 | 4375 / 1591 | 9633 / 84.60 | 601917 |
| Vista | 18.561 / 6.038 | 439351 | 15331 / 2760 | 53885 / 461.10 | 631895 |
| 7 | 16.157 / 3.836 | 172602 | 11744 / 1753 | 128306 / 652.12 | 634450 |

Initial 2047.25 MiB per launch. QPC 10 MHz, times rounded.
Thread cycles describe CPU cost, not elapsed nanoseconds.
No lost records, rejected hints or failed queries observed.

| Guest | Calls | End s | CPU Mcycles | Wall ms | p50 / p95 / p99 / max us | Over grant |
| --- | ---: | ---: | ---: | ---: | --- | ---: |
| 2000 | 4732 | 4.414 | 1295 | 653.90 | 134 / 234 / 302 / 1069 | 1 |
| XP | 4842 | 1.986 | 1271 | 652.49 | 128 / 244 / 347 / 776 | 0 |
| Vista | 4692 | 2.653 | 1200 | 604.60 | 122 / 215 / 282 / 702 | 0 |
| 7 | 4626 | 4.939 | 1156 | 595.27 | 116 / 245 / 333 / 1366 | 2 |

Only Vista and 7 refreshed. Vista 360 calls, 156.50 MiB,
49.61 Mcycles, 24.87 ms, p95 / p99 / max 107 / 132 / 278 us.
7 had 186 calls, 81.51 MiB, 28.31 Mcycles, 14.34 ms,
118 / 182 / 286 us. Neither exceeded a grant. Total cost is
higher than the historical 315.588 ms reset observation. The gain
is removing one continuous bulk stall. No hard host latency guarantee.

2000 zero-thread first to last of 23 sampled instruction hits spanned
293.169 ms, VP 283.177 ms, seven nested intercepts and 0.099 ms
nested time. EDI ranged from 88188 to 518682 at the endpoints.
These boundaries do not prove an identical PFN workload to S1.

### Verification and publication

First delivery run-68145d2e-847c-4774-ae01-2671d6ad5d4a,
publication run-738b5155-0ea3-4954-9092-dc55c5edef1f failed
machine_smoke.c line 292. An already pending yield skipped advice
but still charged entry time. Preserve zero service when the budget
was untouched. Account elapsed preparation only on the reduced-grant
path. Existing assertion retained. Counter data above predates this
cancellation fix. A binary change required a fresh publication.
Failed attempt 205.851 s including 30.392 s build.

Accepted run-a4a87dae-c8f0-4ecd-90c4-49ad23066560 with publication
run-43a2bd46-e0cf-4731-8a66-6c4b700db5a8, three jobs. All affected
WHP consumers selected from ead3699f3d. L1 10, L2 8, L3 41,
gate 1, all passed including population and machine. Seven inventories
reused. Build 13.414 s, discovery 0.085 s, publication 0.118 s,
tests 145.376 s, total 174.449 s. Other Apps outside impact.
Published RunOS backend SHA-256
e85d0006bfd0a5afa72a4af0bce965dbbb872862bbd7efa689beebf03a7b55a7.

### Published lifecycle

Ambient 150 percent, logical desktop 1280 by 720, guest client
664 by 521 on an isolated Windows desktop. Same configuration as
the [T45 lifecycle](M2-T45-single-vp.md#s8-p3-published-lifecycle-observations),
except desktop isolation and installed changes including NT6 driver
1.18. One sample each. PCscsi on NT5, LSI on NT6. Ctrl+Esc to first
visible Start paint, close about 20 s after bar. Seconds from launch
except X to exit. Peak working set in MiB and sampled host busy
percent range. No absolute attribution across launches.

| x86 | Bar | Start | X | X to exit | Peak MiB | Busy % | Min free GiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 17.164 | 17.695 | 37.170 | 0.469 | 2329 | 18.7–76.5 | 7.38 |
| XP | 6.887 | 7.367 | 26.909 | 4.365 | 2334 | 20.8–47.0 | 7.34 |
| Vista | 19.804 | 20.398 | 39.826 | 5.876 | 2414 | 18.1–75.9 | 7.18 |
| 7 | 15.727 | 16.372 | 35.730 | 3.675 | 2408 | 13.1–33.9 | 7.01 |

All returned zero. Preserve the known short 2000 exit.
Installed SHA-256 before and after in table order:

```text
d056cf0e27f6f81f4406b0b9648c44df69ec66834a5751a1ae069d497c78876d
8085bff4128a7319f4b806a5a6ba3dc15fd983614d09f82775933f45b3f0252f
f50870fb4dbc3feecb02650ee772e79f25e6ee8725fa0d3d4588f04bfac1c4d4
37f5763613cd69333dab865dffbae4c6519e9f11845d3350e7a89216a3a8cc3b
```

Start deltas to T45 P3 in table order were -0.307, -1.528,
+2.283 and +1.498 s. Both NT6 images changed since that record.
At 10.559 s Vista had accumulated 8.000 process CPU seconds
against 9.219 at 10.493 s in the S2 instrumented run. Host busy
reached 75.9 percent near 4.47 s. This is evidence of different
service, not proof of scheduler causation.

T45 P8 installed 1.18 taskbars were 13.284 s (7) and 18.713 s
(Vista). The surviving T45 cold logs from p11 through edge27 span
12.741–15.987 s (12 Win7 logs excluding partial) and 16.397–22.032 s
(16 Vista logs). These are mixed development builds. Both current
NT6 taskbars were inside those ranges but slower than P8. No matched
prior release with the same driver, desktop, NAT and load. Retain the
NT6 timing risk. Do not claim equivalence or a universal startup gain.

### Published Glass

Installed 1.18, same private desktop. Isolated network and guest
probe floppy for this separate workload. Follow
[T45 P8](M2-T45-single-vp.md#s8-p8-installed-graphics-pair).
Guest indices 480 through 4079 and host observation over 60 s have
different boundaries. Sample a 540 by 160 region in a 664 by 521
client. Changes can merge. No physical display latency claim.

| x86 | Frames / refreshes | Late | Region changes / s | Gap p50 / p95 / p99 / worst ms | Above 33.3 / 50 ms | CPU s |
| --- | --- | ---: | --- | --- | --- | ---: |
| 7 | 3605 / 3605 | 3 | 3458 / 57.63 | 16.695 / 18.832 / 34.080 / 67.347 | 70 / 12 | 36.98 |
| Vista | 3604 / 3604 | 6 | 3340 / 55.67 | 16.747 / 32.521 / 49.308 / 215.416 | 121 / 24 | 47.61 |

Each reported composition, 4560 moves, no query errors, 7200 host
samples, no occlusion, minimization or geometry errors. Position
counts agreed with region changes, with 113 / 185 jumps. Maximum
sampler gaps 16.155 / 17.118 ms. Exclude Win7 export from byte
291751, outside the measured records. Vista export intact.
All 60 keys per guest arrived. Host key to visible response
p50 / p95 / p99 (also maximum at this count) was
29.109 / 36.159 / 36.951 ms on Win7 and
31.708 / 47.839 / 48.629 ms on Vista. Against P8, changes per
second moved by +0.23 / -0.80 and input p95 by +0.124 / +11.082 ms.
Neither meets the 59.5/s and 30 ms targets. No sustained half rate.


### Vista tail attribution

A focused post-fix instrumented Overlay, SHA-256
f9851831f84c6e79d734c21c8872d47cee3a5ecc97ffd7cb36549731cb37a513,
finished 5094 hints by process time 6.800 s. First key at 30.166 s,
motion observation at 50.333 s. Across the enclosing 80.320 s
there were no hints and 228776 nested intercepts taking 2117.06 ms.
The worst 208.654 ms gap at 108.459 s falls within 400.175 ms
of counter samples containing only 7.248 ms nested time. No
per-frame attribution from a 100 ms sampling interval. The hint
calls cannot directly account for this interaction tail. Unresolved
guest and host waits remain. 3607 frames / 3607 refreshes,
55.40 changes/s, input p95 37.799 ms and max 60.283 ms.
No replacement of the published observations.

### Eight review gates

1. Trade the bulk stall for measured short calls. Report total
   cost and overruns separately. No clock or guest adjustment.
2. Counting each function plus decisions, boolean joins and ternaries,
   affected production complexity 78 to 120. The interval rises
   39 to 41 for budget exhaustion and cancelled work. New helpers
   peak at 13. The test entry counts six.
3. Private WHP state owns advisory choices. Base supplies current
   loans. No permanent secondary map or device-specific policy.
4. Production C and header +136/-18, test C +66, registration and
   header policy +2. No App source delta. RunOS DLL +1766 bytes.
5. No public ABI, Soft, frozen, guest or higher-layer dependency change.
6. Slice and pressure tests cover budget, 4 GiB end, aliases,
   dirty, parity and cold stop. Existing integration exercised mapping,
   management, deadline, cancellation and cleanup. Unsupported API
   and failure paths reviewed, not forced on this host.
7. Three jobs, reused inventory and historical data. Binary correction
   required second delivery. No historical control build.
8. Each reset clears observations. No stored region pointer, guest
   memory store, recurring timer, lock or worker added.

### Delivery

Shared P1 cc036d0b45. NXVM P2 962a2e13db. RunOS P3 0e7735caf8.
P2 review rejected the stale pre-P1 test head. Continued from the
verified P1 push receipt with unchanged inputs. Final accepted push
run-8479f021-9cb5-474c-8b8c-1fbeb19a62a3.

Local archive t46-s2-0e7735caf8/records.json.gz stores probe sources,
logs, machine-readable counters, guest records and diagnostic failures.
100 base64 entries, 2919347 bytes. SHA-256
e79daf96a96e753c5d41e798d08c1883796886886fe5d8e114eb422990958036.

## T46 closure

Owner accepted removal of the synchronous bulk pause as the exit
criterion after reviewing the cost trade-off. This replaces the
net-gain requirement for this delivery only. No net startup, CPU or
throughput win established. Keep the slow samples. Hand cumulative
preparation, NT6 lifecycle differences, interaction tails and residual
nested time to the [single-VP comparison](../proposals/m2-vm-comparison.md).
P4 closes S2 and T46 after technical acceptance at 0e7735caf8.
