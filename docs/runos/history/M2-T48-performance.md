# M2 T48 Single-VP performance gaps

## S1 admission ledger

Owner approval at 4fb2320881. [Task](../proposals/m2-performance-gaps.md).
Use the measured operation as the comparison unit. A smaller denominator
from skipped work is not an improvement. Preserve product defaults.

| Work | Starting observation | Decision |
| --- | --- | --- |
| Compute | [T47 screening](M2-T47-comparison.md#b-through-d-guest-screening) XP 338.39 vs QEMU 352.92 million iterations/s, random 48.57 vs 42.66 ms | Check integer and memory in isolation before assigning the 4.1% and 13.9% gaps to execution. All four integer rates and random times beat VBox in this screen. Minimal WHP remains unmeasured. |
| Preparation | [T46](M2-T46-nested.md#t46-closure) split preparation reduced the maximum pause, not necessarily total cost | Separate cold backing from warm work. Keep the bounded grant. |
| Idle and visibility | [T45](M2-T45-single-vp.md#s1-measurement-ledger) and T46. Win7 and Vista host region changes 57.63 and 55.67/s. Separate guest windows recorded 3605 and 3604 DWM frames respectively | Separate scan, actual paint and input. Do not rank against Basic desktops. |
| Lifecycle | [T47](M2-T47-comparison.md#a-lifecycle) faster observed Start on comparable successful launches, controller and PnP differences | Guard each interactive boundary. No credit for early Windows 2000 exit. |
| Storage | NT6 RunOS to VBox write ratio 0.43 and 0.47, read 0.56 and 0.64. XP optical deficit repeated | High candidate value. Attribute by controller, transfer and interrupt before changing DMA boundaries. |
| Network | [Release](M2-T47-comparison.md#release-network-check) XP 39.15 MiB/s vs previous 2.30. All four UDP medians below 0.7 ms | Preserve burst handling. Vista throughput falls on both release observations, not on the diagnostic. Separate variation from loss. |
| VGA | [Device pairs](M2-T47-comparison.md#legacy-device-pairs) repeat slow status and scalar reads vs VBox, faster repeated fills | Keep latch and blank semantics. Do not project to desktop animation. |

First isolate single-VP work. Use checked results, independent work counts,
host elapsed time and explicit timing boundaries. Keep first touch separate
from steady access and actual exits separate from guest computation.
No change to release, disk images or VM settings at admission.

## S1 minimal WHP and release

One serial run per path on the same host and private desktops. No
historical build. GCC x64 WHP reference, NASM payload. 2048 MiB,
one VP, same bytes at 7E00h through last sample. RunOS used the
T47 published executable and backend with the DOS Overlay and no
network for this isolated compute fixture. No Windows lifecycle
claim. Protected mode, identity mapped 4 KiB pages, interrupts masked
during the measured body. LFENCE and RDTSC delimit each section.
The reference returned once at HLT, host QPC 2.728786 s, guest span
5445.812 million ticks. RunOS published its counters through a
mode 13h pixel grid and exited normally via PM control. Host start
to exit 6.958 s includes BIOS, prompt input and grid hold. Do not
divide these two host durations.

Four successive blocks in one program. Aggregate million TSC ticks
below. Ratio is reference ticks divided by product ticks for identical
work. Range is the smallest and largest same-index block ratio.
These are guest tick ratios, conditional on equal TSC rates, not
absolute host CPU efficiency. No independent simultaneous RunOS clock
calibration. Backing readiness, machine load and placement may differ.

| Work per block | WHP | RunOS | Ratio | Range |
| --- | ---: | ---: | ---: | ---: |
| 100 million dependent integer updates | 1662.245 | 1638.387 | 1.015 | 1.004 to 1.022 |
| 8 sequential passes through 64 MiB | 918.280 | 730.210 | 1.258 | 1.034 to 1.548 |
| 16777216 permuted dword reads | 1310.198 | 1043.693 | 1.255 | 1.035 to 1.341 |
| 8388608 page-stride reads | 879.566 | 856.544 | 1.027 | 0.991 to 1.079 |

Both signatures and all 16 results match. Independent 32-bit recurrence
from 7 gives 462348551. Sums are 134217728, 16777216 and 8388608.
The 0.98 and 0.95 screens pass on this metric. Initial REP fill
before the blocks took 675.522 vs 8.023 million ticks. The minimal
partition maps committed untouched backing. RunOS has already run
firmware and preparation. Keep this separate, no speedup claim.
Active loops have no deliberate I/O, HLT or software continuation.
They cannot attribute VM exits or explain Windows application waits.

First launch timed out at DOS date input despite floppy-first order.
Record boot choice for separate investigation. The next fixtures
assumed a different prompt and omitted a Shift event for the colon.
Neither executed measured work. DOS C> with actual Shift and a FAT12
COM loader on the read-only kit resolved launch. Private desktop
supervision ended failed attempts. No other disks or saved VMs used.
Local t48-s1/records.json.gz, 26331 bytes, SHA-256
82dd1ee1c3d1b22f0a589325366eb1f8ddfdba234c45ee60e73665681f01d1ab.

## S1 disposition

Preserve steady native execution. No evidence warrants replacing the
integer loop or adding a RAM cache to close the XP application gap.
Keep S2 idle and PM wake attribution first because of continuous cost
and the large Vista skew. S3 and S4 cover runnable work and redraw.
S5 isolates lifecycle waits. S6 prioritizes the repeated storage
deficits and distinguishes network variation and VGA semantics.
S7 owns clock accuracy, S8 joint qualification. No credit for
unmeasured parity, host dispatch or a different guest driver.

S1 accepted at 28e5c7ab61 after c64a0b022d. Four documentation gates,
RunOS check, table, checked outputs and diff reviewed. No production
change or new release. Keep clock and reference limitations above.

## S2 Idle CPU and wake attribution

One VP, 2 GiB, one NAT link, no optical medium, private desktop,
ambient DPI and 664 by 521 client. Installed parent digests
from [T46](M2-T46-nested.md) checked before and after Overlay.
Local diagnostic DLL from the release graph, linked with instrumented
Machine, scanout and WHP executor objects. No deployment. Start menu
checked, then dismissed. Sample A starts 20 seconds after taskbar
and B immediately after A. Each spans 60 s without further input.
CPU is process time as percent of one logical processor. Menu and
taskbar are seconds from creation. Exit follows the second interval,
not an early shutdown test.

| Guest | Bar | Menu | A CPU s / % | B CPU s / % | X to exit s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vista SP2 | 18.833 | 19.410 | 17.547 / 29.24 | 5.250 / 8.75 | 5.381 |
| 7 SP1 | 16.942 | 17.570 | 3.453 / 5.76 | 3.891 / 6.48 | 4.272 |
| 2000 SP2 | 17.285 | 17.788 | 2.641 / 4.40 | 2.656 / 4.43 | 0.588 |
| XP SP3 | 6.224 | 6.724 | 3.875 / 6.46 | 3.281 / 5.47 | 4.244 |

### Inside the idle minute

Only full deltas between interior Machine samples at least 500 ms
apart. All times in seconds except the final column. VP runtime
includes Hypervisor. I/O intercept time overlaps it. VP call wall
includes guest execution and internal waits. None of these are
additive to process or Machine thread CPU. Prep includes GPU resume
and listener setup. Drain covers both waits. The last column divides
prep plus drain wall by Machine iterations, not cancellation count.

| Guest | Span | Machine CPU | VP / Hypervisor | I/O time | Services wall | Prep / drain | us per iteration |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vista A | 59.803 | 17.125 | 7.897 / 3.515 | 2.808 | 3.572 | .213 / .177 | 10.02 |
| Vista B | 59.389 | 4.906 | 2.475 / 1.076 | .472 | .239 | .092 / .089 | 14.82 |
| 7 A | 59.413 | 2.984 | 2.024 / .802 | .209 | .539 | .093 / .092 | 14.58 |
| 7 B | 59.351 | 3.438 | 2.315 / .931 | .293 | .640 | .117 / .126 | 16.77 |
| 2000 SP2 A | 59.586 | 2.078 | 0.553 / 0.426 | 0.100 | 0.310 | 0.058 / 0.059 | 12.66 |
| 2000 SP2 B | 59.596 | 2.125 | 0.466 / 0.395 | 0.085 | 0.278 | 0.052 / 0.065 | 13.09 |
| XP SP3 A | 59.605 | 3.313 | 1.134 / 0.794 | 0.430 | 0.262 | 0.074 / 0.052 | 11.60 |
| XP SP3 B | 59.596 | 2.813 | 0.730 / 0.551 | 0.209 | 0.219 | 0.059 / 0.078 | 15.24 |

| Guest | VP entries | Internal HLT | I/O / PM | App timer | WHP timer / cancel calls | Cancel exits | Changed scans |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vista A | 532420 | 6838 | 506099 / 207473 | 8647 | 3843 / 2272 | 10523 | 6 |
| Vista B | 127667 | 7226 | 100053 / 85239 | 9266 | 3816 / 2943 | 11921 | 6 |
| 7 A | 53067 | 7118 | 25800 / 21 | 9233 | 3815 / 3098 | 11891 | 1 |
| 7 B | 75702 | 7937 | 47760 / 25 | 10082 | 3813 / 3036 | 12536 | 1 |
| 2000 SP2 A | 26410 | 6114 | 15728 / 220 | 6958 | 3826 / 3285 | 10036 | 185 |
| 2000 SP2 B | 23497 | 6019 | 13128 / 217 | 6782 | 3830 / 3358 | 9879 | 3 |
| XP SP3 A | 74167 | 6650 | 62265 / 19039 | 7303 | 3828 / 3260 | 10332 | 6 |
| XP SP3 B | 37324 | 6035 | 26909 / 12708 | 6762 | 3831 / 3315 | 9849 | 1 |

Vista A spent 11.14 process CPU seconds in the sampled portions of
two ten-second bins starting 40 and 50 s after taskbar. B had more
cancellations but under a third of A's CPU. Win7 B had a burst of
34903 port exits including only four PM reads. NT6 instrumented row checks before the final writer copy
totaled at most 1.83 ms in a minute. Changed scans count produced scans, not all interrupts or frames. No positive routed receive
service results in these intervals. This does not exclude TX.

Windows 2000 showed the welcome panel. Its first minute was not
static. The quick X exit remains excluded from performance claims.
No external Machine halted waits in any row. Dividing inner process
CPU by canceled exits gives A/B microseconds 263/267 for 2000,
375/332 XP, 1667/436 Vista, 289/309 Win7. These include all guest
and host activity, not exclusive callback cost. The 2% goal was
missed on every profile. No login screen measurement.

### NT6 attribution pass

Second diagnostic, not a replacement for A and B. A read-only
FAT12 kit supplied a process sampler. Use a ready marker, wait
12.5 s, collect three system and process snapshots 60 s apart.
Read results from the desktop only after both intervals, verify
the XOR and the two elapsed spans. Ignore the observer's short
setup line and negative launch sentinel. Align host to first
visible ready marker plus 12.5 s, approximate because of startup,
clock granularity, DWM and interior sampling. GetSystemTimes kernel
includes idle, removed below. Process deltas require readable
times, matching PID and creation time at both boundaries. This
omits protected, short lived and newly created tasks. Do not assign
system time to a service or infer bytes from port counts.

| Guest | Idle / kernel busy / user s | Host span s | PM / IDE / C0xx exits | Link / GPU+IDE+SCSI / OHCI wall ms |
| --- | ---: | ---: | ---: | ---: |
| Vista A | 44.453 / 14.953 / .594 | 59.812 | 205903 / 107195 / 181903 | 39 / 3508 / 98 |
| Vista B | 58.188 / 1.406 / .406 | 59.071 | 85543 / 3845 / 5919 | 23 / 420 / 91 |
| 7 A | 58.203 / 1.359 / .438 | 59.389 | 21 / 10099 / 11275 | 268 / 231 / 9 |
| 7 B | 58.188 / 1.281 / .531 | 59.355 | 24 / 22256 / 18974 | 243 / 264 / 9 |

IDE counts primary 1F0-1F7 and 3F6. C0xx buckets high ports in
256-port groups modulo twelve starting at C000, not a unique
DMA identifier. Vista DWM deltas 31 and 63 ms. Large kernel work
and high storage activity coincide. Neither DWM nor network service
wall explains the peak. No inference that the entire VP interval
before a PM exit was timer handling. The 2% bound is 1.2 process
seconds per minute. Guest ticks and host CPU accounting differ.

Excluded Vista launches preserved. The first probe imported a
missing CRT helper. Limit imports to Kernel32, User32 and GDI32.
Second stayed at search results. Delay Enter until search has
settled and require the probe's own ready word before timing.
Both returned normally on close with unchanged parent digests.

Win7 A had no positive delta among matched accessible processes,
B only Explorer at 47 ms. This process view is incomplete.
The extra workload also showed non-Machine CPU of 3.000 / 2.641 s
in Win7 versus .453 / .438 s in the original idle intervals.
Treat the difference as unresolved host activity. Do not pool these
samples. NT6 link service wall with no positive receive is measurable
but does not on its own prove a redundant call. In particular, a
prior missed receive wake is a [known regression risk](M2-T47-comparison.md).

### Decision

Retain the listener and watchdog. The high resolution deadline
covers display and device edges, the core timer bounds execution,
and the routed listener covers replies during an active VP slice.
A WHP timer callback may rearm or cancel. It need not correspond to
a canceled return. Internal HLT is not Machine's external halted
wait. Removing the timer or the listener on the basis of an idle
sample would lose wake guarantees. Preserve IRQs, PM reads, direct
CPU and DMA visibility, card service and polling for optical changes.
This pass finds no measured redundant scan submission to suppress.
No release gain claimed. Keep the 2% target open, including login.

Promote the NT6 DMA work from planned S6 to S3. It affects both
Vista background traffic and a direct shortfall against VirtualBox
in T47. The HDC loop asks for a record at a time, including binding,
geometry and copying. A new Overlay page sees a 512-byte first write
and needs parent bytes even when a whole page follows. Check actual
cost before changing any interface. Preserve complete DMA preflight,
partial errors, cancellation, real VP write opportunity and IRQ14.
Keep other comparison costs in S3 after storage. S4 takes motion
and dispatch, S5 input and resize, S6 lifecycle, S7 clock checks,
then S8 joint delivery.

Verified archive t48-s2/records.json.gz, 33 entries, 1436373 bytes,
SHA-256 6e43e79fba4eb8329112fc2ad136e503dc9cf19249424182fa4f163668529734.

S2 attribution accepted at 7e4c8575f2. Four documentation gates,
RunOS check, data and diff reviewed. All four idle misses remain
open for S3 device work and S7 wake review before S8. No production
change or release. Scratch removed after archive verification.

## S3 P1 ATA cost localization

Promoted by [S2](#decision). Same T47 temporary file contract, one
unbuffered 1 MiB request at a time, 32 MiB per direction, full
payload recurrence and verification, delete on close. Private desktop,
one VP, 2 GiB, 664 by 521, ambient DPI, one NAT link, no DVD.
Standalone workload without the earlier compute, optical or network
sequence. Diagnostic DLL, no deployment. Probe reports via pixels
with XOR, no clock wrap, status zero. Parent digests matched pre and
post. Win7 SP1 and Vista SP2 exited normally after X.

At each successful PRD transfer check the initial pair against the
test recurrence. Match the first value to its sector position offline.
All four streams cover exactly 33554432 bytes with no offset gap or
command error. QPC host frequency 10 MHz. No profile inference
from controller address. Host intervals in ms.

| Guest and direction | Requests / 128 KiB | Guest ms / MiB per s | First kick to last done | To write slice | To service | Controller | PRD | Between | Largest gap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 write | 261 / 251 | 393.377 / 81.35 | 373.456 | 5.806 | 173.463 | 98.158 | 6.747 | 89.281 | 1.018 |
| 7 read | 261 / 251 | 92.233 / 346.95 | 92.010 | 0 | 2.422 | 17.017 | 4.325 | 68.245 | 1.982 |
| Vista write | 265 / 247 | 382.630 / 83.63 | 378.626 | 4.982 | 147.223 | 81.150 | 5.937 | 139.334 | 7.846 |
| Vista read | 265 / 247 | 95.993 / 333.36 | 95.427 | 0 | 2.309 | 16.788 | 4.199 | 72.132 | 4.185 |

Kick is the primary bus master start edge. First write service marks
the required VP opportunity. To service runs from there or read kick
to ATA DMA dispatch. Controller excludes the timed PRD check and
RAM transfer. Between includes status publication, guest and host
work and any intervening commands before the next matched kick.
No attribution to pure IRQ latency. Guest wall includes file work
outside those bounds. Preserve the 100 us request and the intervening
slice. Its observed mean including scheduling was 665 / 556 us.
No conclusion about time spent executing instructions from wall alone.

Test a contiguous path for fixed plain LBA records. Keep the existing
record path on other devices and all noneligible commands. Require
exact data, progress, errors and final task registers. Check actual
parent reads removed and controller time independently of throughput.
Even removing all controller time alone would leave both writes
behind the T47 VBox sample. Keep the grant and gap investigations open.

## S3 P2 and P3 Contiguous ATA records

Shared P2 fc53b2e6a4. Only the RunOS fixed disk opts into plain
512-byte records. DMA resolves the start and checks the entire range
before dispatch. The task file advances by the committed prefix.
A short result resumes at the first untouched record. End-of-range
commands retain scalar advancement and errors. No change to the PRD,
IRQ, cancel, PIO, Xebec, optical, metadata or Setup write opportunity.
Direct writes retain sector service because a flush error can occur
after modification. No replay of a committed Direct write.

The initial LBA-only candidate transferred zero records in batches
on both NT6 systems. A separate Win7 diagnostic found bit 6 clear
in every matched Drive/Head value despite LBA capability. All 261
requests in each direction used CHS. Also resolve CHS with the
current geometry, including cylinder rollover. Do not assume a
particular geometry or address mode from disk size. No guest change.

P3 VHD reads address the requested span. Overlay writes invalidate
the read window and acquire one page at a time. Each page acquisition
precedes mutation. The fixed-media test includes both partial pages,
bounds and Direct decline. The private synthetic VHD check wrapped
lib_storage_file_read_exact in the linked library. It counted one
footer read on open, zero for 128 KiB aligned and two for 17 sectors
starting at sector 257. The guest DLL fread hooks had no positive
control and cannot establish physical read counts.

### Diagnostic transfers

Same P1 workload. Wall columns in ms. Controller excludes PRD.
Slice measures the first write service to dispatch. Between includes
unrelated guest I/O. Pulse adds timestamps at VP entry and return,
Machine dispatch, deadline callback and wait drain. Keep the two
instruments separate. Neither run is a formal release.

| Guest and probe | Direction | Guest ms | MiB/s | Dispatch | Slice or read wait | Controller | PRD | Between | Worst gap |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 CHS | write | 296.325 | 107.99 | 5.149 | 168.314 | 18.668 | 6.017 | 83.476 | 1.625 |
| 7 CHS | read | 80.320 | 398.40 | 0 | 2.496 | 3.765 | 4.713 | 69.161 | 2.883 |
| Vista CHS | write | 501.239 | 63.84 | 5.974 | 150.814 | 17.922 | 6.366 | 222.777 | 82.989 |
| Vista CHS | read | 92.175 | 347.17 | 0 | 3.613 | 3.628 | 4.682 | 79.876 | 3.329 |
| 7 pulse | write | 325.263 | 98.38 | 7.266 | 172.273 | 30.065 | 7.081 | 94.947 | 2.407 |
| 7 pulse | read | 80.821 | 395.93 | 0 | 2.524 | 3.570 | 4.389 | 70.011 | 2.448 |
| Vista pulse | write | 338.643 | 94.49 | 4.697 | 151.590 | 19.297 | 6.177 | 152.637 | 6.632 |
| Vista pulse | read | 88.212 | 362.76 | 0 | 2.645 | 3.632 | 4.508 | 76.932 | 3.470 |

All four samples transferred 65536 records per direction, 8192 full
Overlay pages per write workload and no partial page. Guest data
checks passed. Vista pulse issued eight writes outside sequential
order. Sorting by payload offset confirms complete coverage without
duplicates, holes or ATA errors. No changes to the parent hashes.
All exited normally. Four board and chip cases passed on each of x86
and x64, including crossing, scalar and batch EXT, partial failure
and reset. The x64 fixed VHD check passed.

Keep the Vista slow result. Its first two 1 MiB calls took 101.05
and 101.37 ms. The first-to-last command span was 403.853 ms,
97.386 ms shorter than the file operation. The 82.989 ms gap after
the eighth write contains two 16 KiB reads and three 16 KiB writes
occupying 0.763 ms combined. Working set had contracted from a
2341 MB peak to 776 MB before the test. The later pulse run did
not show that contraction or the long gap. Neither proves why the
first calls stalled. No deduction of these intervals from throughput.

All 261 / 265 pulse write slices entered WHP at least once on 7 /
Vista. Machine run calls took 154.709 / 142.956 ms including VP
calls of 146.920 / 134.071 ms. Of those slices, 237 / 226 recorded
a Machine timer callback, with mean arm-to-callback 566 / 531 us
for a 100 us request. These spans overlap. No inference of CPU busy
time or a fixed extra delay from wall time. Keep the storage path
for the consistent controller savings. The 7 read samples exceed
the comparison rate. Both writes and Vista reads remain short.
Different controllers and the standalone workload limit comparison.
Continue service deadline and guest gap attribution before S3 exit.

## S3 P4 Deadlines and PCscsi

P3 7f45d7ff10. Pulse median timer arm to listener arrival was
545.2 / 539.6 us. The 500 to 600 us bucket contained 197 of
237 callbacks on Win7 and 177 of 226 on Vista. This is consistent
with the [previous deadline study](M2-T45-single-vp.md#s7-p7-timer-dispatch-and-disposition)
and the [IDE repair](M1-T25-native.md#dma-deadline-repair).
One VP call in the median Win7 slice with a callback, two on Vista.
Do not drop the slice, spin a helper CPU or ascribe it all to thread
pool dispatch. Revisit wake policy with S7.

Recreated T47's 32 MiB optical payload and mounted the test DVD
read-only through Windows. Same Overlay, one VP, 2 GiB and NAT on
both NT5 guests. Parent hashes unchanged and mount handle released.
Matched the complete payload by recurrence without address gaps.
Window from first matching CDB dispatch to last incoming DMA copy.
Line rises count controller assertions, not guest ISR entries.

| Guest | CDBs matched | DMA segments | IRQ rises | Span ms | Block source ms | DMA ms | Assert to clear ms | Clear to DMA ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 576 | 7649 | 9383 | 2558.709 | 8.57 | 7.15 | 1245.07 | 985.80 |
| 2000 | 576 | 8072 | 9797 | 1411.085 | 6.01 | 6.60 | 767.34 | 463.82 |

XP 12.50 MiB/s, full check passed. Windows 2000 welcome screen
occluded checksum pixels. Use the controller trace only. Both read
544 commands of 60 KiB plus 32 of 4 KiB. XP used 7162 segments
of 4 KiB versus 7952 on 2000. The faster guest issued more segments.
Line intervals include all intervening guest and host work.

PCscsi requests Machine service on both DMA start and chip command.
Service requires both, so the first wake can be ineligible. Test
requesting a yield only when ready in either order. Preserve every
fragment, device interrupt, transfer and abort. Include paired and
incomplete operations, reset and NT5 Overlay observations. This is
internal Class D work with no new ABI.

## S3 P5 Paired DMA readiness

P4 dad0d8caa6. Shared P5 84493d1a94 uses the service eligibility
predicate at both PCscsi starts. No extra flag. Before readiness
the service routine could only return false. Keep DMA at Machine
boundaries with all address checks, IRQ and status handling. New
transport cases exercise either order, no partial wake, single
delivery, data, status clear, reset and abort. Both Windows widths
passed. Only the two starts and service share the new predicate.

| Guest | Matched CDB | Skipped wake / ready | Line rises | Span ms | Assert to clear ms | Clear to DMA ms | Guest MiB/s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| XP | 576 | 7242 / 7242 | 8973 | 2420.215 | 1230.89 | 850.09 | 13.21 |
| 2000 | 576 | 8072 / 8072 | 9797 | 1366.344 | 789.94 | 387.08 | obscured |
| 2000 compact result | 576 | 7953 / 7953 | 9678 | 1357.044 | 785.50 | 380.54 | 23.57 |

Clear to DMA now includes both instrumented starts. All segments
had a command before DMA start and just one eligible yield. XP
segmentation changed by 407 segments so the 5.7% rate change cannot
be assigned solely to fewer wakes. The first 2000 sample has the
same segment distribution as P4 and 44.74 ms less controller span.
The welcome dialog again covered the lower checksum. Retried only
the missing guest measurement using a compact 64-word optical result
in the top 32 rows. It carries the total, all 32 samples, status
and XOR. The second sample shares the old overflow slot. The total
1357.666 ms and sample sum 1356.049 ms agree with host duration,
well within the 32-bit duration range. Full data verified by both
guests. Same digests before and after, normal exits, test DVD released
and generated image removed. Retain the paired wake. XP remains
below 26.13 MiB/s on VBox. Most cost is outside block sourcing and
DMA. Preserve actual segment interrupts. Do not credit a speculative
controller switch, merge disjoint guest transfers or infer ISR time
from the line interval. Carry remaining IRQ and port costs to the
dispatch study and preserve NT5 coverage at joint verification.

## S3 P7 and P8 Real-mode device operations

Scope 6cb251d26b, Shared f9f36095ef. Same mode 13h measured body,
operation counts, eight-tick calibration and decoded result grid as
[T47](M2-T47-comparison.md#legacy-device-pairs). Boot sector on a
temporary fixed disk, isolated link, two GiB, single VP. Escape now
requests S5 after capture. No personal media, old builds or Windows
graphics timing. Both the private counter build and uninstrumented
development build verified every word and exited. No release claim.

| ns per operation | IN 3DA | A000 write | A000 compare | REP fill |
| --- | ---: | ---: | ---: | ---: |
| First diagnostic | 618 | 1776 | 1614 | 78.9 |
| Deferred WHP register write, short grant | 673 / 739 | 1147 / 1339 | 1774 / 1449 | 99.3 / 96.5 |
| Final diagnostic | 628 | 607 | 716 | 133.5 |
| Final candidate | 810 | 610 | 615 | 92.2 |

Interruptible real DX reads had been refused at admission. CMP
reads had no device route and reusing the decoded operand for the
device reply would lose its other input. Keep separate values and
use the existing Base-backed scalar result, including TEST. Keep
interruptible outputs and string input on their original paths.
In the final trace 129 native and 130943 continued IN operations.
259 native and 255741 continued operations for each scalar memory
phase. Previously in the first diagnostic 4007 and 4008 native
respectively, matching the old 63-transfer limit. The grant cap
change accounts for fewer exits. Do not attribute all timing
variance to one call. No data alias, skipped reads or changed VGA
semantics. Blank counts 291 and 881 vary with real retrace.
All three scalar candidate times beat the T47 VBox pair. QEMU
aperture access remains faster. REP still beats VBox but trails
the T47 RunOS pair by about 12 ns per word. No continued operations
on the fill instruction in either diagnostic. Recheck at release.

Focused GCC x64 store and executor checks passed. First two store
attempts exposed shared test state, first inherited a write-only
fixture, next overwrote its code. Isolated the new case after
those tests. Covered IF and shadow gating, direction and TEST
flags, retained registers and deferred flush. Both manifests
checked. No changes to public types or layer dependencies.

## S3 residual work

T47 TCP raw samples 372 through 375, milliseconds for each MiB
after connect, send outside the four chunks. 2000 20.91/33.42/
29.68/29.51 then 20.16/26.90/36.22/39.74. The final two added
16.77 ms while the first two saved 7.27. Vista published
35.01/27.91/25.83/22.62 and 39.27/28.03/33.66/20.28 versus
31.61/20.70/20.91/19.66 diagnostic. Neither a connect charge nor
one common first-chunk penalty explains the residual. Only the
instrumented Vista transfer proves uninterrupted delivery. Do not
rewrite the FIFO based on unmatched timing. Retain 100 replies
and four MiB checks for all guests in S8. S1 isolated compute
still cannot explain Windows dispatch tails. Take those into S4.
Keep NT6 storage, XP optical, idle and network residuals open.

S3 local records t48-s3/records.json.gz, 5624350 bytes, SHA-256
5aac8e2f98bf6ce6f71b02307c6ba0508e1a50363d9af8fce835ee7a081a5505.

## S4 P2 Motion supply at retrace

After 317caabac8 use T45 S8 P26 (wake26) only. Original central
host minute beginning at watch sample zero, 664 by 521, host
150 percent, covered clients, not minimized, isolated network,
driver 1.18. No new launch. Diagnostic supply and internal scan
only. No visible or released FPS claim. Move entry and return
interpolated from guest TSC with host bracket midpoints. Use only
the intact export prefix. Do not identify sub-millisecond order
from a single bracket.

Split consecutive changed-scan V markers more than 33.3 ms apart
by Flip count, then for one Flip check first B/P at least a period
after the earlier V, then first B/P to F above 13 ms.

| Guest | Gaps | Long | Multiple Flip | Late first submission | Slow submit span |
| --- | ---: | ---: | ---: | ---: | ---: |
| Win7 SP1 | 3502 | 51 | 4 | 46 | 1 |
| Vista SP2 | 3402 | 86 | 6 | 79 | 1 |

For the late-first group and a comparison within the same recording
(one Flip, gap at most 19 ms), take last scan entry before the
earlier V, first VSync ACK following V and first move entered after
V. Medians in ms. Near counts estimated entries in [0, 1) ms
after that ACK. Prior open counts previous calls not yet returned
at ACK. Select the upper middle observation for even counts.

| Guest and group | n | Scan to V | V to ACK | ACK to move | Entry spacing | Near | Prior open |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 7 short | 3407 | .163 | .287 | 9.626 | 16.693 | 17 | 57 |
| 7 late | 46 | .165 | .289 | .141 | 17.781 | 37 | 0 |
| Vista short | 3237 | .155 | .305 | 7.677 | 16.725 | 17 | 122 |
| Vista late | 79 | .148 | .298 | 1.453 | 18.181 | 32 | 24 |

First submission to Flip medians in the late groups 7.80 and
7.32 ms. Entry spacing exceeded 25 ms once and 15 times.
Next move returned before first submission 46/46 and 71/79.
The concentration around the refresh edge is consistent with
missing an update opportunity. ACK is not the DWM consumption
instant. The short group has similar scan and ACK cost. No basis
to defer retrace, force a new Flip, raise priority or change
the workload. Earlier [guest scheduling](M2-T45-single-vp.md#s8-p10-movement-wake-and-runnable-time)
distinguishes ready and scheduled time on separate launches only.

Vista at 29.640 s. A 233.565 ms changed-scan gap, first B about
217 ms in. Moves 2258 to 2259 spaced 228.14 ms. Sleep spans
including rescheduling about 227.1 ms using nominal 2 GHz, next
SetWindowPos 2.46 ms. Difference between first VP samples at or
after the respective scan markers spans 230.4 ms, RunVP wall
173.5 ms, runtime 97.4 ms including 55.4 ms hypervisor, 12579 PM
exits, 13266 port exits total and IDE service 8.6 ms. Overlapping
counters. Similar magnitude to [P15](M2-T45-single-vp.md#s8-p15-vista-caller-and-host-cpu-attribution)
but this capture cannot prove a common caller. No evidence of a
233 ms GPU operation or an idle VP. Do not suppress time reads.

Retain existing scheduling. An earlier display-first wake trial
lost Win7 changes and increased key latency. Carry independent
input and complete resize to S5. Preserve tails and check the S3
candidate under NAT at joint verification. No timing improvement
claimed from reclassification.

## S4 disposition

P1 317caabac8, P2 b871a07185. Same P26 intervals, nearest ranks.
Within each changed scan interval take the first B/P up to F,
reset on every F. Exclude leading and trailing incomplete work.
3506 Win7 spans p50/p95 7.891/10.557 ms and 3408 Vista spans
7.210/9.249 meet the internal 10/13 ms limits. Both miss the
changed-scan p99 goal (33.457/33.574 vs 22 ms). One and twelve
intervals exceed 50 ms. Worst consecutive runs over 33.3 ms
are two and three. Do not credit these covered scans as visible
updates. [P8](M2-T45-single-vp.md#s8-p8-installed-graphics-pair)
remains the installed visible reference. A frame produced after
the composition deadline cannot be made current by earlier
submission of the previous frame. Keep the real wake and IRQ
order. S5 will check independent interaction, S7 clock accuracy
and S8 the release path. No production or media changes.

## S5 visible response and mode boundaries

Admission 0d785f3542. Single VP, ambient 150 percent, private
desktop, installed 1.18, Overlay, NAT and marker floppy. Both
parents matched T46 before and after. Host window DC samples,
not physical photons. Time X down to alternating center color.
Time ShowWindowAsync to exact client and all four corner marks,
alternating 1280 by 649 and 664 by 521 including first maximize.
Each row has 20 keys and 20 complete changes. Diagnostic builds
only. Nearest rank ms. Later trace adds input, flip and marker
events. Do not pool the two or take differences as savings.

| System and trace | Key p50/p95 | Resize p50/p95/max | ACK p50 | Hint p50 | Target scan p50 |
| --- | --- | --- | ---: | ---: | ---: |
| Win7 first | 29.43/30.75 | 319.65/682.33/791.56 | 4.23 | 4.27 | 53.71 |
| Vista first | 29.18/30.51 | 607.98/1454.03/1590.78 | 3.54 | 316.39 | 355.04 |
| Win7 marks | 27.43/28.41 | 293.21/724.08/786.08 | 5.45 | 5.49 | 55.02 |
| Vista marks | 27.41/29.91 | 622.03/854.78/1224.31 | 3.56 | 314.58 | 355.23 |

On marks the first target scan to all four internal marks took
232.73/314.86 and 264.81/481.22 ms p50/p95. From those marks to
window samples only 3.38/5.69 and 3.62/5.79 ms. Win7 viewport
receipt itself p95 407.21 ms. Vista explicitly cycles the monitor
even for an unchanged mode pair. Neither issue explains the entire
redraw. The initial pointer fixture assumed click parity despite
capture. Discard it. With a capture pulse both systems received
a second button down at Machine without a visible toggle within
two seconds. No pointer pass. Check click location independently.

In a dedicated marker run put the guest pointer inside its own
40 by 40 client, away from the sampled pixel, without SetCapture.
One capture pulse outside timing, then 20 down to visible color
transitions each. Win7 p50/p95/max 31.93/35.23/48.08 ms and
Vista 31.69/33.96/36.42 ms. No misses, p95 above 30 on both.
The original timeout is not evidence of lost hardware input.
Both exited normally and retained the T46 hashes. No production
credit for changing the target of the test.

## S5 monitor pair candidate

P2 76eec27045. A click reached Machine p95 0.68/0.49 ms
(Win7/Vista). First following VSync ACK median 13.47/13.77
and first Flip 15.63/15.98 ms. A following Flip can still
represent older content. The 300 ms inter-click delay is 18
refresh periods, so these samples do not cover random phase.
Do not bypass display synchronization.

With a committed viewport equal to the hint, cofunctional
enumeration previously omitted the reverse custom size even
while the monitor cache advertised it. Keep that size within
the existing two slots. Notify a known size on either DDI.
Invalidate on a new size and retain normal hotplug. No change
to the helper, event ABI, timing or saved preferences. Both
WDK builds passed allocation, mode and runtime checks. Transfer
compiled. The test checks both directions and invalidation on
a third size. This does not prove the T44 failure mechanism.

Vista SP2 1.19 Overlay install and reboot. All 20 exact changes,
including restore 12 at 287.401 ms. Complete p50/p95/max
337.86/735.01/1221.92 ms. First target scan 85.47/413.69 ms.
This is 284 ms less at median than marks, on separate boots.
The first port read now includes the DPC lookup and cannot
time delivery. First maximize 735.01 ms. Target scan to internal
marks 264.86/365.04 ms, worst 981.41 on change 17. Final host
observation 3.26/4.94 ms. Key p95 31.11 ms. Normal shutdown
and unchanged parent. Do not compare process CPU including
installation and manual prompt time with a cold launch.

Win7 SP1 1.19 Overlay install and reboot, 20 of 20.
Complete p50/p95/max 205.91/287.23/648.58 ms. First target
scan 37.08/71.36, first maximize alone 394.59 to target scan.
Internal completion after target 149.32/230.62, host observation
2.92/5.14. Key p95 30.06. Normal shutdown, unchanged parent.
Viewport p95 4.81 ms vs 407.21 in marks prevents crediting the
full difference to the driver. Keep both tails. No permanent
installation. No performance pass on input or complete redraw.

## S5 disposition

Retain P3 44db654e8d for the measured reduction in repeated
monitor refresh delays. No expansion of mode storage or exported
interfaces. S8 must recheck full screen, drag, older guests,
pointer and key across refresh phases, and complete repaint.
Keep the 200 and 30 ms limits open. Verified 49 records in
t48-s5/records.json.gz (543864 bytes). Removed staging after
normal guest exits and parent checks. No release yet.

## S6 candidate lifecycle

Admission ee4e6f23dc. Current S3 Ninja x64 RunOS module and
published launcher in scratch. One cold Overlay each, one VP,
2 GiB, NAT, no floppy or optical drive, 664 by 521, ambient
DPI and private desktop. PCscsi on NT5 and LSI on NT6. T46
parent hashes matched before and after. Observed first menu
change after Ctrl+Esc, checked each confirmation image. Seconds
from process creation, except final two columns from X. X at
taskbar plus 20 seconds. Process CPU includes every thread.

| Guest | Taskbar | Start | X | Exit elapsed | Exit CPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vista SP2 | 17.783 | 18.409 | 37.784 | 6.124 | 2.500 |
| Win7 SP1 | 14.919 | 15.542 | 34.933 | 3.608 | 1.969 |
| XP SP3 | 6.109 | 6.594 | 26.119 | 4.393 | 1.719 |
| 2000 SP2 | 17.272 | 17.772 | 37.286 | 0.547 | 0.484 |

Exit zero on all. Keep the known 2000 early exit excluded.
Versus T47's T46 records, menu delta in table order -1.989,
-0.830, -0.773, +0.077 s. Exit elapsed +0.248, -0.067,
+0.028 s excluding 2000. Single samples do not demonstrate
a sustainable change. T45 Vista 25.709 s not reproduced. Neither
CPU seconds nor an unmatched old run identifies the waiting
service. T45 status 5 execution and 7 limit are distinct. Keep
both failures and the existing integration deadlines.

## S6 restart

P2 5c00781158. Independent diagnostic boot, temporary FAT12
probe, same parents and host shape. In the guest enable the
current process shutdown privilege for ExitWindowsEx EWX_REBOOT.
Measure from the observer sending the request key after clock
sampling. Require disappearance of the taskbar then its return
and a fresh menu capture. Dismiss menu and request normal X at
bar plus five seconds. This measures restart through interactive
Start. It is not a reset API latency or a second cold sample.

The first XP helper had no visible mark and timed out. Preserved
the failure and added launch captures and setup time. The first
2000 helper region overlapped Getting Started. No valid stamp.
Both failed guests exited and matched parent hashes. Move the
probe above the obstruction and copy the full stamp once before
reading bits. No saved guest settings changed.

| Guest | Reboot to taskbar s | Reboot to Start s | Early X to exit s |
| --- | ---: | ---: | ---: |
| XP | 10.451 | 10.933 | 11.085 |
| 2000 | 17.510 | 18.016 | 5.385 |
| Vista SP2 | 20.394 | 20.970 | 6.974 |
| Win7 SP1 | 16.817 | 17.471 | 4.897 |

Verified the returned menus and normal host exits. Parent hashes
unchanged. Both NT5 early X samples differ from the no-media
case, with restart, media and delay all changed. Do not pool
them or use them to claim a regression or an improvement.

## S6 disposition

Candidate module SHA-256
41ed34626ac15cfba48b77eae3d224a2b1768c3eb0ec84c349695d163a9ad35b.
No proven product defect to change here. Keep historic status
5 and 7, Vista outlier and early X variation visible. Neither
a successful restart nor a cold boot rules those out. Preserve
the one-second gate. S7 reuses the guest QPC stamps and checks
the Machine control boundary. S8 owns formal qualification.
Verified 19 entries including failed runs in t48-s6/records.json.gz
(36675 bytes), then removed scratch.

## S7 clock bounds

Admission 2e9a837cdc. S6 before reboot, then one missing XP
bound only. Two bursts of six X requests 80 host seconds apart.
Each handler returns sequence, QPF, QPC, GetTickCount and XOR
in a visual stamp. Require sequence and checksum. Host QPC
brackets each guest counter read from request to observed stamp.
For each of 36 cross-burst pairs divide guest seconds by the
longest and shortest possible elapsed host times. Intersect
bounds under a constant-rate model. Midpoint column is median
of the 36 midpoint-based estimates, not independent replicates.
These bounds apply to the sampled intervals, not every instant.

| x86 | QPF Hz | Lower % | Midpoint % | Upper % | Tick ms first to last |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2000 | 3579545 | -0.01943 | -0.00085 | +0.01237 | 80686 |
| XP pixel reader | 3579545 | -0.11485 | -0.00659 | +0.11657 | 81267 |
| XP rectangle reader | 3579545 | -0.01808 | +0.00031 | +0.01371 | 80626 |
| Vista | 3579545 | -0.05692 | -0.01620 | +0.03895 | 81172 |
| 7 | 1950263 | -0.09967 | -0.05347 | -0.01122 | 81282 |

The first XP observer was inconclusive. Repeat only the clock
question using S6's one-copy reader. Normal shutdown, same
parent. Every guest has a bounded sample inside 0.1 percent.
Win7 near the limit. No extrapolation to other calibrations,
pause or sustained load. Do not infer the selected HAL source
from QPF alone or dismiss the T44 outlier.

## S7 disposition

Relinked current control-check objects and libraries in scratch,
private desktop, --qualify. Exit zero, 21 trials per mode including
first samples. Nearest rank ms, request to state observation.
Observer sleeps between checks, so this includes scheduling.

| Mode | Pause p50/p95/max | Resume p50/p95/max | Reset p95 | Stop p95 |
| --- | --- | --- | ---: | ---: |
| Busy | 14.182/18.043/18.482 | 15.115/16.001/19.105 | 548.385 | 9.249 |
| Masked HLT | 13.203/17.948/18.120 | 15.467/15.922/15.955 | 531.704 | 10.943 |

No paused advance. Preserve T45
[clock ratios](M2-T45-single-vp.md#s4-p10-partition-and-board-clocks)
and [interrupt delivery](M2-T45-single-vp.md#s5-p5-display-completion-pic-masking-and-reset)
as historical evidence. Core checks the active deadline under lock.
Machine also requests return to the device loop. Counts do not
establish redundant wakes. The [write slice](M1-T25-native.md#dma-deadline-repair)
requires a guest execution opportunity and the earlier
[direct observer](M2-T45-single-vp.md#s7-p7-timer-dispatch-and-disposition)
was also late. Keep deadlines and HLT. Neither the idle nor write
deficit is solved. Seven records in t48-s7/records.json.gz (11829
bytes) verified before cleanup. No product change or release.

## S8 publication

P1 3552bdb182. One full Windows delivery from the accepted
T47 publication. Isolated test desktops. Run
run-c99398ff-2334-40c3-a4f8-2d50b7f3c04c, publication
run-ac773eb2-7c98-445b-a458-53bbf6a41956. 273.131 s elapsed,
114.832 build, 0.297 publication and 144.361 tests. L1
458/458, L2 108/108, L3 110/110 and one gate. Total 677
including one same-run link proof. Build, publication and
test use the same checkout. First commit command split a
quoted subject, refused before commit. Reused the reviewed
tree. Nine PC modules P2 5aea533b71 and RunOS P3 f92f3b1f45
fast-forwarded separately. Accepted receipt
run-c8bb2875-113b-4375-85d3-09ee6096e577. Remote verified
f92f3b1f45166d43eded662b2d82dd919f7951eb. Release RunOS SHA-256
9369a1c8a9792d4d415993c68ea144e91db2a8f761d65a2d828abc2da2f613e1.
From T47 through P3 the RunOS source tree changed five files
+42/-8, all src and test 23 files +385/-81 including manifests.

Same VGA payload as S3. Read and fill verification clean,
433 blank samples. 131072 reads of 3DA at 631.34 ns, 256000
each aperture writes, compares and REP words at 618.21,
568.18 and 103.90 ns. Both scalar reads now beat the two
VBox observations. Keep scalar write and REP leads against
VBox. QEMU direct aperture semantics still differ. REP took
26.597 ms, about 6 ms slower than T47. Real REP is admitted
before the new CMP decoder. No continued operations at the
fill site in S3. Do not infer unchanged throughput from that
control flow or charge the whole difference to scalar decoding.

## S8 integrated screening

One unprimed run per system. Same [guest work](M2-T47-comparison.md#b-through-d-guest-screening)
and synthetic read-only DVD through the Windows device. Each
private desktop ran one VP, NAT, 2 GiB, 664 by 521 by 32, on
a 1280 by 720 logical desktop following 150 percent host scaling.
Installed drivers, not the WDDM candidate. Parent hashes matched
before and after each Overlay. Handle released, no owner mounts
changed. Every result passed XOR, integer, random memory and file
checks, 100 UDP replies and 4194304 TCP bytes. Normal exits. Same
units as T47. Last column instead uses the first host samples at
40 and 100 seconds from launch, before the guest test and with
media attached. This is not the S2 idle benchmark.

| Guest | Integer | First write | Random | Write | Read | DVD | UDP | TCP | CPU % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2000 | 361.55 | 3164.44 | 30.61 | 123.21 | 525.89 | 22.62 | 0.37 | 38.94 | 7.06 |
| XP | 322.93 | 2440.07 | 40.85 | 85.42 | 168.09 | 12.65 | 0.38 | 54.64 | 7.77 |
| Vista | 315.58 | 2397.11 | 34.96 | 67.87 | 345.44 | 624.52 | 0.52 | 26.35 | 26.54 |
| 7 | 353.27 | 2106.34 | 37.13 | 99.12 | 335.33 | 659.53 | 0.36 | 49.27 | 7.38 |

All four beat the T47 VBox integer, first write and random,
network throughput and both NT5 temporary file rows. Retain
the improved UDP results, Vista rounded to the VBox median.
XP first write and random now clear the QEMU sample but
integer trails by 8.5 percent. No claim about unsupported
QEMU rows. Both NT6 disks still trail VBox even though all four
NT6 read and write observations exceed the T47 RunOS screening.
XP optical still trails VBox. Keep the PCscsi fragment and
IRQ investigation separate from LSI.

XP hard disk read 168.09 versus T47 205.14 initial and 185.3
release. The first 16 MiB all took over 6 ms per MiB, the next
12 took 3.3 to 4.2 each, the last four 6.4 to 8.9. The prior
release had a slow first six. Mixed windows explain the mean
difference arithmetically but not the cause. T47 diagnostics
134.7 to 188.8 are not matched controls.

Vista TCP MiB chunks 34.43/35.80/46.27/34.67 ms. Host listener
accepted the request through write callback in 3.51 ms. This
does not measure delivery to the guest. Slowest delta from the
first published sequence in S3 is the third chunk, not connection
setup. Keep the Vista and XP investigations open. No second
launch of a historical executable.

## S8 driver and input checks

Private desktop, 2 GiB, NAT, Overlay only. No parent changes.
WDK 7.14.1.19 candidate, standard RunWDM install and guest
restart, four corner marks needed. X key and pointer down to
center color, 20 each, delay varied by 13i mod 43 ms on top
of 150 or 280 ms. Maximize and restore 20 total. Nearest rank,
including first observation. Window DC, not photon timing.

| Guest | Key p50/p95 ms | Pointer p50/p95 ms | Resize p50/p95/max ms | Full screen in/out ms | Sizing up/down ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vista | 28.26/38.38 | 29.02/35.26 | 608.93/1257.12/1988.09 | 662.65/322.07 | 804.57/422.92 |
| Win7 | 27.40/34.57 | 26.75/37.22 | 226.97/654.10/774.28 | 906.73/234.86 | 774.37/374.85 |

664 by 521 to 1280 by 649, full screen 1280 by 720 and
sizing to 800 by 600 then back. Sizing includes four 45 ms
steps simulated with sizing messages and window geometry, not
a physical mouse drag. Vista first full screen attempt timed out
at 664 by 521. Posted modifiers did not set the window thread
keyboard state. Reused the actual integration chord, repeated
only the unfinished transitions in a fresh Overlay. Preserve
first6.log. All final geometry checks passed. The functional
fix does not guarantee the S5 timing improvement. Neither guest
meets key, pointer or repaint p95. Do not update installed images.

## S8 motion and attribution

[T45 P8](M2-T45-single-vp.md#s8-p8-installed-graphics-pair)
motion on the released module and installed 1.18. Private desktop,
isolated network, one VP, 664 by 521, 150 percent, two overlapping
windows. No new driver here. T46 observer. Sixty sparse key
responses before motion. DWM queries succeeded, composition on,
4560 attempts each. Corrected the temporary export call from 320
to all 464 rows. First invalid pixels 286697 and 286049 respectively,
after the measured prefix of 261184 bytes. Exclude damaged suffixes.
Pre-existing guest fixture macro redefinition warning, no production
change. Guest indices 480 to 4079. Host window DC sampled 7200
times over a separate 60 seconds. Same number of position and
pixel changes and zero position geometry failures.

| System | Frames / refreshes | Late | Changes/s | Host intervals p50/p95/p99/max ms | Above 33.3 / 50 | Jumps | CPU s | Key p95 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Win7 | 3607/3607 | 0 | 57.87 | 16.710/18.688/33.978/67.401 | 72/4 | 106 | 39.55 | 36.33 |
| Vista | 3605/3605 | 9 | 55.33 | 16.734/32.807/49.188/200.332 | 123/22 | 205 | 46.05 | 36.56 |

Maximum observer intervals 12.354 and 14.891 ms. Neither release
meets sustained rate, gap, long interval or key p95 goals. DWM
counters are not distinct visual frames. Using overall guest TSC
span per 76000 multimedia milliseconds, Vista move 3939 followed
the previous entry by about 193.13 ms. Accumulated time across
Sleep calls was 192.10 ms, next SetWindowPos 3.29 ms. Win7
move 1606 spacing 62.58 ms, accumulated Sleep 62.02 ms, next
call 0.62 ms. Includes descheduling, not proof of a single long
timer or host starvation. Largest host gap ended 57.952 and
18.826 seconds into observation on Vista and Win7. No exact
guest to host interval mapping. Normal exit, both parent hashes
matched. No severity inference from DWM late alone.

## S8 storage follow-up

Private diagnostic linked from the qualified x64 graph with
timestamped IDE transfer and final dump. XP Overlay without DVD,
earlier start and standalone payload. Full byte check, zero error,
unchanged parent. This cannot replace the integrated XP observation.
256 transfers in each direction, 32 MiB in order, no missing prefix.
Milliseconds from first kick to final service completion.

| Direction | Guest MiB/s | Span | Between | First grant | Grant to service | Controller | PRD |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Write | 92.35 | 345.753 | 141.502 | 5.589 | 165.244 | 27.159 | 6.259 |
| Read | 216.31 | 147.408 | 135.213 | n/a | 3.469 from kick | 3.944 | 4.782 |

91.7 percent of the read interval lies between requests.
The four 8 MiB quarters spent 31.79/37.84/32.58/33.00 ms
there. No persistent slow half in this diagnostic. Preserve the
real write opportunity before IRQ14. Eight timestamped 32000-word
REP passes on a separate synthetic boot sector measured 141.19,
104.51, 111.98, 112.18, 107.66, 109.91, 118.99 and 103.35
ns/word. Correct final contents. Not a single bad first pass.

## S8 cumulative review

Review from 4fb2320881 through f92f3b1f45. Open findings block
task acceptance even though functional publication passed.

1. Use the four integrated measurements above. Preserve S1 isolated
   compute checks, S2 idle, S3 controller spans, S4 frame supply,
   S5 mode transitions, S6 lifecycle and S7 clocks. No rerunning
   old builds. Separate first checks, diagnostics and release data.
2. Count decisions as below. The main complexity risk remains
   scalar_transfer. New conditions reject unsafe interruptible
   operations. The CMP and TEST checks admit only supported operand
   forms. The prefix logic validates the guest range and partial
   completion. Monitor enumeration retains a second accepted size
   only when distinct. Treat increases as a review cost.
3. No component split. Board owns routing and geometry, VHD owns
   backing and Overlay pages, WHP owns register commit, WDDM owns
   cofunctional mode sets. No new scheduler or thread.
4. Production +199/-66 and tests +186/-15 including manifests.
   Keep one scalar fallback for partial effects and Direct write
   failures. Reuse operand calculations, device readiness and mode
   slots. No second copy of the backlog or persistent host state.
5. Same component edges. Optional record transfer goes through
   existing HDC to Board media binding, supplied by RunOS. No
   shared import of a guest or product implementation. No new
   host link requirement.
6. HDC prefix and crossing, optical wake, real outputs, device
   flags, storage DMA and WDDM modes cover the respective owners.
   Shared CTest plan plus independent WDK checks. No duplicated
   functional delivery. Failed temporary probes retained separately.
7. Overlapping layer active seconds 47.965, 25.554 and 139.452
   plus gate 0.451. Only 144.361 s test wall. Reused existing
   build trees. Cold Overlay measurements serial. One corrected
   hotkey observer and one quoted subject retry without rebuild.
8. Compare both DMA orders, page boundaries, CHS and LBA,
   success and short completion, flags and direction, both NT6
   ABIs and reverse mode transitions. Legacy receivers keep their
   original media path. No direct mapping of a VGA latch aperture.

### S8 function scores

Source-level C decisions for both snapshots, all source branches
including conditional compilation, no macro expansion. One plus
if, loop, case, ternary and short circuit operations. Each function
counted once per file. Zero denotes absence. Sum of decisions over
affected definitions, not dynamic calls, production 337 to 392,
tests 275 to 330. Production peak 64 to 69. Test peak 195 to 195.

| Definition | Before | After |
| --- | ---: | ---: |
| `app_runos_addon_wddm_snapshot` | 9 | 14 |
| `app_runos_addon_wddm_reuse_monitor` | 5 | 5 |
| `app_runos_board_media_create` | 6 | 6 |
| `app_runos_storage_vhd_open` | 3 | 3 |
| `app_runos_storage_vhd_transfer` | 0 | 9 |
| `ibmpc_hardware_board_base_hdc_initialize` | 10 | 10 |
| `ibmpc_hardware_board_base_hdc_transfer` | 0 | 1 |
| `ibmpc_hardware_board_base_media_transfer_records` | 0 | 3 |
| `ibmpc_hardware_chips_hdc_dma_media` | 7 | 8 |
| `ibmpc_hardware_chips_hdc_resolve_sector` | 23 | 25 |
| `ibmpc_hardware_chips_hdc_load_sector` | 13 | 13 |
| `ibmpc_hardware_chips_hdc_store_sector` | 8 | 8 |
| `ibmpc_hardware_chips_hdc_advance_chs` | 8 | 8 |
| `ibmpc_hardware_chips_hdc_advance_lba` | 8 | 7 |
| `ibmpc_hardware_chips_hdc_complete_data_sector` | 4 | 0 |
| `ibmpc_hardware_chips_hdc_next_read_sector` | 6 | 6 |
| `ibmpc_hardware_chips_hdc_next_write_sector` | 5 | 5 |
| `ibmpc_hardware_chips_hdc_begin_write` | 2 | 2 |
| `ibmpc_hardware_chips_hdc_verify_sectors` | 5 | 5 |
| `ibmpc_hardware_chips_hdc_set_chs` | 0 | 1 |
| `ibmpc_hardware_chips_hdc_set_lba` | 0 | 2 |
| `ibmpc_hardware_chips_hdc_dma_prefix` | 0 | 14 |
| `ibmpc_hardware_chips_hdc_complete_data_sectors` | 0 | 4 |
| `ibmpc_hardware_chips_optical_command` | 20 | 21 |
| `ibmpc_hardware_chips_optical_scsi_write` | 11 | 12 |
| `ibmpc_hardware_chips_optical_scsi_service` | 17 | 16 |
| `ibmpc_hardware_chips_optical_dma_ready` | 0 | 2 |
| `x86_core_whp_memory_candidate` | 11 | 21 |
| `x86_core_whp_store_observe` | 42 | 44 |
| `x86_core_whp_commit_operand` | 14 | 12 |
| `x86_core_whp_route_memory` | 22 | 27 |
| `x86_core_whp_scalar_transfer` | 64 | 69 |
| `x86_core_whp_store_next` | 39 | 41 |
| `app_runos_test_addon_wddm_run` | 15 | 15 |
| test/app-runos/storage/vhd.c `main` | 10 | 10 |
| `app_runos_test_storage_dma` | 0 | 5 |
| `ibmpc_hardware_test_chips_hdc_fixture_query` | 5 | 6 |
| `ibmpc_hardware_test_chips_hdc_fixture_ext` | 11 | 24 |
| test/ibmpc-hardware/chips/hdc/hdc_taskfile_smoke.c `main` | 195 | 195 |
| `ibmpc_hardware_test_chips_hdc_prefix` | 0 | 5 |
| `ibmpc_hardware_test_chips_hdc_crossing` | 0 | 13 |
| test/ibmpc-hardware/chips/optical/transport_smoke.c `main` | 1 | 1 |
| `ibmpc_hardware_test_chips_optical_count_wake` | 0 | 1 |
| `ibmpc_hardware_test_chips_optical_check_scsi` | 0 | 14 |
| `x86_core_whp_test_real_outputs` | 31 | 31 |
| test/x86-core-whp/store_smoke.c `main` | 15 | 15 |
| `x86_core_whp_test_device_flags` | 0 | 9 |

## S8 network diagnostic

The first diagnostic compile lacked address.h. Restored the
include in scratch before launch. One Vista Overlay on the current
graph, same payload and one VP. Clean exit, parent digest unchanged.
100 replies, 4194304 bytes, guest 34.72 MiB/s, successive MiB
32.960/32.551/24.280/24.749 ms. Host write callback at 6.629 ms.
From the host request to 112.290 ms there were 2913 immediate
and 2913 accepted board frames with no buffered or dropped event.
2911 frames of 1494 bytes plus 1229 and 1343 less the 54 byte
headers exactly account for the payload. This is size accounting,
not per-flow packet identification. First arrival 5.356 ms,
largest gap among those arrivals 5.203 ms. The 118.644 ms gap
before the next 590 byte frame in the broad five second window
falls after the matching byte count. Do not charge it to the test.

Host handles at 40-70/70-100/100-110 s were 837-840/837-838/838-841,
last working set 2611613696 bytes. The short run cannot establish
long-term stability. Neither RX overflow nor a long board stall
explains this diagnostic. It did not reproduce the published third
MiB delay and does not supersede the 26.35 MiB/s release result.

## S8 disposition

Functional delivery passed and was published. Performance acceptance
held. Keep T48 open under the S8 stop condition. No T49 admission.
Retain the measured storage, wake and VGA improvements. The REP
difference from the prior release, XP read distribution and Vista TCP
variance still lack causal attribution. Resolve those three before
acceptance, separating device service, scheduling and guest work.
No historical executable was run. Preserve the S2-S7 residuals and
the missed S8 display and peer budgets. No GPU, guest or host speed
claim follows from the functional receipt.

Verified all 92 retained records after compression in
archive/t48-s8/records.json.gz under the temporary root, 3092044 bytes,
SHA-256 1f8aadab563814c8abee5a9c1a6c9790e51d998c273254589f7e6cf27c993537.
Removed only the owned S8 scratch tree after process exit and
verification (322 files, 179063862 bytes). All seven VHDs retained.

## S8 page boundary attribution

P5 0a3eddc0d7. The earlier S3 traces each have 128 native exits
and no continuation at 7cdd. No change of count explains the gap.
A guest page of REP stores retires before the next grant. The
grant can spend time preparing unrelated RAM via WHvAdviseGpaRange.
The same feature existed in T47. Which grants hit it depends on
population progress and timing. Historical rows have no per-grant
clock, so the exact historical difference cannot be reconstructed.

Four distinct engineering probes, current code only, same private
desktop and device workload. QPC outside the word loop. Each run
verified all eight ranges in host logs, 15 pages of 2048 words and
1280 words on the last page per range, values 8 down to 1, all
read and final fill checks clean. One overlay per probe, temporary
synthetic image only. Each adds a split or checks the fix. No
historical executable. Milliseconds for the eight passes together.

| Probe | Guest | Word loop | Commit | Between pages | Last VP calls | Population |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Loop boundaries | 28.770 | 15.317 | 0.021 | 13.397 | - | - |
| VP boundaries | 32.604 | 17.919 | 0.025 | 14.357 | 1.505 | - |
| Advice boundaries | 31.551 | 17.304 | 0.030 | 14.185 | 1.538 | 11.931 |
| One-grant deferral | 21.488 | 18.189 | 0.025 | 3.160 | 1.554 | 0.872 |

Last VP and population are subsets of the 127 gaps. Population
times cover the last prepare call per gap, including selection,
not device service or a cumulative nested fault counter. Earlier
entries in a gap can go unobserved. Guest and host clocks and edge
coverage differ. 106 observed preparations fell to eight, 105 to
one within a single instruction. A cancelled entry can consume
the deferral. Never suppress the hint until a specific IP returns.
No changes to demand faults, page checks, IRQ, restart, register
commit, timer budgets, mapping coverage or background worker count.
The existing population reset also clears the flag. The separate
diagnostic result 83.94 ns/word still exceeds the T47 best.

## S8 correction qualification

Verified base f92f3b1f45, production scope Class C x86-core-whp
and four x64 WHP receivers. NXVM, MyPC110, MyOB300 and RunOS.
No Soft or other App binary replacement. Same single-VP and host DPI.
Delivery run-43c09e6b-76bb-4da2-90b9-ce60bf57416e, 31.260 s build,
0.117 s publication run-730baf7a-fabd-49e5-8cb7-5671e52612a6.
First attempt 284.196 s. DOS qualification reset took 1636.067 ms
against 1000 while other VMs ran. File readback and reboot completed.
The timing overlaps other work but the cause is unproven. PC110
missed its first prompt at 7c4464e6. Unchanged installed images
and gates for continuation run-40635570-3e47-4d60-95b9-e0055756a061
(246.879 s). DOS passed. PC110 alone still failed. 640 by 480
capture with FF555555 across the first row. In-memory arithmetic
on columns 328 through 639 gives 76f61bdb for black instead, matching
[prior decoration evidence](../../nxvm/etc/evidence/t594-s70-capture.md).
No input, expected CRC, pixels, limits or tests modified. Keep
the [NXVM issue](../../nxvm/states/TODO.md) open.

The installed RunOS module
13d20ceabdb903a184c4be2cb0dd1ebcc9c4286dc378c164a3d178a11ab39b02
gave 561.96/611.68/585.45/68.25 ns for status/write/read/fill.
One launch, same T47 workload and quantities. 809 blank samples,
no errors, exit 0. Last host sample 2310 ms, 0.781 CPU seconds.
Fill fell from 26.597 to 17.472 ms, 34.3 percent lower, also below
the T47 pair. Scalar compare rose 3.0 percent from 568.18 but
retained its lead over VBox. No sustained rate inferred. Forty
verified records under archive/t48-s8-rep/records.json.gz,
139477 bytes, SHA-256
b78f1733c96c708dd8480be10b32f8b25a2bceeab08ba382d61983c02746148e.
Removed 110 owned scratch files, 28854093 bytes. No parent changes.

S8 quality addendum to the eight checks above. The changed Class C
helper consumes one bit of existing population state, with unchanged
layer direction, memory contract, fault handling and timer ownership.
It neither recognizes a guest nor repeats a decoded operation. Tests
cover deferral on a due hint and the independent future deadline. Reset
zero-initializes the complete population structure. prepare stays 13,
transfer_string 19, population_due 0 to 2, population_smoke main 6.
Cumulative tracked src 18 files +218/-71, test 8 +197/-16 with
manifests. Cumulative decision sums on the expanded affected set
367 to 423 and 280 to 335. No RunOS source growth from this repair.

T47 result-runos-1798878209586 and 1798878460597 used byte-identical
guest benchmark source to S8 P4. Elapsed guest QPC for the whole
payload versus P4 was 3974.2 to 3683.7 ms on XP and 1421.8 to
1223.3 ms on Vista. Within that interval XP file read took 172.7
then 190.4 ms and Vista TCP 111.8 then 151.8 ms. Neither combined
gain excuses those subtest differences. No independent rerun of
the old releases. Retain the affected attribution work.

Two further private continuations, identical inputs:
run-2a802a89-a722-479b-a7e2-53a5b1d08c81 in 293.595 s and
run-8f12f4e3-5bec-4d1d-aa12-46e8f2c11453 in 293.473 s.
Fresh reached the requested CRC. Cycle reached a1363b2c at
26901 and 26412 ms respectively, same as the historical pen
capture replay. Both failed the 235 s observation limit. On
the last continuation L1 10/10, L2 8/8, L3 40/41, gate 1/1.
No CRC substitution or waiver. These attempts did not qualify.

On the four failed runs all four stalled phases went from a
664 by 521 sample to 640 by 400 without a recorded 320 by 350
frame. Both successful fresh phases sampled 320 by 350 first.
This agrees with T594 but does not prove which resize or drawing
event selected the strip. One final isolated continuation with no
other diagnostic work during the entire test:
run-60a675a1-0a4d-4645-9823-b9dc58463791, 140.526 s. The unchanged
PC110 case passed in 130.365 s. The success log does not provide
the intermediate dimensions. No assertion that the race was fixed.
L1 10/10, L2 8/8, L3 41/41 and one gate across the chain. The
last run executed only PC110. The five attempts consumed 1258.669 s
in total, one build and one publication. Retain all failed attempts.
P6 Shared db8a7f374f, P7 NXVM 92e603be1a, P8 RunOS 4790b74f10,
normal pushes and verified master. Accepted receipt
run-6c8c1216-2226-4abf-a622-2b465ca512ed.

## S8 read gap attribution

Reused S8 XP pulse5 and the S3 NT6 pulse runs. Same 32 MiB
payload. Partition the interval from the previous matched DMA
completion to the next start by the next payload offset modulo
one MiB. Verified sequential coverage before assigning boundaries.

| System | Matched reads | Between MiB calls, ms | Within a MiB call, ms | Machine run in all gaps, ms | VP call bounds, ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| XP | 256 | 18.742 | 116.470 | unmeasured | unmeasured |
| Vista SP2 | 265 | 13.841 | 63.091 | 71.428 | 36.692 to 36.880 |
| Win7 SP1 | 261 | 9.694 | 60.317 | 65.316 | 35.431 to 35.666 |

XP had exactly eight 128 KiB reads per call. The 224 inner
intervals averaged 520 us and the other 31 averaged 605 us.
Moving directly between application calls cannot remove the
dominant interval. For each intersecting NT6 Machine slice,
bound VP wall time by its measured aggregate less the excluded
part of the slice (floor zero) and by the lesser of that aggregate
and the intersection. These are elapsed spans, not CPU usage.
Wait drain in the gaps accounts for 0.133 and 0.056 ms. The
next useful boundary is device completion through guest IRQ
service and the next command. Do not extrapolate NT6 to XP.

## S8 current receiver and DMA timing

P10 diagnostic only on b671dbabd8. One private Overlay per guest
with the original B workload, FAT12 launcher and synthetic optical
fixture. Current Ninja commands with local event probes, 10 MHz
host QPC. The first diagnostic generation failed before execution
on a substituted compiler command. Replaced by a literal callback.
No old executable or extra qualification. Normal exits, unchanged
parents, integer and random checks passed, both received 100 replies
and 4194304 TCP bytes. First marker enables recording partway into
write traffic. All read intervals and receive bursts fit in the ring.
These times include instrumentation and scheduling.

Vista TCP 45.15 MiB/s, successive MiB 27.573/21.895/20.701/18.039 ms.
From listener request to acceptance of the final data frame at the
virtual adapter, 86.133 ms. 2913 accepted frames above 500 bytes
minus 54 header bytes each account for the exact payload. No receive
backlog or drop in the interval. 2909 arrived inside the transmit
callback, four inside separate NAT service. All 781 transmit frames
were 54 bytes, one per CU resume. The event trace measures lengths,
not TCP flags. Receive boundaries per cumulative MiB after request
were 24.467/20.905/21.644/19.118 ms apart, packet granularity.
Port VP calls 11.992 ms, other VP calls 32.791 ms, residual 41.350 ms
including 5.595 ms in NAT service and 3.152 in transmit. No HLT wait.
XP TCP 47.16 MiB/s. No evidence for adding a faster socket poll or
removing the CU service boundary. This did not reproduce the released
Vista 26.35 MiB/s. The release has no matching per-exit trace, so
the cause of the historical third MiB delay remains open.

XP 167.05 MiB/s reads. The 256 matched 128 KiB reads span 191.077 ms,
179.725 ms between commands. Of this, 55.578 ms inside VP calls and
0.012 ms in optional population. In 253 ordered intervals from device
completion through IRQ vector 62 acknowledgement, ATA status read,
drive selection and next command, respective totals were 23.304,
29.747, 99.231 and 26.029 ms. Acknowledgement is not ISR entry.
Two 15 us grant clusters at 10.898 to 76.084 and 120.703 to 185.818 ms
fell between FIFO accesses. Gaps containing a grant up to 16 us
numbered 130, median 780.7 us, versus 125 others at 386.9 us.
The former contain 2468 returns to network service, 31.691 ms
before the call and 10.430 ms inside it. Do not count these spans
again or interpret them as pure socket cost.

### S8 isolated DMA classification

A separate XP Overlay instrumented the live board predicate at
heartbeat exit and traced each settle iteration and both wait drains.
Fixed a temporary generator quoting error before launch. The probe
uses D for the deadline flag here, so do not count it as a NIC drop.
No cross-thread callback writes to the trace. 603956 events, 256
ordered reads, 32 MiB, 158.42 MiB/s, normal exit, unchanged parent,
payload checks and network counts intact.

Within the 255 gaps, associate each grant with the last heartbeat
observation. Of 2883 grants up to 16 us, 2882 follow an isolated
floppy DMA deadline. This classification does not identify the
file the guest requested. 146 gaps containing such a deadline cost
139.713 ms total, median 818.2 us. The remaining 109 cost 49.539 ms,
median 385.9 us. Slow-group wall times include 27.101 ms between
46018 consecutive settlement iteration starts, 11.068 ms inside NAT,
6.172 ms arming the timer and selecting the device wait, 2.780 and
5.597 ms draining device and timer waits, 12.905 ms across 386
Machine runs without a traced VP call. These spans are disjoint,
not pure CPU costs. The condition varies within one boot. Do not
project one sample onto the release, or remove floppy service to
claim an IDE gain.

Review heartbeat.c, board_deadline.c and scheduler.c together.
Heartbeat observes a deadline, tests isolation, then bounded
advance observes again. Publication can select again after refresh
arbitration. Reuse only inside an unchanged scheduling decision.
Never cache across a byte, bus transition or interrupt. Leave XP
and Vista release attribution open. No change to time, fixture,
IRQ, production, qualification, or the accepted REP correction.

Verified 50 retained records in archive/t48-s8-io/records.json.gz,
6226700 bytes, SHA-256
995295c3646c5276041446eadbbda8d50a3f003123257b8422ad461d90796def.
Removed 116 owned scratch files, 81833974 bytes, after normal exit.

## S8 bounded publication trial

P10 220304a7eb. Private diagnostic, no production change. Tested
whether one deadline selection inside bounded time publication can
serve the initial scheduler step too. Kept separate refresh arbitration,
each device advance and every new selection after a state change.
Temporary harness failures were a duplicate script binding, a missing
fixture include path and a missing UUID link library for the read-only
mount utility. Corrected before launch. The current x64 Soft scheduler
fixture with an extra single-query assertion on a five-tick advance
to the clock limit passed SCHEDULER:OK.

One XP Overlay, B, same DVD and network workload. No old binary.
Parent hash unchanged, clean exit at 117.582 s, 100 replies,
4194304 TCP bytes, integer and memory checks passed. 773970 records.
All 256 ordered 128 KiB reads matched. The 32 MiB read took 234.540 ms
(136.44 MiB/s) including gaps with 64947 avoided multi-tick lookups.
Write 88.67, DVD 13.96, TCP 53.67 MiB/s. Additional per-step recording
and changing floppy traffic preclude a release comparison.

| XP diagnostic | P10 isolation | Trial |
| --- | ---: | ---: |
| IRQ vector 54 acknowledgements during reads | 5 | 7 |
| FIFO reads plus writes | 29 | 86 |
| Gaps without short grants, count / ms | 109 / 49.539 | 84 / 40.961 |
| Gaps with short grants, count / ms | 146 / 139.713 | 171 / 180.185 |
| Of these, 20 or more short grants, count / ms | 68 / 78.139 | 95 / 119.126 |
| Consecutive settle starts in slow gaps, p50 / p95 us | 0.5 / 0.9 | 0.5 / 0.9 |

The high-count group grew by 40.987 ms, exceeding the 32.571 ms
increase across the complete DMA span. Counts vary and the probes
differ. Do not infer that a query costs zero, or that skipping it
caused the change. Reject the candidate. No demonstrated improvement
to offset a shared scheduler change (manual score 14 to 19 for
advance, 13 to 10 for publication and 9 to 10 for bounded advance).

## S8 XP optical dispatch

The P10 bench and isolation traces contain the optical phase after
the IDE test. Between the first and last native port exits in the
controller range C000h through C05Fh, 2363.092 and 2373.373 ms.
Following a C000h write, 480.4 and 494.7 ms in aggregate until the
next VP call. C054h reads 323.1 and 319.5 ms, 21h writes 305.3 and
303.4 ms. These broad intervals can include a Machine return.
Do not assign them to the device handlers.

One fresh XP Overlay with the current scheduler and original B.
An indentation warning stopped the instrumented build. Separated
the timestamp from the conditional, kept strict flags. Normal exit
117.595 s, parent unchanged. 1326058 records, payload passed,
100 replies, 4194304 TCP bytes. XP read 167.16 MiB/s, DVD 12.47.
Controller span 2567.745 ms. 80815 native port exits, 10041
interrupt windows, 13 other returns. VP calls ending at a port
755.2 ms, others 97.9 ms. Adjacent timestamps around the native
completion handler 37.7 ms. A successful continuation may perform
a different operation on a different port than the original exit.

| Continuation result | Increase in priced walk count | Calls | Elapsed ms |
| --- | --- | ---: | ---: |
| Completed | 0 | 83124 | 138.426 |
| Completed | 1 | 28481 | 248.319 |
| Completed | At least 2 | 22719 | 660.188 |
| Stopped | 0 | 2537 | 0.902 |
| Stopped | At least 2 | 2567 | 104.431 |

Pair each store-next entry and result including the one with a
nested device event. Use differences within a grant and reset at
full allowance. The count is the policy input, not all WHP calls.
All 134324 completed transfers contributed real work. Eliminating
stopped probes alone could not close the 26.13 MiB/s comparison.
Preserve T45's whole-grant guard and do not extrapolate from
software time to the cost of returning to hardware.

### S8 optical translation cost

One further XP Overlay on current code isolates the priced
WHvTranslateGva call inside the proof, recording the requested
linear frame, access flags, visible leaf size and return status.
No guest page contents. Strict build, normal exit at 118.562 s,
unchanged parent. 1771575 events, no overflow, guest data checks
passed, 100 replies and 4194304 TCP bytes. Same synthetic DVD.
Guest 12.68 MiB/s. Within 2525.817 ms between the first and last
controller port exits, 121858 calls took 895.628 ms (35.46%).
Median 6.8 us, p95 9.1, p99 15.6, max 395. Includes dispatch,
sampling and host scheduling. Separate diagnostic, not additive
with the preceding one.

| Visible PAE leaf | Request | Successful calls | Elapsed ms |
| --- | --- | ---: | ---: |
| 4 KiB | Execute | 36971 | 272.584 |
| 4 KiB | Read and write | 26014 | 190.599 |
| 4 KiB | Read | 344 | 2.523 |
| 2 MiB | Execute | 35817 | 265.232 |
| 2 MiB | Read and write | 22712 | 164.690 |

Reset the comparison at each full grant. No repeat at the same
4 KiB frame with prior matching rights. 4894 read/write then execute,
343 execute then read and 96 execute then read/write revisits need
different permissions. Never infer execute permission from data access.
7070 data and 102 execute requests cost 51.860 ms at different frames
inside apparently common large mappings with matching rights. A WHP
translation of one address proves neither the leaf size nor the hidden
PAE root used for its neighbor. Do not extend the cache to 2 MiB.
Retain the current permission checks. Evaluate explicit combined rights
only where the cost of narrower fallback and a genuine mixed-use page
can be measured. Even zero translation time alone would leave 1630 ms
in this sample against the peer's roughly 1225 ms for 32 MiB.
This arithmetic is not a speed forecast.

Verified 65 retained records in archive/t48-s8-cost/records.json.gz,
19622150 bytes, SHA-256
c8a028769de8ed8c4545621712a35348a9f7b51001369b222b0cd73176f5baa3.
Removed 148 owned scratch files, 127453539 bytes, after normal exits.
No production edits, new release, historical control or acceptance.

## S8 combined access trial

P11 regrouped by exact 4 KiB frame within each grant has 4895
read/write to execute pairs. One is in a large mapping outside
the 4894 small-leaf pairs. All mixed directions together cost
39.491 ms of translation calls. One small frame contributed
36.970 ms. Do not identify guest pages by address in production.

Separate local WHP partition, 32-bit PAE with WP and NXE, one VP.
Checked masks 1 through 7 against RWX, RX, RW with NX, R with NX
and absent pages. All 35 results matched the required permissions
and each successful translation returned the exact GPA and offset.
This checks the host API, not the whole continuation path.

Scratch XP candidate requested explicit combined read/write/execute
on eligible dirty writable small PAE pages without NX in the scalar
port path. Retried the requested single right on rejection. Secondary
fetch required the same linear frame, granted execute, unchanged
walk and normal pending-write checks. No cross-grant authority.
Restored the missing instrumented IDE source to the scratch build
before launch. One fresh private Overlay, same B, normal exit at
118.587 s, parent hash unchanged. Payload checks passed, 100 echoes,
4194304 TCP bytes. 1764935 events. Exclude four network pending
markers with value 2 from the 9563 Y markers. All 9559 remaining
reuse events identify the same aligned frame.

| XP optical diagnostic | P11 walk trace | Trial |
| --- | ---: | ---: |
| DVD MiB/s | 12.68 | 11.97 |
| Controller span ms | 2525.817 | 2734.685 |
| Native port exits | 78121 | 49231 |
| WHP translations | 121858 | 157541 |
| Translation interval sum ms | 895.628 | 1165.534 |
| Native C054h reads | 10661 | 10496 |
| Full grants following those reads | 4107 | 7895 |
| Translation calls following those reads | 39761 | 70278 |

Assign grants and calls to the most recent native I/O until the
next native I/O. This is context, not device-handler time. All
17089 combined calls succeeded. There was no denial storm. Each
avoided translation also removes 64 work units from continuation
pricing. The mix shifted toward more software execution even though
the native C054h count barely changed. Separate samples cannot
isolate how much of that shift was induced by pricing. Reject the
candidate. Do not assign a saving to fewer native exits or raise
the software budget on this evidence. No production or release
change. The XP and Vista holds remain open.

Verified 27 records in archive/t48-s8-access/records.json.gz,
9079552 bytes, SHA-256
854381eee38adcb304e787fbecf33c2798a8e3ac4c3f2a7a97163db4a5a227e5.
Removed 56 owned scratch files totaling 72605374 bytes.

## S8 controller status and continuation pricing

P11 walk trace, same native instruction and port C054h. The first
continuation after that read averaged 40.4 us, including about five
walks. The 1459 unsuccessful seventh probes averaged 20.2 us.
On 1C000h in the trace (write flag plus C000h), the first three
averaged 32.1, 1.0 and 0.7 us. Most repeated adjacent C054h grant
shapes were six transactions, seven translations and 104 steps.
552 units vs a budget of 576 leaves little margin.

P13 XP private Overlay, same B and synthetic DVD. Kept P11 walk
markers and added actual software ports and C054h read results.
The first generated instrumentation had a replacement error caught
by GCC, fixed before launch. DMA status bit 3 denotes exhausted
work count and bit 4 reflects the chip cause. The read clears
status and updates the interrupt. Never elide it or reuse its value.
Group the first grant after a native status read by its result.
Count cost through the final success or failed search, with nested
markers, excluding gaps between calls. Over budget means steps plus
64 times translations exceeded 96 times completed transfers. It
does not imply that all the time was avoidable or that the origin
actually backed off.

| Status | Native reads | Grants | Transfers | Over budget | ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 18h | 8192 | 2700 | 18308 | 602 | 209.8 |
| 10h | 1737 | 843 | 4528 | 843 | 103.8 |
| 00h | 634 | 46 | 568 | 26 | 12.2 |

Trial in scratch only. Defer protected scalar read history selection
until actual retirement and include the returned low byte in the
existing two-way key. No port or OS policy. Same transfer semantics.
10h fell to 584 grants, 70.9 ms, all over budget. But 18h grew to
6491 grants, 598.9 ms, 1778 over budget. 00h grew to 581 grants,
113.1 ms. Isolating expensive reads also removed throttling of
the more frequent completions. Reject the trial.

| Diagnostic | Status attribution | Split history |
| --- | ---: | ---: |
| Read MiB/s, disk / optical | 153.57 / 13.04 | 184.01 / 11.74 |
| Controller span ms | 2453.906 | 2762.423 |
| Native ports / software ports | 81434 / 134263 | 54722 / 160723 |
| Controller ports / 18h reads | 145449 / 8192 | 145481 / 8192 |
| VP calls ending in port ms | 732.570 | 513.392 |
| Continuation ms | 1111.849 | 1607.611 |
| Included translations / ms | 118865 / 844.572 | 167677 / 1218.488 |

Both parent digests stable, checks passed, 100 echoes and 4194304
TCP bytes each. Exit 0 at 117.606 and 117.625 s. No prior executable.
Differences include host variation and instrumentation. No production
change or claim of disk recovery.

Between successive 18h markers in the attribution run, 7444 of
8191 intervals had 21 port operations including the ending read.
5079 without immediate continuation had median 204.2 us, 2365
with it 213.9 us. For 92 operations the corresponding 232 and
247 samples had medians 1041.9 and 1190.6 us. These are observed
groups, not assigned controls. In the trial even the 21-operation
group without immediate continuation averaged 13.11 translations
instead of 8.85. History at other origins matters too. The peer
26.13 MiB/s would allow roughly 149.5 us per 4 KiB on average,
including longer intervals. Investigate the transaction structure
and interrupt boundaries before adding more history or changing
global weights. Keep P12, XP read and Vista TCP dispositions.

Verified 47 retained records in archive/t48-s8-status/records.json.gz,
20672368 bytes, SHA-256
92bcf1da86f298f092ec22cf7199cb0f3e17cf51e0d00f9e83e3378674c91a59.
Removed 101 owned scratch files, 118877930 bytes.

## S8 controller and network boundaries

Reconstructed the P13 attribution trace (not the rejected split).
Take successive 18h status observations as endpoints. Include both
native and software ports. Group by exact ordered direction and port,
intervening C054h results, non-port VP return codes and acknowledged
vectors. No inference about data written to the command FIFO. Total
8191 intervals spanning 2448.558 ms, 68 sequences, median 209.7 us,
p95 1073.2 us. The endpoints exclude 5.348 ms of the wider port span.

| Sequence | Intervals | Aggregate ms | Median us | p95 us | Vector 53 acknowledgments per interval |
| --- | ---: | ---: | ---: | ---: | ---: |
| 21 ports | 7444 | 1682.011 | 207.1 | 308.2 | 1 |
| 92 ports | 479 | 567.761 | 1128.0 | 1578.9 | 4 |

The first reads C010h, C018h, C014h, then C04Ch twice. It writes
the chip count, command and DMA registers, masks through 21h/A1h,
returns through an interrupt window, acknowledges vector 53 and
visits the PIC before reading C054h. The longer sequence also
observes 10h twice, zero four times and 10h again, with two FIFO
reads and eleven FIFO writes including ten consecutive writes.
Consistent with status, message and new command processing.
Do not equate a status access to a command or collapse the two
work-count reads. Each C054h read clears DMA status and updates
the interrupt. The guest still owns the next DMA address and count.

| Mean us per interval, disjoint adjacent marks | 21 | 92 |
| --- | ---: | ---: |
| RunVP | 79.30 | 348.49 |
| WHP translation | 79.75 | 396.33 |
| Native completion to continuation entry | 8.42 | 43.96 |
| Into / out of vector acknowledgment | 7.41 / 6.33 | 34.59 / 27.12 |
| Machine return to NAT / NAT | 2.50 / 4.35 | 5.45 / 13.05 |
| Remaining | 37.91 | 316.32 |

These are elapsed intervals. The P/p pair is NAT service, not
optical DMA. The acknowledgment brackets can include live state
reads, pending injection and dispatch. Native LAPIC halt suspension
and pending events still require correct handling. Even the sum of
VP calls and translation alone in the common sequence exceeds the
149.5 us mean budget. The long sequence represents 5.85 percent of
intervals and 23.19 percent of elapsed time. No optical gain from
omitting a required interrupt or assuming a larger DMA transaction.


### Vista receive intervals

New Vista SP2 private Overlay, single VP, same B fixture. Recorded
WHP memory exits, opcode, GVA validity, GPA, MOV translation edges
and fallback in addition to board and VP marks. The first launcher
timed out without the payload marker or a listener request. Normal
exit 203.901 s, unchanged parent, no throughput sample. Retry listener
initially missed its local address include before VM start. Supplied
the fixture include, allowed the Start search longer to settle and
captured the launch. Scratch observer warnings on unused legacy helpers
and indentation. Same instrumented DLL. Exit 0 at 115.692 s, parent
hash unchanged. 558508 events. Checked compute results, 100 replies
and 4194304 TCP bytes in 118.028 ms by guest clock, 33.89 MiB/s.

From host request to the 2913th accepted large frame, 115.732 ms.
All accepted large frame lengths minus 54 bytes sum to 4194304.
These are size and time associations, not decoded TCP headers.
2228 memory exits, all direct MOV with GVA validity clear. All
2228 explicit translations succeeded in 18.285 ms aggregate.
No MMIO SDK fallback. 781 byte loads and 773 byte stores at the
SCB command address alone cost 12.854 ms in translation. Do not
assume the decoded address maps to the exiting GPA. Separate
continuation probes issued 238 translations totaling 1.935 ms.

| MiB ending at board | Interval ms | Command resumes | PM reads | VP ending at PM ms |
| --- | ---: | ---: | ---: | ---: |
| 1 | 37.523 | 193 | 435 | 9.928 |
| 2 | 26.288 | 192 | 283 | 4.563 |
| 3 | 25.771 | 204 | 288 | 4.525 |
| 4 | 26.150 | 192 | 282 | 4.473 |

The first interval begins at the request. All 1288 native PM reads
shared one RIP. The VP interval includes execution before the read.
The guest's largest MiB took 40.970 ms. Do not subtract clocks.


Group each consecutive pair of accepted large frames by intervening
guest transmissions. Use the same event boundaries on the P10
diagnostic and this trace. No control run.

| Interval | Count each | P10 ms | P14 ms |
| --- | ---: | ---: | ---: |
| Request to first | 1 | 4.132 | 4.695 |
| Zero transmissions | 2791 | 2.780 | 3.139 |
| One transmission | 61 | 6.028 | 7.866 |
| Twelve transmissions | 60 | 73.192 | 100.033 |

The last group accounts for 26.841 of 29.599 ms difference. In
those 60 gaps PM returns increased from 719 to 1157 and their VP
intervals from 10.839 to 20.023 ms. VP calls ending at other ports
took 0.112 and 0.922 ms, remaining VP calls 26.997 and 32.827 ms
with 2069 and 2072 memory exits. Residual outside VP calls about
35.244 and 46.261 ms. The largest new gap from 12.928 to 21.316 ms
included seven IDE reads, 134 PM returns and 76 other port exits.
Those DMA reads spanned under 0.3 ms in aggregate from command
mark to completion. Do not attribute the full gap to DMA.

Investigate the twelve-send sequence using aggregate TCP flags,
acknowledged bytes, advertised window and CU service edges before
changing interrupt or NAT behavior. Packet length alone cannot
prove a window stall. The third MiB slowdown of the release remains
unattributed. No production changes, old executable or requalification.
Verified 38 records in archive/t48-s8-transport/records.json.gz,
4647545 bytes, SHA-256
e1c006cd94aa1d80479af1f903c97ca9b782efd19ea7cde5959f7907b2625c7c.
Removed 85 owned scratch files totaling 70013812 bytes.

## S8 Vista flow control

P15 follows eb84050a98. One private Vista SP2 Overlay with B,
one VP, NAT, same media and launcher as the successful P14 retry.
Scratch markers at guest transmit before slirp input and receive
descriptor completion. Follow only the local benchmark TCP flow.
Record relative positions, header lengths, flags and raw window,
not packet contents. No change to the device, TCP or guest policy.
Normal exit 117.721 s, unchanged parent, 576250 events, compute
checks passed, 100 echoes. Guest 4194304 bytes in 98.747 ms,
40.51 MiB/s. Host request through last board delivery 96.369 ms.
Intervals to successive MiB crossings 28.733, 20.210, 23.498 and
23.927 ms. These are packet boundaries, not application read times.

There were 2912 segments of 1440 bytes, one of 480 and one of 544.
Ordered relative positions cover 4194304 bytes exactly once. The
initial fixed-count cut at frame 2913 omitted the final 544 bytes.
Corrected the scratch analysis to end at the byte boundary and
rechecked the full flow. No backlog or drop marker. Keep P14's
independently checked byte sum. Frame count alone is not a valid
cross-run cutoff.

All 60 gaps with twelve guest transmissions have the same shape.
After a 63360 byte burst, eleven ACKs each advance 5760 bytes.
The raw advertised window shrinks by the same amount, from 64240
to 880. The twelfth ACK advances zero bytes and restores 64240.
All 720 packets carry ACK alone. No zero window. The client offered
scale 8. The probe did not parse peer options. Retain raw units
and do not assume negotiated scaling or infer the sender algorithm.

| Across 60 gaps | Sum ms | Median us | p95 us |
| --- | ---: | ---: | ---: |
| Last data to first ACK | 14.401 | 206.8 | 403.4 |
| First ACK to eleventh | 48.716 | 794.7 | 1104.9 |
| Eleventh to window update | 18.033 | 172.8 | 517.0 |
| Window update to next data | 0.189 | 1.9 | 6.0 |


These gaps total 81.339 ms. The middle ten ACK intervals include
600 CU resumes. Adjacent marks account for 16.59 ms in VP calls
ending outside port I/O, 8.76 ms ending at the PM timer, 8.67 ms
in MOV translations, 4.15 ms inside NAT polling, 2.55 ms from poll
return to Machine entry and 1.46 ms from Machine return to SCB
service. Elapsed spans include guest execution and scheduling.
All 60 next bursts began inside the transmit callback. Faster
polling after the window update cannot recover the preceding wait.
Preserve the real guest ACKs and receive window. Focus on the cost
per command and VP boundary before another socket-side experiment.

The 26.35 MiB/s release still exceeds T47 VBox Vista 23.79, but
falls short of the earlier RunOS 35.78. This trace isolates the
recurring burst mechanism. It cannot reconstruct why the release
third MiB took 46.27 ms. Keep the earlier performance hold, XP
read gap and P14 optical constraints. No production change,
historical control, new release or acceptance.

Verified 26 records in archive/t48-s8-ack/records.json.gz,
3838145 bytes, SHA-256
a80d23cba847f13ef8b0ef2ac434e62024bac15d0af79527d327d9dc388f8d09.
Removed 55 owned scratch files totaling 57604685 bytes.
