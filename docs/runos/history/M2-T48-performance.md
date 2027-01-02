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
