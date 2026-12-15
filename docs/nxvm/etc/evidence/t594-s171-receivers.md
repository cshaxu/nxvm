# T594 S171 PC admission review

MyOB300 and DSTN MyPC110 passed S171 functional qualification.
Use release_gates for deployment. Earlier candidates, open findings
and superseded scope decisions below are chronological evidence.
[Receiver requirements](../../proposals/m5-x86-execution-latency.md#s171-two-pc-receivers)
and [local run receipts](t594-s171-receivers.json).

## Cached Release qualification

The [receipts](t594-s171-receivers.json) under release_gates identify
each staged binary by name and SHA-256. Eight x86 builds and eleven
x64 builds used the cached GCC Release trees and refreshed counters.
For each selected profile, use the Ninja publication input and name
with PublishProduct.cmake under the ignored staging root. Verify native
links before copying. The isolated inventory passed all 19 names,
architectures and VP entry checks.

### Deployment

Source 6797ecee4 includes Shared 1fae33840. NXVM 6ab6fa6b3,
MyNES bab5d3df3 and MyRaidenII 27315155f contain 15, 2 and 2 EXEs.
All 19 Git blobs match the staged and deployed SHA-256 values.
Rechecked PE width, product banner, revision and INI. Only AT,
MyOB300 and MyPC110 WHP import WinHvPlatform and the VP run entry.
All 40 non-EXE files retained their pre-copy hashes. Deployed roots,
both specialized aggregates and all 16 manifests passed. No P57
source or test delta against 0a3df3fc1.

| Standard x64 product | Soft | WHP |
| --- | --- | --- |
| MyOB300 complete Main, cold/reset/restart frames | 64/125/186 | 67/130/195 |
| Separate Word Document1 frame | 82 | 122 |
| DSTN empty CMOS setup | Two Enter keys | Two Enter keys |
| DSTN saved CMOS, no keys | Three boots | Three boots |

Each MyOB300 complete desktop showed all eleven icons at region CRC
302f07c5. Word was visually checked separately. Each PC110 boot reached
Starting PC DOS and Digitizer (68a22286). The DOS raster varied only
at the blinking cursor. Both products passed pause, resume, normal exit
and input checks. See release_gates.desktop for per-run hashes. These
overlapping qualification runs cannot establish relative performance.

Both WHP links expose host ISA and x87. PC110 alone uses strict segment
reload and the bounded poll policy described below. Device events may
be observed at a different read. Soft keeps its historical timing.
S172 owns paired measurements and S173 owns final release acceptance.

| Check | x64 | x86 |
| --- | --- | --- |
| Repository unit tests | 735 passed | 729 passed |
| Direct compilation | 541 strict | 518 strict |
| External integration | 58 passed, no skips | Outside scope |
| MyRaidenII software | db1f73fa40511ae0 | db1f73fa40511ae0 |

The two selected-set startup probes sampled the digest at 2000000
instructions. Both product console checks passed. MyNES had twelve
x64 integrations. Independent WHP passed seven checks with the final
limit. Integration dependencies include the polling executable, both
DSTN products, CMOS and firmware tests. Inspect Ninja commands on a
freshly configured graph. Building the aggregate must not publish.

Run the three historical Soft x64 products with their original overlay
media and Standard speed. Use the full Setup prompt before Enter.
My5160 and My5170 advanced to the floppy settings and MyDeskPro386
to hard disk settings. All acknowledged pause twice around a resume,
exited normally and preserved media and input files. Default AT x64
Soft and WHP passed the A prompt, X echo, pause, resume, Y echo,
second pause and exit. Window captures matched byte for byte.
The Soft PC110 empty CMOS run and three_ms host run produced identical
Starting PC DOS and Digitizer PNGs. Equipment was 25h versus 27h,
with checksums 03BCh versus 03BEh. Use separate files.

### Implementation and reuse review

Against 297903355 use git diff --numstat plus line counts from git
ls-files --others --exclude-standard for src, test, CMakeLists.txt,
cmake and .gitignore. Exclude documentation and generated binaries.
There are 90 files, 3068 additions and 1024 deletions (net +2044).
Production src accounts for +1450/-567, tests +1539/-392. Core adds
922 net lines for SMI, state images, memory lending, bus and service
accounting. PC common code adds 96 and the Apps remove 135 net lines
through shared execution and the retirement of display switching.
Soft keeps instruction retirement and the existing timing ledgers.
The two external management formats require distinct save and return
paths. Neither adds a second processor. Full-page permission and
decode checks belong at mapping changes. Repeat detection on the
opted-in path uses one prior input site and one outstanding balance,
constant storage and work per exit.

Compare the last link commands from ninja -t commands for vm-0-5-0594,
myob300 and mypc110 and their -whp targets. The pairs share 39, 40
and 44 object/archive paths respectively, including the same entry
and Board. The linked provider, training status and execution data
differ. PC110 also selects the independent CMOS basename. No native
link contains a Soft CPU or FPU archive. Sweep service_poll_ticks,
service_reset, required_capabilities and strict_data_reload across
src and test. Only the PC110 host record requests polling. Inspect
previous_input and deferred_ticks for reset, injection, cancel, stop
and budget return. Other profiles keep their established clocks.

## PC110 service time source controls

Two separate series of six alternating pairs used Standard, DSTN,
a guest-created CMOS copy and disk overlays. Each series reversed
order on even pairs. Same entry object and device code throughout.
Record two PIT latches around at least 320 reads at 61h. Initial
probe development found earlier pairs with zero and two reads.
Discard those windows. Only diagnostic recording uses the firmware
locations. Count success only for an in-range delta followed by
69A7h. All four excessive deltas went to E997h and displayed 102.

| Series | Measured interval | Six hexadecimal PIT deltas | Pass |
| --- | --- | --- | --- |
| vpc3 | Whole executor QPC interval | 17FD 1CE1 1739 1A03 18FA 1AFA | 2/6 |
| vpc4 | WHP TotalRuntime100ns difference | 1680 1685 168C 1681 168F 168D | 6/6 |
| vpc6 | WHvRunVirtualProcessor QPC interval plus exit completion | 16CE 168F 16F0 172F 179A 181A | 6/6 |
| vpc7 | WHP runtime difference plus QPC exit completion | 168C 169B 168A 1697 1781 171E | 6/6 |

The host QPC frequency was 10 MHz. Read WHvProcessorCounterSetRuntime
before and after each full service sample outside the QPC interval.
Record TotalRuntime100ns and HypervisorRuntime100ns separately.
Never sum those fields. In vpc3-s6 the peak full interval was
287.7 us while the largest VP runtime difference was 21.7 us.
These are separate maxima. Samples cannot identify the source of
a host delay. The added counter queries affect the experiment.
Short loops provide no deployment or performance qualification.

The private vpc5 link removed port tracing and used one runtime query
per completed entry after a baseline at VP creation. It reached
Starting PC DOS and Digitizer at cumulative 57982/67937 ms,
126579/136504 ms and 194419/203604 ms across cold boot, reset and
restart. The three PNGs for each checkpoint matched. Pause, resume,
exit and input hashes passed. Exclude runtime alone from production.
The Base executor contract requires exit completion and excludes gaps
between calls. A VP counter by itself does not account for host-side
completion. The vpc7 sum also requires checking for overlapping time
and conversion on hosts with other QPC rates.

See service_sources in the [receipts](t594-s171-receivers.json).

The uninstrumented vpc8 executor retained only the two QPC spans of
vpc6. Cold boot reached Digitizer at 44528 ms. Following reset the
102 screen returned at 46093 ms. The probe ended with a failed
checkpoint and retained the original inputs. Discard the QPC-only
candidate despite its successful short series.

### Separate VP and completion intervals

The vpc9 control on this 10 MHz host added QPC completion to a single
VP runtime difference across consecutive exits. All three boots reached
Digitizer. A separate vpc10 run recorded the VP counter before entry,
after entry and after completion. Over 100000 entries it increased five
times between calls (1045 counts total, 322 maximum) and 1521 times
during completion (81449 counts total, 652 maximum). No backwards step.
A consecutive-exit difference charges work outside the VP interval and
can double count completion. Do not use that shortcut.

The vpc11 link samples VP runtime directly before and after whp_enter.
It converts QPC completion to 100 ns units with retained remainder and
publishes the combined duration through the Machine service clock.
Cold, reset and stop/start checkpoints use cumulative milliseconds.

| Private x64 Standard link | Starting PC DOS / Digitizer | Reset | Restart |
| --- | --- | --- | --- |
| vpc9 | 50415 / 60090 | 109213 / 118964 | 170225 / 180002 |
| vpc11 | 56696 / 67164 | 123663 / 134431 | 191298 / 201339 |

All twelve PNGs matched their vpc5 counterparts. The previous successful
DSTN bootcycle1 finished in 102768 ms. Retain the near doubling as a
performance concern. Service time, host load and query cost need separate
measurement. These are private controls with independent input copies.

The integrated candidate also queries counter availability during VP
creation. No new App policy or device timing change. Removed redundant
wrong-name and conflicting-cost requests from the AT lifecycle fixture.
Preserve real exact-policy and execution trace boundaries. Rebuilt the
three x64 WHP links. Eleven checks passed including both AT DOS lifecycle
runs, Board, provider links, native executor, management, cleanup and
PC110 admission. See service_sources.followup in the
[receipts](t594-s171-receivers.json). Qualification remains open.

### Explicit service clock selection

A whole-graph trial of separate intervals stalled at the MyOB300 screen
with all eleven icons and the drive indicator visible. Frame 63 at
47342 ms matched ob-word1 frame 52 byte for byte. Against the accepted
WHP desktop only 1707 pixels differed, inside x 550..592, y 430..475.
No further frame change before 280 seconds. Keep the failed checkpoint
and the original 302f07c5 target. No Enter was sent. Pause, resume,
exit and input hashes passed. The probe cannot establish the stall's
cause. See whole_graph_ob300 in the [receipts](t594-s171-receivers.json).

Keep whole-service QPC for AT and MyOB300. Only the PC110 service
record requests separate measurement. No CPU model selects the clock.
The first standalone run found a stale exact capability inventory.
Updating that inventory retained the equality check. Six WHP tests
passed with processor runtime used for the timed cancel, reset, NMI
and stop-clock cases. The ordinary transfer workload retains the full
interval. See optional_clock in the [receipts](t594-s171-receivers.json).

### PC110 bounded polling decision

The integrated separate-runtime link reached Digitizer at 63387 and
126579 ms then displayed 102 at 128511 ms on restart (frame 204).
The selectable version passed eleven receiver checks. With ordinary
service restored MyOB300 reached the original target at 43498 ms.
Enter opened Word with Document1 visible at frame 84. Three separate
boots matched the prior WHP reference at 42639, 85653 and 128406 ms.
The probe sent the power chord and verified pause, resume and exit.

A private PC110 trace of the selectable runtime link passed seven of
eight refresh windows. In vpc12-s8, the PIT delta was 1888h and E997h
followed. Of 1141 entries only one exceeded 15 us. At EA86h that read
of 61h used 414.0 us of VP time (including 3.7 us of hypervisor time)
and 0.7 us of completion. Retire the processor counter experiment.
It did not establish reliability and added substantial startup cost.

Return to full service measurement. In vpc13, defer excess above one
refresh period on repeated scalar input. Publish the balance at a
different exit. The three Digitizer frames matched at 33689, 69415 and
105545 ms. The outstanding balance peaked at 1562306 ticks (47.34 ms)
during the lifecycle. Discard this unbounded scheme.

For four alternating pairs inject 415 us of host work on the 128th
repeat at a scalar input site. Record all intervals between latches.
The bounded link allows at most 33000 ticks outstanding. Replay the
accounting identity per exit using prior balance plus measured ticks
equal to published ticks plus new balance. Every window ended at zero.

| Link | PIT deltas in hex | Published totals in ticks | Pass |
| --- | --- | --- | --- |
| vpc14 immediate | 1A78 18A7 19B2 1B97 | 186159 173547 181351 193083 | 0/4 |
| vpc15 bounded | 16BA 16D0 16C4 16AE | 159964 159892 159964 159618 | 4/4 |

On 2026-12-14 the owner approved bounded polling only for PC110
host service, subject to verification before publication. Keep the
original Soft clock and every checkpoint. See the [clock policy](../../design/ARCHITECTURE.md#pc-product-composition).
Production has no injected delay, firmware address, port filter or
counter substitution. The first Machine implementation settled within
each run, including the budget boundary. Seven standalone checks
passed including a real VP loop replaying a 14022-tick sample after
dispatch. Verify adjacent input sites, budget settlement, a 34000-tick
overrun, default behavior and the total. Eleven initial receiver tests
passed. See service_sources in the [receipts](t594-s171-receivers.json).

### PC110 polling across budgets

The first staged link reached both screens three times with existing
CMOS but displayed 102 at 1241 ms with empty CMOS. In eight separate
instrumented boots (vpc16), six had a repeat interval above 498 ticks
across a budget return. The largest advanced 4957 ticks on a 320-tick
sample with 380 ticks left. All eight passed the PIT check. This
demonstrates the accounting discontinuity, not the cause of that 102.

Carry the bounded balance across ordinary budget returns. Seven WHP
checks including stop drainage and thirteen receiver checks passed.
The staged x64 Release link (no PGO) reached Starting PC DOS at
54840 ms and Digitizer at 61921 ms from empty CMOS. Enter was sent
only at the two recognized firmware screens. Equipment byte 27h and
checksum 03BEh were present in the 128-byte result. A new process
used that exact file without Setup input.

| Standard boot | Starting PC DOS ms | Digitizer ms |
| --- | --- | --- |
| Start | 28397 | 35374 |
| Reset | 64909 | 71912 |
| Stop and start | 100007 | 107043 |

All three Digitizer images matched vpc5 frame 94 pixel for pixel.
Only the 24 cursor pixels differed from frame 73 on each DOS image.
Input hashes, isolation, profile disclosure, pause, resume and exit passed.

Seven of eight empty-CMOS vpc17 traces took the success branch. In
s4 a 38732-tick sample plus 19722 outstanding ticks exceeded the
one-millisecond limit. The resulting 58454-tick publication preceded
PIT delta 1EF0h and branch E997h (102). The other seven traces had
no repeat interval above 498. Keep qualification open. See
service_sources.poll_publication in the [receipts](t594-s171-receivers.json).

### PC110 overrun replay

Private VP links replayed the first 324 recorded service costs from
vpc17-s4 as long as the firmware kept reading at the same site. The
shared prefix matched for at least 320 reads in each run. Further
reads used measured time. Firmware, I/O results and PIT decisions
were live. The peak balance needed to maintain the 498-tick limit
over that prefix was 67257 ticks (2.038 ms). Only the scratch build
varied the maximum. See overrun_replays in the preceding receipts.

| Link | Limit ms | PIT deltas (hex) | Success branch |
| --- | --- | --- | --- |
| vpc18 | 1 | 1EDB 1F0A 1F14 | 0/3 |
| vpc19 | 2 | 2007 203D 2040 | 0/3 |
| vpc20 | 3 | 16B5 16C4 16D8 | 3/3 |

This isolates one burst. It does not establish a worst-case host
latency or qualify an uninstrumented release.

### Shared checks after budget carry

After the carry change, standalone Base 10, Soft 193 and x86-nxvm
222 passed per width. With the seven x64 WHP checks that makes 857.
The staged x64 MyOB300 WHP link reached 302f07c5 at 42480, 85555
and 127803 ms across start, reset and stop/start. The Window power
chord was sent. A separate process reached the same desktop at 38145 ms.
Window Enter at 38192 ms opened Microsoft Word. Visual inspection of
frame 89 confirmed Document1. The observation interval ended normally.
Both probes preserved inputs and passed pause, resume and exit. These
runs overlapped standalone work. Exclude them from S172 timing samples.
See ob300_recheck and common_recheck under service_sources.poll_publication.
No staged link replaced an asset.

### Three millisecond PC110 qualification

The owner delegated WHP compatibility decisions on 2026-12-14 and
reaffirmed the prescribed timing on Soft. Select a bounded 3 ms
balance for repeated input on PC110 host service. Keep the 1 ms VP
kick and the 498-tick publication quantum. No AT or MyOB300 opt-in.
Test 58454 ticks, an exact 99000-tick balance and one tick over.
The seven focused checks passed, including both firmware and CMOS pairs.

With no injected costs, twelve empty CMOS vpc21 traces reached 69A7h.
Deltas ranged from 16B0h to 1805h. In s11 a canceled entry after
EA86h settled the balance and broke adjacency. The following read
published 2129 ticks. Preserve that distinction from an uninterrupted
poll. This series does not guarantee tolerance of arbitrary host stalls.

The staged non-PGO Windows x64 product reached Starting PC DOS at
52458 ms and Digitizer at 59194 ms from empty CMOS after the two
recognized firmware pages. A separate process reused its 128-byte
CMOS without Enter. Three boots reached DOS at 26604, 61631 and
96131 ms and Digitizer at 32927, 68399 and 102812 ms. All Digitizer
pixels matched the earlier reference. DOS differed by 24, 0 and 24
blinking cursor pixels. Pause, resume, exit and input hashes passed.
These functional probes are excluded from the performance comparison.

The new service-resume test uses the original firmware suspend branch
in a working copy, as in the Soft receiver. The product loader keeps
its documented cold compatibility edit. The test uses the production
service binding, Machine and driver input. It observed 39333h and
a second wait of zero ticks, delivered F12 make and break, and
verified refresh release, return outside SMM at FDD11h and the
unchanged 512-byte SX image. Both service tests and eight additional
resume repetitions passed. No private provider calls are needed.

Both cached Release trees trained fresh counters for instructions
and memory and rebuilt the corresponding archives. See three_ms under
service_sources.poll_publication in the [receipts](t594-s171-receivers.json).

## MyOB300 staged product

The x64 Release graph now links myob300-whp with the same entry
object as Soft. Its versioned publication command checks the provider
and architecture. Run these checks and copy to build/t594-s171-pcs/stage-ob1
with the repository publisher. No PGO or assets replacement in this run.

The Standard window probe used the existing System Card and CMOS seed
with an overlay disk. Cold boot, reset and resume, then stop and start
reached the full Main group at cumulative 38475, 76826 and 116007 ms.
Frames 61, 123 and 190 were identical. Each differed from soft4 only
at x 416..639 on row zero. The last frame showed all eleven icons.
The probe sent the power chord. This alone cannot establish a firmware
power transition. In a separate run Enter at 33838 ms opened Microsoft
Word with Document1 visible in frame 87. Both runs paused, resumed,
exited normally and preserved input hashes. See ob300_staged_release
in the [receipts](t594-s171-receivers.json). No speed comparison.

## Owner scope revision

On 2026-12-14 the owner restricted WHP to default NXVM, MyOB300 and
DSTN MyPC110. S171 retains the latter two. Previous My5160, My5170 and
DeskPro hardware probes, recommendations and gates below are historical.
The former MyRaidenII V30 hardware requirement is also withdrawn.
Withdrawal grants no compatibility claim. Software timing, original
checkpoints and release pairs remain. Only the PC110 host profile has
the strict reload exception.

### Focused Core rerun

Remove synthetic unknown capability, zero rate, unaligned overlay,
missing callback and conflicting reset requests from the affected
tests. Exercise STOP_CLOCK once per supporting provider with its
actual configuration. Leave exact profile semantics, DMA isolation,
clock transition ordering and cleanup after partial acquisition under
test. No change to the production error contract from this cleanup.

Standalone Base passed 10 per width, Soft 193 per width and WHP six
on x64 including real VP execution. Count 412 total, excluding earlier
runs of the same suites. See focused_core_rerun in the
[receipts](t594-s171-receivers.json).

### Scope verification

Restored the three desktop machine links to their original Soft
providers. Removed the experimental 20-bit service reset and the
8088 and 80286 service conversions. The 24-bit reset remains for
MyOB300. Default AT and PC110 use the 32-bit reset. The shared
publisher and selected builds use the same product list.

Four WHP-enabled Release configurations exposed native candidates for
the two portables and a native desktop target only for default AT.
The five software-only x64 Release publication graphs contained no
WHP archive, platform import library or hardware output. MyNES used
no x86 Core. The others used Soft. These are Ninja command inventories,
not deployments. MyOB300 and PC110 service links are still candidates.

At the owner's request, replace artificial product-denial cases with
actual graph evidence and positive machine configurations. Retain
the PC110 exact-policy failure check for release ownership. The final
focused rerun passed 15 x64 checks including the native VP, Board,
AT lifecycle and PC110 composition, and three x86 checks covering
Board, composition and publication. See three_product_scope in the
[receipts](t594-s171-receivers.json). No shipped image changed.

## DSTN only product

The owner retired TFT after the paired controls recorded below. References
to the previous panel, its seed, and display switching are historical.
See [T581](../../history/M5-T581-pc110-vdisplay.md). The PC110 graph now
requires only the derived DSTN manifest, BIOS and font. Both providers
link the same generated assets without a CMOS seed. The monitor has no
display selector. A reset retains the same firmware and media, clears
audio and applies pending cards. The two execution profiles keep their
existing DSTN files. Preserve the original startup, FDC, power, clock,
lifecycle and artifact checks on DSTN. No release is implied.

### Fixed DSTN verification

Both x64 and x86 build graphs omit the retired manifest, selection
objects and display command. The x86 Soft, x64 Soft and x64 WHP images
each contain exactly one complete derived BIOS and one complete Kanji
font. A separate audit compared the retired BIOS and seed against the
previous pinned hashes and found neither image in any new executable.
Each executable names only its own DSTN CMOS file. No previous asset
is required to build or run the new products.

The x64 suite passed 20 tests in disjoint groups of four and sixteen.
The x86 suite passed 18. Both covered the derived BIOS read and fetch
routes, shadow reset, actual FDC reset and cold and resume handoffs.
Each Soft application rejected both removed display commands. The
process tests preserved malformed three-byte sentinels for the retired
panel and opposite execution profile, including the separate x64 WHP
case. Artifact identity and wrong-firmware rejection passed at both
widths in the build tree.

With no retired files staged, Standard WHP reached Starting PC DOS
at 28555 ms and Digitizer at 33391 ms. A second link omitted the cold
branch edit as in the original power test. Two waits at 39333h included
a zero-tick repeat, F12 at 8849 ms, four resets in all, identical
512-byte image and RSM at 3DBC8h to F000:DD11 with flags 0046h.
Starting PC DOS followed at 35064 ms and Digitizer at 41413 ms.
Both PNGs matched the full Soft reference. These two successes do
not resolve the intermittent 102. See fixed_dstn in the receipts.
The candidate delta from P1 across source, tests, build and ignore
files at this check was 75 tracked and eleven new paths, +2829/-940.
No published executables, INI, user CMOS or firmware inputs changed.

### Controls before display retirement

After the RAM and test-register changes, the standalone suites passed
856 cases (10 Base, 193 Soft and 222 family per width plus six WHP).
The earlier dual-display product suite passed 23 checks and the focused
cross-check passed 11 with overlap. The former TFT hardware tests are
not counted toward DSTN. See before_dstn.

Six alternating DSTN pairs compared the normal native port emulator
with a private shortcut for real-mode scalar byte I/O. Keep full
service accounting and the port completion contract in both. Normal
POST 4Ch deltas in hex were 1704, 16D1, 16D1, 1710, 1A2C and 17A2.
The shortcut returned 177F, 18F2, 178D, 194A, 1775 and 176B. One
normal and two experimental runs exceeded 1868h and went to E997h.
These early observations overlapped other work. Discard the shortcut
and make no performance claim. See pit_scalar_controls.

## Shared paths

The following five-model experiments predate the owner scope revision.
The additional reset path and provisional links were removed afterward.

The first generation check rejected the transitive software provider
on both IBM graphs and DeskPro. PC110 had the same direct dependency.
All four used the Machine interface during these controls. The final link selects
one provider. An immutable compatibility request must agree with the
resolved profile even when the binding uses DEFAULT. Preserve a declared
macro axis only at the exact rate. The legacy unit instruction cost can
be explicit or inherited. No interpretation of surcharges as service.

The public service reset field selects the first fetch only. The three
vectors are F000:FFF0 with hidden base FFFF0000h or 00FF0000h and
FFFF:0000 with base 000FFFF0h. Recreate the VP and its reset registers
on both Machine and processor reset. The PC AT facade maps the matching
high ROM when needed. XT uses the low mapping. This does not provide
a historical address bus for later accesses. The same Board test object
links both ways, checks rate and cost rejection and executes two resets
and PIT reads on each accepted axis. Standalone Machine tests exercise
all three windows including callback reset and HOLD.

The five product experiments use isolated, non-publishing x64 links
with the real machine preparation and a test-only fixed service request.
Original ROM, System Card and media remain external. Disk writes use
overlays. Console probes change display and resolve paths in private INI
copies. The private desktop probe copies the CMOS seed. Diagnostics
precede the fail-closed guard for management-dependent models. No test
link or probe script is a release input. No speed comparison is implied.

## Results in receiver order

1. MyOB300, 20 MHz. The System Card owns the reset alias at FF8000h.
   Both Standard runs reached Program Manager with eleven Main icons,
   region CRC 302f07c5, pause, resume and exit zero. A diagnostic wrapper
   supplied Ctrl and Alt on an O key event just before the board input
   handler. This tests the board chord, not host modifier delivery.
   Software accepted SMI assert and deassert, then notified management
   active and inactive. The VP returned UNSUPPORTED on assertion.
   The board consumed the key anyway. An inactive notification alone
   cannot distinguish RES3 from reset. The unmodified provider did not enter management mode.
   See [AMD management requirements](t589-s4-am386sxlv-management.md).
   The entry image, translated private cycles, ordinary UMOV data cycles
   and guest-edited RES3 return all require independent proof.
2. My5170, 8 MHz. DEFAULT resolved to 80286. Native POST reached
   F000:05C5 after HLT with IF clear. The ROM error path checks the
   refresh loop count against F600h and F9FDh. The later beep also reads
   port 61h. A separate counter between POST 11h and the first
   subsequent speaker programming recorded 1,047 loop reads. With
   CX starting at zero the acceptance window requires 1,539 to 2,560.
   CX observed after the beep at HLT is not the comparison value.
3. My5160, 4,772,727 Hz. DEFAULT resolved to 8088. One run reached
   256 KB OK and 601 with an F1 prompt. Two further probes showed
   101 and masked HLT at F000:E35D. A separate trace observed port 21h
   writes 00h, FFh and FEh. The last unmasks the timer after the PIC
   check, before the 22-iteration interrupt flag poll. No Setup
   on either IBM VP. Both x64 software controls advanced from the
   Setup welcome page with Enter to default settings, paused, resumed
   and exited zero. Preserve the existing
   [IBM timing findings](t594-s169-pages.md#xt-checkpoint).
4. MyDeskPro386, 16 MHz. The 80386 CR MOV decode request blocked
   composition before Core creation. Even independently of that check,
   separate Machine requests for 2 KiB memory page timing, prefetch
   reservations and CPU bus-ready gating returned UNSUPPORTED.
5. MyPC110, 33 MHz. The 80486SX service probe reached Core creation.
   VISIBLE_CACHE_OR_REAL_ADDRESS returned UNSUPPORTED. No VP boot on that request.
   Strict reload cannot silently replace it. SMI, stop clock, resume
   and both startup checkpoints remain unverified.

## DeskPro timing decision

On 2026-12-14 the owner explicitly retained exact page waits, prefetch
reservation and processor bus-ready gating for DeskPro. The independent
host ISA and x87 exception does not waive any of these requirements.
Keep the receiver blocked until the same original request is admitted
and all three behaviors are demonstrated. The two diagnostic variants
below are controls only. Preserve the Soft model and all device gates.
Other receivers proceed independently. S172 and final delivery remain
conditional on the entire matrix.

## Native visibility limit

The retired executor probe read guest bytes at 2000h and 2800h in the
orders AAB and ABA. Both compute 7 and store it at 0600h. With a
direct mapping each returns HLT on its first run, with no transfer exit.
The DeskPro needs different 2 KiB page transitions for these sequences.
The [mapping flags](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvmapgparange)
and [page dirtiness](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvquerygparangedirtybitmap)
do not supply the missing ordered reads. The
[VP exit interface](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvrunvirtualprocessor)
can surface inaccessible pages. Forcing all CPU accesses through software
would lose the direct mapping and still needs a separate proof of fetch
and prefetch behavior. This result applies to the tested direct path.

Do not substitute a fixed charge per exit, patch firmware, trigger on
a guest PC, drop an unsupported power event or reuse the preview as
production. None of these initial probes qualified a production product.
S172 and S173 remain gated.

## Management feasibility experiment

Six minimal guest tests on the same host at reset raised vector 6 at
IP 0104h for the 0F escapes 07, 10 through 13 (register operands) and
AA. Each handler stored 5AA5h and halted. This does not establish those
exceptions for other control register states.

An isolated build tested delivery after Main. It saved the live VP,
wrote the two AMD save spans, used the Board's translated 128 KiB
management window, entered the management vector and enabled a temporary
invalid-opcode intercept. The actual firmware reached 6080:0884
(physical 61084h), RES3 with ES:EDI addressing 60000h. The first probe
stopped at that exit by design. A second trial consumed the resulting
image, removed the intercept and restored F000:9B67 on the same VP.
The Board recorded active then inactive. Pause, resume and exit passed.
This is one entry and return from a real-mode idle site. It does not
qualify a protected-mode return, a modified save image, held interrupt,
bank switch, arbitrary UMOV, subsequent wake or failure cleanup. The
experiment used a temporary copy of the management window. Production
must preserve live route semantics, reconcile writes and verify release
on every partial acquisition. No new production SMI capability is claimed.

## MyOB300 live memory follow-up

The local candidate links one entry object twice. The service request
requires both host service and external SXLV SMI. A service-only request,
an instruction budget or a plan with no matching board provider fails.
Keep the public CPU image in processor_interface.h. The Soft corpus
check rejected an earlier CPU include from the Machine layer. It now
passes without a verifier exception.

The private translated bank at 60000h is live. Re-evaluate its identity
and size after exits. Enter through the high reset alias, save 122 words
without writing the CC..FF gap and intercept invalid opcode only while
active. Accept RES3 from the management handler with a supported image.
The hardware test switches banks via OUT, leaving UD2 in the old bank,
edits AX and the halt flag in the new image, then stores 5AA5h through
ordinary RAM after RES3. A forced first restore read error propagates
and destruction balances the active notification and releases storage.

The follow-up desktop probes used Standard speed, a copied CMOS
seed and private media. Screen2 and screen3 are unwrapped candidates.
Screen3 uses the repository desktop_probe.js with --standard --power-key
and --complete-crc 302f07c5. The fixture sends Ctrl+Alt+O to its own
child window on a private desktop after reaching the Main pixel check.
The receipt records message delivery only. No physical input claim.
Both candidates paused, resumed, exited zero and preserved input hashes.

Three diagnostic links add call observations around candidate objects.
The first supplies modifiers at Board input. The second (smm-4) records
the unmodified window event with mask 3 on make and break. The Board
accepted the switch, pulsed SMI high and low with status OK, entered
management and reached the firmware RES3 trap at 6080:0884. The return
operation completed with status OK and inactive state. In smm-5 two
window chords 4.5 seconds apart each reached the same firmware trap.
After each successful return the VP reported real mode at F000:9B67.
See the ordered events in the [receipts](t594-s171-receivers.json).
Separately, the synthetic guest loaded a GDT and 16-bit protected code
and data selectors. After RES3 its store confirmed PE remained set and
AX had the guest edit. A different run with UD2 rejected the instruction
without reading the return image. No general UMOV, suspend duration,
physical input, release lifecycle or full SXLV claim.

## IBM refresh sensitivity

The unchanged My5170 ROM starts CX at zero and decrements it in two
alternating port 61h loops for 256 iterations of BL. Count both read
sites up to the next different port. Separate these from the subsequent
speaker loop. On a busy host, an instrumented run measured 733 reads.
Of 202018 QPC counts at 10 MHz, VP calls used 77311 and the parity
synchronization interval used 103211 (51.1%). The remainder covers
preparation, timer drain, exit completion and instrumentation.

An isolated experiment remapped validated parity banks read-only after
32 clean exits and retried writes with dirty tracking enabled. It measured
2826 reads, outside the same acceptance range in the other direction.
Both halted at F000:05C5. Load and scheduling were uncontrolled. This
does not establish a speedup or a safe timing policy. No optimization
or device adjustment from this experiment is in the candidate.

## PC110 subsequent refusal

Two private diagnostic links retained the earlier strict-reload control
and offered aligned read-only pages through the selected provider after
checking CPU route resolution. Both got past FFFFF000h and F4000h and
stopped on a real-mode byte OUT at F000:DBDC to port 25h. Recording
the unmodified calls identified set_smi(false) returning UNSUPPORTED.
The Block 2 write in pc110_config.c updates SMI before stop clock.
There was no stop-clock call on this failure. Do not acknowledge a
deassertion on a processor with no corresponding signal path. PC110
requires its own management semantics, stop grant, resume and segment
reload evidence. The diagnostic loan did not test BIOS replacement or
shadow lifetime and is absent from the production build.

## Compatibility recommendations for the six PCs

The original descriptors remain authoritative for software. A separate
request defines a compatible CPU interface, not new device frequencies.
Gate by mandatory observations. Retain monotonic deadlines, A20, ROM and
bank selection, DMA ownership, interrupt order, reset, power controls and
all user-visible checkpoints. The release must reject any unsupported
mandatory feature before the guest runs. Never infer successful admission
from a boot screen or a matching checksum.

| Product | Sensitivity and source | Recommendation |
| --- | --- | --- |
| NXVM | Default machine_config.c, unit cost and unqualified axis. No D4 wait windows. | Keep the [qualified 8 MHz service profile](t594-s170-at.md). Repeat DOS A prompt and input. Count the extra reads during S172. No extra bus model. |
| MyOB300 | ob300_board.c, nominal 20 MHz, 64 kHz refresh observation, 60 Hz panel, KBC serial response, card remapping and power. | Prefer service execution with intact board clocks. Finish translated management cycles, save/restore and wake before publishing. Require Program Manager and the complete Main group separately. |
| My5170 | machine_config.c, nominal 8 MHz, port 61h bit 4 toggles every 64 ticks. IRQ1 unmask delay 120 ticks and KBC response 800 ticks. | Require repeatable refresh-loop counts, PIT and 8042 progress across different host loads. Bound CPU progress against device deadlines independently of exit handling overhead. Keep Setup and Enter. |
| My5160 | machine_config.c, 4,772,727 Hz and PIT divided by four. XT PPI, one PIC and one DMA controller. | Prioritize interrupt visibility during short compute loops. Check IRQ0, keyboard reset duration and FDC deadlines separately before Setup and Enter. A delay applied only at I/O exits cannot order a RAM poll. |
| MyDeskPro386 | machine_config.c and d4_memory.c, 16 MHz, page and port costs, prefetch, ready gating and parity. | Keep exact CPU cycle accounting per owner decision. Block the current direct path. Keep DMA waits, D4 refresh, failsafe, IOCHK, NMI, parity and limited A20. Independently test CR MOV decode and ROM descriptor accesses. Require Setup and Enter. |
| MyPC110 | pc110_plan.c and pc110_config.c, 33 MHz, 498 ticks per refresh toggle compared against PIT, VL82C420 and audio deadlines. | Retain the refresh relation. Test DSTN firmware, segment reload, SMI, stop clock and resume. Time Starting PC DOS separately from Digitizer. Use the separately approved strict service policy only with DSTN verified. The former dual-panel gate is archived above. |

Only DeskPro declares the CPU prefetch, page and ready-gate combination.
The IBM images directly constrain CPU progress relative to device events.
PC110 is a timing risk even before measuring POST. Its
[protected bootstrap](t576-s2-pc110-protected-unreal-data.md) also consumes
an all-zero descriptor with PE set. This is an execution rule independent
of timers. The existing pc110_firmware.c working-copy POST suspend
adjustment remains in effect where its byte condition matches. No new
firmware adjustment was introduced. The two supported BIOS variants need
separate cold and resume receipts.

## Separating fetch from timing

In two independent diagnostic variants, use strict reload on PC110
or omit the CR MOV quirk and CPU-only waits, page accounting, ready
gate and prefetch reservation on DeskPro. Keep device clocks and DMA
unchanged. Neither constitutes an approved production configuration.
Both admitted a Machine but the first run returned UNSUPPORTED.
In the exit trace both stopped at F000:FFF0, base FFFF0000h, on an
execute access to an unmapped FFFFF000h page. A second probe supplied
only that page, read and execute, from the public observational reset
view. Both resumed into low firmware and then stopped on a second
execute access. DeskPro reached F000:A5D5 with GPA FA000h. PC110
reached F000:44CE with GPA F4000h. Both were still in real mode.
A snapshot is an experimental control. It cannot track changing banks.

Review x86-core-base/machine/memory.c, x86_core_memory_map_page and
x86_core_memory_next_candidate. Prove complete, stable read and fetch
coverage before mapping any page. Do not bypass alias priority, shadow
switches, write observers or faulting parity. DeskPro firmware_map.c
installs overlapping compatibility views and D4 observes all writes.
PC110 pc110_firmware.c uses a reset overlay, replacement flash/shadow
routes and a CPU-only management range. Invalidation must cover bank
changes and firmware lifetime. A shared missing fetch does not establish
the same underlying route. The previous [DeskPro experiment](t594-s169-hardware.md)
also reached a descriptor write. No writable BIOS or address-triggered
workaround is justified. Re-test the original ROM and configuration
after mapping repair before attributing later failures to timing.

## Verification scope

Before the live memory changes, standalone checks passed 855 cases. On x64 and x86, 10 Base, 193 Soft
and 222 X86-NXVM each. Five additional WHP cases on x64. Both widths
rejected missing run, wrong return type and borrowed firmware destruction.
After removing the diagnostic overrides, six focused x64 checks passed
including both default AT lifecycles, both Board links and both Board
runs. That initial source and test review covered 19 paths, +148/-25.
The S171 implementation remains local pending receiver acceptance.
These are focused regressions. Product releases, the full release matrix
and the serial S172 performance study remain separate.

## Follow-up verification

An earlier local build, source and test diff spanned 43 paths, +921/-104,
including the four new files. The revised standalone set passed 856 cases. Each width ran 10 Base,
193 Soft and 222 X86-NXVM, with six additional WHP tests on x64.
The wrong signature, missing definition and borrowed handle controls
failed as intended on both widths. After adding protected mode and UD2,
the six WHP tests passed again. The normal product graph passed both
AT lifecycles, four Board checks and the MyOB300 Board test. A separate
15-case focused run includes overlapping Board coverage, management,
ownership, corpus and manifest checks. Both MyOB300 executable link
lines use the same main and card identity objects with one provider
each. The build ownership check and six affected manifests passed.

In screen3 the window showed Program Manager with an empty Main group
at frame 61 and eleven icons at frame 65. The final unwrapped x64
non-PGO candidates (screen4 and soft4) matched byte for byte in rows 80
through 439. The full PNGs differ in exactly 224 pixels at x 416..639
on row zero. This matches the location of the earlier [S154 difference](t594-s154-level.md).
The underlying guest surface was not captured separately. Retain the
difference without assigning a cause.
On the service candidate --launch-selected sent Enter to the selected
Word icon. Frame 93 showed Microsoft Word with Document1 open.
The software control used --power-key. Both paused and resumed before
clean exit. The two runs test different post-desktop actions under load.
Do not compare their durations. These runs do not replace S172.

## MyOB300 transaction and lifecycle checks

A negative control admitted DMA inside the SMI save callback. The
corrected provider claims the shared CPU transaction for each image
word and cancels it on failure. Six WHP tests passed again. Management
checks cover DMA exclusion during transfer and successful DMA afterward,
including failed save at word 103 and failed restore. A save error or
misaligned window faults before handler execution. Cold reset withdraws
the abandoned view and reaches ordinary HLT. The normal graph passed
16 focused cases including default AT service lifecycle, plus five
Board and management cases with one overlap. The local build, source
and test delta at this point covers 43 paths, +1005/-109.

The same diagnostic object wrapped product startup after the real
MyOB300 main selected its binding. For each provider, load the staged
INI and count releases around the actual prepare callback. Compose,
check Am386SXLV, no configured FPU and service indication, then destroy.
Reject the opposite request, missing SMI, rate plus one, 80386, wrong
machine name and missing host service. Each rejection returned
UNSUPPORTED with empty machine, destroy and context fields. Repeat the
valid composition. All sixteen cases released their profile once.
These are factory checks. They do not exercise worker startup failure.

Run desktop_probe.js with --standard --lifecycle --complete-crc 302f07c5
and --power-key. Require a fresh nonuniform differing region between
desktop matches. Reset and resume after the first, stop and start after
the second, then send Ctrl+Alt+O, pause, resume and exit. Soft matched
at frames 62/125/196. Service matched at 70/137/200 before the fix and
63/126/194 afterward. All inputs remained unchanged. Staged INI files
matched and staged CMOS differed only in RTC seconds at offset zero.
In a separate instrumented service run (smm-6), both power pulses
entered management, trapped at 6080:0884 and resumed at F000:9B65 in
real mode. The earlier 9B67 is a separate observation. No fixed resume
address is assumed. Repeat on formal artifacts before qualification.

## My5170 service and interrupt controls

Private x64 Standard links sampled WHvProcessorCounterSetRuntime after
each exit. Runtime1 retained the experimental parity protection with
the original time source and counted 817 reads. Runtime2 restored the
normal parity path and tested the delta of TotalRuntime100ns minus
HypervisorRuntime100ns plus measured exit completion on this 10 MHz
QPC host. It counted 2423 reads and failed with a Machine error. Its
static sample history crossed VP lifetimes. Discard this run for
qualification. Runtime3 onward rebased counters on VP recreation.
No firmware byte, device period or clock ratio changed.

| Diagnostic | Refresh reads | Observed outcome within 18 seconds |
| --- | --- | --- |
| runtime3/4/5 | 2410 / 2600 / 3324 | 102 / timeout / timeout |
| runtime6/7/8 with port and interrupt log | 2541 / 2636 / 2548 | 102 / timeout / 102 |
| runtime9 with injection registers | 2218 | 102 |

Timeout means no ENTER prompt in the observation window. No conclusion
about a later HLT follows from timeout. Counter accounting sometimes
meets the refresh bounds but varies across runs of the same binary.
The diagnostic clock is unsuitable for production.

In runtime9 the two PIC masks read back 00h and FFh as written.
POST reached 27h, 29h and 2Ah. After OUT 21h,FEh, the original ROM
programs PIT channel zero with 2Ch, enables interrupts and tests bit
zero of 0040:006B up to 44 times at F000:0D69. There is no port access
in this loop. Success would publish 2Bh. Exhaustion selects the 102
message at E077h. The first vector 8 injection found F000:42E0, CX=1,
after INT 10h in character output. The handler then read FEh and
wrote FFh. The console showed 102 and the VP halted after F000:0CE9.
IRQ delivery occurred too late for the test. This distinguishes the
failure from a broken mask readback or a missing PIC handler.

My5160 has a related short memory poll. Both require proving deadline
visibility inside native execution as well as the following negative
window (My5170 POST 2Bh must see no premature IRQ). Changing the
service clock alone cannot guarantee an exit in either loop. Keep
the original product clocks. No early IRQ, ROM-specific trap, fixed
exit charge or guest instruction interpreter is admitted.

## PC110 read-only Flash follow-up

A new Base route case failed before the change and passed afterward.
The first overlapping raw route may lend a full aligned read and fetch
page. A partial overlap, CPU-only window, separate fetch callback,
unaligned backing or a declined span stays on dispatch. For identity
decode with no alias or raw overlap, a low raw window elsewhere can
suppress the normal page hint. Check the first decoded replacement in
route order and never skip to a lower provider. Preserve the existing
single-provider path for the OmniBook card.

PC110 lends only external Flash within a single 16 KiB decode block.
The reset bank remains identical. Validate the entire candidate before
copying the first three banks at the quiescent selection boundary.
The backing address stays stable until destruction. Preserve independent
shadow writes, SMRAM, font routing, open bus and the pre-existing private
POST suspend compatibility edit in mypc110_firmware_copy_bios. Neither
the input firmware nor the production CPU policy changed.

The isolated strict-reload diagnostic still uses an alternative service
request and exit logging. Both mypc110-flash runs used the actual Base
memory and PC110 firmware sources. Both fetched beyond the reset and
low ROM pages. At F000:DBDC in real mode the OUT to 25h triggered an
SMI deassertion returning UNSUPPORTED. Preserve the failure. No proof of
the required segment reload, Intel SMI, stop clock, wake or boot screens.

After route review, standalone Base passed ten cases per width and WHP
passed six on x64. Seven product-graph cases passed including both Board
links and runs, the route test, firmware binding and variant switching.
The x64 OmniBook service desktop recheck reached Main, sent the power
chord and passed pause, resume and exit. These checks overlap earlier
suites. The 856-case run predates these changes. At that point the build, source
and test delta covered 49 paths, +1136/-132 including four new files.

## Stop clock and PC110 POST follow-up

The PC110 configuration route used to swallow INVALID_STATE from a
rejected STPCLK release with CLK stopped. A regression reproduced this.
Only the locked Block 2 write has the intentional ignore behavior.
Keep the original Soft bus transaction and costs in Base. Use explicit
STOP_CLOCK admission on the service path. The common contract checks
SX and non-SX admission, signal ordering, grant cost and device progress
while stopped. The real VP test checks separated OUTs, retained RAM on
reset and cancellation on fault, reset and teardown.

Standalone x64 and x86 runs after Flash and again after STOP_CLOCK each
passed 856 cases across seven groups. The first stop rerun exposed a
stale Base manifest. Refreshed the affected hashes from disk before the
complete rerun. The nine contract and power checks, sixteen lifecycle
and boundary checks, five Board and management repeats and twelve
PC110 unit and firmware checks overlap. Build, source and test delta
covers 55 paths, +1478/-196, including four new files.

The following private x64 Standard experiments are excluded from
production and qualification. Keep VISIBLE_CACHE_OR_REAL_ADDRESS
mandatory. Use strict reload only in the diagnostic link. Prototype
Intel SMI with 128 dword CPU transactions, real VP entry at 3000:8000,
active RSM observation at linear 3DBC8h and register restore. The sx2
trace contains 306 ordered entry, save, trap, image and return sequences.
An initial fetch failed at 3000:0006 after SMRAM withdrawal. An isolated
mapping experiment let inactive CPU-only routes expose underlying RAM
and active windows lend read views. Production still requires explicit
proof of ownership, revocation, separate DMA and correct write routing.
No Intel image completeness, release, wake or segment reload claim.

The Soft release reached Starting PC DOS (frame 46) and the Digitizer
prompt (frame 69). In four repeats of one traced VP binary with the
original seed and disk overlays, two stopped at 102 and two at 174.

* sxscreen3 and sxscreen4 reached masked HLT at F000:6999 with saved
  IP 699Ah. Multiple timer checks share this endpoint. POST 4Ch counts
  320 refresh transitions at port 61h and requires PIT delta 1614h
  through 1868h. Capture the failing branch before assigning a cause.
* sxscreen5 and sxscreen6 displayed 20096 KB OK then 174. Both wrote
  20h to CMOS 0Eh at E9DAh. Stack returns 5416h and 6F8Bh identify the
  call at 6F88h after the x87 probe found a disagreement with equipment
  bit 1. An earlier untraced run reached the same error screen.
  Preserve SX seeds and keep host x87 configuration distinct.

Two same-binary controls used a private DSTN CMOS copy with equipment
byte 14h changed from 25h to 27h and checksum 03BCh to 03BEh. Diagnostic
byte 0Eh was untouched. x87one still reached 102. x87two reached
Starting PC DOS at frame 17 and the Digitizer prompt at frame 23 with
the same 640 x 475 client CRC 68a22286 as Soft. Pause, resume and exit
passed. Retain both results. This isolates a configuration dependency
and leaves the intermittent timer failure open.
No change to original media, firmware, timing requirements or publication.

## PC110 refresh loop and protected reload controls

All controls below are private x64 Standard runs. Keep the original
device clocks, ROMs and overlay disks. The native links still request
strict reload and use experimental Intel management. Neither the
instrumentation nor the experimental clocks are release inputs.

The BIOS latches PIT zero twice with reads at 69C2h and 69C7h.
Between them EA86h polls 61h bit 4 for 320 changes. The board uses
498 ticks per change at 33 MHz. At 6983h and 6989h the ROM accepts
1614h through 1868h inclusive. Record the next I/O after both samples.
Successful comparisons reach 69A7h. Excessive deltas below reach
E997h and later masked halt at 6999h with 102 on screen.

| Diagnostic series | PIT deltas in run order, hex | Port reads | Observations |
| --- | --- | --- | --- |
| pit-a/b/c, full measured interval | 1843 / 1941 / 19AC | 383 / 459 / 483 | One pass and two upper-bound failures |
| qpc-a/b/c, VP call plus exit completion | 16A1 / 1733 / 16D5 | 566 / 549 / 573 | Three POST 4Ch passes, observation limited to 14 seconds |
| kick-a/b/c, remove only timer arm and drain from service | 16FB / 1887 / 170E | 570 / 507 / 440 | Digitizer twice and 102 once |

The split counter controls exclude diagnostic logging following exit
completion. QPC samples in the receipts use this host's 10 MHz counter.
For qpc, setup and cleanup include the adjacent mapping, interrupt or
parity work. In kick these two fields measure timer operations alone.
Peak covers the entire sampled entry through exit completion. The
1301-count kick-b peak is about 130 microseconds. A single toggle lasts
about 15 microseconds. Timing of host service can hide multiple changes
between samples. These runs localize the comparison failure and cannot
establish a stable clock. Keep full service accounting for production.
Do not generalize these port observations to the IBM memory polls.

The T575/T576 TFT zero-descriptor observation did not reproduce on the
current path. With vdisplay tft selected, the first four pairs of actual
VP exits at 6022h and 6052h show PE set, paging off and GDTR D8A0h
limit 88h. Slot 8 was 00009300D8A00088h and slot 48h initially
000093100000FFFFh. DS changed from 0008/D8A0 to 0048/100000 and
returned to 0008/D8A0 before the next iteration. These are adjacent
I/O boundaries, not single-step observations.

Before the page contract change, relinked the same x64 Soft TFT fixture
with a separate copy of pc110_plan.c changing only the protected reload
policy to STRICT. The normal and strict probes both reported the same
nonzero descriptor 48h and DS 0008/D8A0 after the second POP. Both
passed FDC reset, cold boot and resume. All four log pairs match after removing host
timestamps. The original machine still requires the declared
policy. These controls do not prove equivalence on a zero descriptor.
On 2026-12-14 the owner separately approved strict reload only for
the PC110 host configuration with explicit disclosure and separate
verification on both displays. Preserve the Soft policy and refuse
unimplemented exact requests on WHP.

## CPU overlay page ownership

Soft TFT reached Personaware after PC DOS. Two native probes reached
DOS and lost the Window at FDDF:8DA1 on a write to GPA 34BC0h.
The second recorded VM set, native emulation result 2, HRESULT zero,
no callback failure and no instruction bytes. The CPU-only window had
withdrawn but its ordinary RAM was read-only in that diagnostic. A
separate write-through experiment reached Personaware (frame 43).
Neither this screen nor the observation limit establishes resume or
the Digitizer checkpoint.

CPU_PAGE_OVERLAY is an opt-in whole-page contract. Ordinary CPU overlays
stay on dispatch. An active read requires a stable aligned span, unified
fetch and no independent instruction provider. Active writes still use
the device. For inactive pages require a full-page decline certifying
every subaccess, separate read and write decisions, identity decode,
installed RAM, no aliases, overlapping provider or parity. Snoop and
watch coverage prohibit direct writes. Keep DMA on its original route.
PC110 publishes decode changes on SMRAM entry and exit and on planar
control changes. Its existing shadow now has aligned storage with a
separate allocation handle. Read-only views follow live shadow writes.

The added Base checks cover a partial registration, an ordinary CPU
overlay, direct writes, a watched page, independent write decode,
query failure, an alias, another provider and the DMA view. A native
test changes instruction backing on the same running VP at an observed
write, traps a store to the active page and resumes execution on ordinary
RAM after invalidation. Both Base widths passed ten tests. Standalone
WHP passed six including this live switch. All fifteen PC110 product
checks passed, including both real TFT boot handoffs on Soft.

With the new production memory and firmware files and the diagnostic
CPU link, tft-live and dstn-live failed at POST 4Ch with 1CBAh and
1C25h during concurrent builds. Keep both failures. The earlier
write-through control alone cannot qualify the new integration.

## PC110 strict service admission

Only the PC110 binding opts into converting its original 486SX
visible-cache policy to strict protected data reload for host service.
An all-zero descriptor may fault where Soft could substitute cached or
real-address state. Preserve original Soft behavior and reject the exact
request on WHP. The common product monitor discloses the strict policy.
Both links use the same entry object and product library. The private
service link requires host service, stop clock and independent SX
external SMI. AMD management cannot satisfy the last requirement.

The production factory test checks four rejections with a real prepared
profile (no opt-in, no strict request, missing required SMI bit and
complete request with the capability unavailable). Each returned
UNSUPPORTED with cleared outputs and one release. The final focused
suite passed 11 checks. The earlier 4 and 10 checks overlap. Current
source, build and test delta from S171 P1 covers 67 paths, +1942/-219
including six new files.

### Per-display diagnostic results

The eight Standard runs used private x87 CMOS copies and experimental
Intel management. For the last two pairs only the WHP implementation
was substituted. The info pair exercised the final binding and monitor.
Both showed strict reload, paused, resumed and exited with inputs intact.
Times are first observed samples in milliseconds. See pc110_timer_controls
in the [receipts](t594-s171-receivers.json) for hashes and traces.

| Run | POST 4Ch delta (hex) | Starting PC DOS | Later screen |
| --- | --- | --- | --- |
| TFT count | 166D | 39227 | Observation limit |
| DSTN count | 1695 | 38527 | Digitizer 56847 |
| TFT extended | 1677 | 37779 | Personaware 61482 |
| DSTN extended | 176F | 41778 | Digitizer 59854 |
| TFT policy | 166E | 36512 | Personaware 60397 |
| DSTN policy | 1677 | 36750 | Digitizer 53974 |
| TFT info | 166F | 35839 | Personaware 61121 |
| DSTN info | 1683 | 35829 | Digitizer 53441 |

TFT info frame 76 and DSTN info frame 60 matched complete Soft PNGs
87 and 69 respectively. Personaware leaves the TFT Digitizer check open.
Monitor pause and resume do not establish guest suspend and wake.

The experimental loop charged the delta of VP total runtime less
hypervisor runtime in 100 ns units around native execution. It measured
adjacent device work separately and excluded arm and cancellation costs.
The first four runs counted 2189 to 3577 port reads and passed the same
1614h through 1868h interval without a firmware or deadline change.
Earlier concurrent failures remain relevant. This diagnostic changes
time accounting and provides no production timing or speed acceptance.

Keep production admission closed pending a complete Intel save image,
validated return and wake, persistent service CMOS isolation, timing
under load and all lifecycle checks. The diagnostic register transfer
and experimental return path cannot qualify production SMI.

### Protected descriptor control

The shared Machine test runs a 16-bit protected-mode payload at 0100h.
It sets up its own GDT and IDT, enters code selector 8 and executes
MOV ES,AX at 012Bh with AX=0018h. A valid data descriptor reaches the
normal marker and HLT on all three paths. With eight zero bytes at
that slot the SX visible-cache or real-address request still reaches
the normal marker. Strict SX Soft and native host service both take
vector 13 with error 0018h. In the standalone diagnostic, the saved
IP, CS and flags were 012Bh, 0008h and 0006h on both. Strict Soft
returned a budget boundary on handler entry. Resume to the handler
marker and HLT before comparing outcomes. This proves a concrete
difference without relying on a firmware path that might never load
a zero descriptor. The shared regression covers x86 and x64 Soft and
x64 WHP. The native case requires host service only.

The [receipts](t594-s171-receivers.json) record the separate instrumented
payloads under protected_reload and suite hashes under strict_regression.
The complete Core rerun passed 412 checks. Positive links and negative
missing-symbol, wrong-signature and borrowed-handle controls passed at
both widths. The filtered contract checks overlap the complete rerun.

Both standalone x86-nxvm widths passed 222 checks each after the
admission change. These plus 412 Core checks total 856. The product
build passed all 21 PC110 checks in two groups. Eighteen covered
components, product composition, both CMOS routes, admission and
positive and negative artifact firmware checks. Three serial Soft
runs covered TFT FDC reset, resume and cold boot handoffs. These
results leave the WHP firmware and service persistence gates open.
The separate ownership audit and 13 manifest and boundary checks
also passed. No published artifact changed.

## SX external SMI on the product link

The earlier rejection with missing SX support predates this change.
Core Base owns the L2 save slots, little-endian access and the common
SMBASE, CR0 and CR4 validity condition. Soft retains its CPU state,
exception routing and timing. WHP snapshots the VP only on entry and
return. A pending injection or interrupt shadow defers entry. After
the Board opens its active view, SX saves 128 descending dwords via
ordinary CPU physical transactions. The handler runs at SMBASE+8000h.
RSM reads the image back before a single VP register update. Invalid
base, unsupported pending state or unknown return opcode faults the
run. The next reset or destruction withdraws the abandoned decode.
SXLV retains its distinct SMIADS route, two word ranges and RES3.

The standalone x64 WHP management test now covers real and protected
return, edited AX, relocation from 30000h to 40000h followed by a
second entry at 48000h, auto-HLT and a device pulse during OUT. The
I/O case checks one retry, edited SI and restart IP. Invalid alignment
and RES3 in SX mode both fail. Injecting a write error on dword 37
or a read error on dword 43 checked descending transfers, DMA exclusion
during each callback, cancellation, subsequent DMA access and reset.
All six WHP tests including the expanded management case passed.
Both Soft widths passed their focused SMM and manifest checks.

The actual product factory rejected three incoherent requests, then
accepted both complete configurations and released each profile once.
The TFT construction must include the shared Kanji ROM from the DSTN
asset view. An early test omitted that ROM and failed construction.
Eleven focused product checks passed after correcting the fixture.

### Standard runs before persistence separation

One unmodified candidate link ran all four rows with the ordinary
service clock and private per-panel x87 CMOS copies. There was no
alternate executor, management or timing source. Each row checked the
monitor disclosure, pause, resume, exit and unchanged original inputs.
The times below are first captured samples in milliseconds.

| Run | Starting PC DOS | Later screen |
| --- | --- | --- |
| TFT core | 27383 | Personaware 40212 |
| TFT repeat | 29337 | Personaware 38280 |
| DSTN core | 27033 | Digitizer 33238 |
| DSTN repeat | 27335 | Digitizer 34273 |

TFT frames 38 and 34 match the earlier tft-write frame 43 at 00:01.
DSTN frames 22 and 20 match Soft sxsoft1 frame 69. The
[receipts](t594-s171-receivers.json) include the image hashes under
sx_external_smi. Preserve the earlier intermittent POST 102 failures.
These runs do not prove first configuration, sustained operation under
host load, guest suspend, SRESET, TFT Digitizer or release readiness.

## Isolated PC110 CMOS and first configuration

The two immutable link records supply filenames and initial coprocessor
presence to the same product objects. The historical record preserves
mypc110-dstn.cmos and mypc110-tft.cmos. The host record uses
mypc110-host-dstn.cmos and mypc110-host-tft.cmos. No automatic migration.
DSTN starts with no configured image. The built-in TFT capture has
equipment 25h, computed sum 056Dh and stored 0391h. Initially a test
assumed a valid captured checksum. That failed on Soft and exposed an
unwanted repair on the host path. Keep the existing difference. Only
on first host initialization add two to equipment and stored checksum.
Never change the saved input at load. The firmware still owns Setup.

The first host RTC tests also failed. The monitor initializes CS, IP,
DS and code base before even a port request. The missing DS read
rejected both OUT and IN. The WHP provider now reads the stopped VP
selector on demand, or the reset value before first entry. The
management test checks the reset selector and protected DS 0010h
before and after RSM. No per-exit register copy or debugger change.
Both product factory checks and four original/host CMOS combinations
passed, including RTC writes and reads across processes, screen
switching and a malformed sentinel left untouched in the other profile.

Each fresh run on an isolated desktop staged the original model files
as isolation controls, with both host files absent. Window Enter
make/break pairs were sent after inspecting the ERROR and date pages.
Each successful fresh process created its own 128-byte file. A new
process received only that panel's host file and no key events.
The saved file's SHA-256 matched the next input. Both guest-produced
images had equipment 27h and computed and stored checksum 03BEh.
All observed input hashes and both model files stayed unchanged.

| Standard host run | Setup input frames | Starting PC DOS ms | Digitizer ms |
| --- | --- | --- | --- |
| TFT fresh 1 | 19 and 31 | 73939 | 79822 |
| TFT retained 1 | None | 27921 | 34178 |
| DSTN fresh 1 | None, POST 102 during concurrent work | Unreached | Unreached |
| DSTN fresh 2 | 16 and 28 | 71282 | 75490 |
| DSTN retained 1 | None | 27016 | 33166 |

The first DSTN failure remained at 102 through the 210 second limit.
Do not use its saved state. The independent second run used another
empty directory. All four completed Digitizer PNGs match the Soft
reference. This closes the missing TFT screen observation above.
Fresh times include manual inspection. No performance comparison or
reliability claim follows. See sx_persistence in the
[receipts](t594-s171-receivers.json).

## PC110 lifecycle and firmware power boundary

The normal x64 Standard service link reused the respective guest-created
CMOS in isolated working directories. The monitor reset the first boot,
resumed the paused machine, then stopped and started the second boot.
Each cell gives cumulative milliseconds to Starting PC DOS and Digitizer.
Each completed Digitizer PNG matched the full Soft reference by SHA-256.
No Setup keys were sent. Disclosure, pause, resume, exit and original
input hashes were checked separately.

| Run | Start | Reset and resume | Stop and start |
| --- | --- | --- | --- |
| DSTN bootcycle1 | 26926 / 33816 | 62882 / 68373 | 95518 / 102768 |
| TFT bootcycle1 | POST 102 | Unreached | Unreached |
| TFT bootcycle2 | 26833 / 32717 | 59382 / 65953 | 93300 / 99226 |

The first TFT run overlapped DSTN. Its failure and the isolated repeat
do not establish causation. Keep the timer reliability gate open.

### Original suspend branch

Separate diagnostic links omitted only the L1 cold-boot branch edit
at BIOS offsets 33FFAh and 33FFBh in the loader copy, as in the existing
power test. They traced management, reset, clock and wait events.
The harness required two suspended waits before sending F12. No run
met this prerequisite. The first three TFT runs showed 102. In the second, five
RSM exits at 3DBC8h completed before the observation ended.

DSTN wake1 returned UNSUPPORTED with last sampled PC 3DC01h.
Wake2 and wake3 captured the actual VP memory exit at 3800:456A.
Wake3 recorded a write to GPA 32781h with SMRAM active. The native
emulator supplied no instruction bytes, status 2, HRESULT zero and
no callback error. The sampled Machine PC varies and cannot identify
the faulting instruction. Ignore the I/O union fields on memory exits.

TFT wake3 and wake4 and DSTN wake4 lent active pages to the VP for writes in a private Base
copy. This experiment is excluded from production. A successful write
query alone cannot authorize direct stores to a read span. Any future
write view needs a distinct provider guarantee of identical backing,
no side effects, preserved observers and revocation on decode changes.
The active SMRAM implementation in pc110_firmware.c copies into shadow.
DMA must keep its independent view.

Both panels in wake4 reached an intercepted #UD at 3800:1196, bytes 0F 24 F0
(MOV EAX,TR6), with a TR7 read also visible later in the byte window.
The current WHP SX return handler accepts 0F AA only. Soft implements
TR6 commands against its own translation cache in cpu_instructions.c.
No fixed register result, ignored command, Soft fallback or successful
resume is inferred. Keep the [original power criteria](t580-s53-power-receiver.md)
including retained image and RSM destination. The diagnostic supervisor
reported unexpected Window replacement on all four DSTN faults and TFT wake4.
See sx_lifecycle and sx_power_diagnostics in the [receipts](t594-s171-receivers.json).

### Shared recheck after SX and persistence

The first Soft corpus check rejected the new direct header dependency.
The SX layout now enters through processor_interface.h without changing
the check. Standalone Base 10, Soft 193 and x86-nxvm 222 per width,
plus six x64 WHP checks, all passed (856 total). The local source,
build, ignore and test delta against P1 covers 65 tracked and ten new
files, 2574 additions and 316 deletions excluding documentation.

The serial x64 PC110 suite passed all 23 tests, including the four
persistence cases and the Soft FDC, resume and cold firmware handoffs.
The focused set passed all 11 including default AT service lifecycle,
both Board and Machine links and two overlapping PC110 tests. The
PC110 service relink differs from the lifecycle image in eight bytes
only, within the PE timestamp, checksum and build time string (20:01:53
to 20:22:48). Keep the original hash for the original runs. See
sx_recheck for both hashes, differing offsets and log digests.
No S171 artifact or release qualification follows.

## PC110 suspend and resume replay

Base now distinguishes CPU_RAM_OVERLAY from a read-only page overlay.
Both directions must accept the whole active page. Only this explicit
mutable RAM contract lets the VP update the borrowed view. The PC110
owner opts in for SMRAM only. The first build rejected a conflicting
local variable name. After renaming it, Base checked both modes at both
widths, including partial registration, watched pages, denied writes,
ordinary RAM withdrawal and separate DMA access. A real VP changed
fetch backing on an observed store, wrote to the bank directly or via
one callback as selected, then returned to ordinary RAM on the next
watched store. No processor recreation or DMA remapping was required.

A private copy of Soft cpu_instructions.c logged the existing TFT
--resume-boot fixture. It read TR6 then TR7 and wrote TR7 then TR6.
All four operands were zero. Restore and RSM succeeded with four
resets and no exception beyond the four baseline exceptions. The
separate SX management service retains the masked registers in WHP.
A real VP wrote from ECX and EBX, read back 341237E0h and 5678FC1Ch
in EAX and EDX on the next pulse, then verified that processor reset
preserved RAM and cleared both registers. Invalid-opcode controls
rejected TR5, lookup and valid insertion. No Soft TLB, general opcode
interpreter or Board-specific address is used by WHP.

The original suspend branch was selected in a diagnostic link using
the current production Core and ordinary Standard service clock.
The loader copy omitted the same cold compatibility edit as the
Soft power receiver. The probe logged physical events and compared
the 512 bytes at SMRAM offset FE00h before and after the power cycle.
It required two waiting returns before sending the F12 make/break
pair through the isolated Window. The first probe build needed a
direct HRESULT check. DSTN wake5 before the register service faulted
without recording the failing bytes. With the register service,
DSTN wake6 and power1 both showed 102. Keep those failed attempts.

| Run | F12 sent ms | Starting PC DOS ms | Digitizer ms |
| --- | --- | --- | --- |
| TFT power1 | 8459 | 29766 | 35769 |
| DSTN power2 | 8420 | 30425 | 35714 |

Both runs stopped twice at 39333h with zero additional ticks on the
second wait. F12 released the clock and caused the fourth reset.
The guest read TR6 and TR7 at 39196h and 3919Dh, then restored them
in reverse order at 39399h and 393A0h. All 512 bytes matched at RSM
at 3DBC8h. The live VP returned to F000:DD11 with flags 0046h.
Each run then reached both screens in order. The complete Digitizer
PNG matched Soft. Input hashes, disclosure, monitor pause, resume
and normal exit passed. The probe observes handler exits, not every
retired instruction or the precise 39336h entry. These results do
not qualify uninstrumented suspend, reliable POST or publication.
See sx_power_replay in the [receipts](t594-s171-receivers.json).

## Worker failure and final release

Private x64 Standard links wrapped executor creation and destruction
and counted profile release on MyOB300 and DSTN MyPC110. The first
series (worker2) preceded the fix. The second (worker3) repeated all
cases and added persistent failure. Each run used a fresh process.
The asynchronous start acknowledgement was followed by Machine error.
The monitor stayed alive with no guest window. Both stop and another
start required a process restart. There was only one create attempt.

| Mode | Injected condition | Before | After |
| --- | --- | --- | --- |
| 0 | Unsupported before creation | One profile release | Same |
| 1 | Return failure after real VP creation | Destroy then release once | Same |
| 2 | Mode 1 plus first destroy refused | Owner retained at exit | Second destroy succeeds before one release |
| 3 | Mode 1 plus every destroy refused | Untested | Two refusals and no premature release |

Both products returned zero on orderly monitor exit in modes 0 and 1
despite failed guest startup. Both returned one for cleanup failures,
including recovered mode 2. Injection refused destruction before calling
the real operation. Mode 3 still retains the machine at process exit.
This does not prove recovery from permanent hypervisor failure.

The NXVM product lifetime now retries only the retained machine once.
A successful retry lets the outer shell free its storage. A run-local
flag preserves the failure for process exit. No public API, driver
context, profile policy or frozen owner changed. Startup tests cover
single save, bounded retries and a subsequent clean run. Both standalone
suites passed 222 tests each and PC110 service admission passed again.
See worker_teardown in the [receipts](t594-s171-receivers.json).

## Scheduling and IRQ visibility controls

### PC110 host scheduling

Twelve private Standard boots used the fixed DSTN inputs and the same
WHP link. After each default run, two probes pinned only the VP caller
to logical processor 4 or 16 for that launch. No host setting changed.
Read the two PIT latches, count refresh reads and sample the current
logical processor after each measured service in the interval. A move
means two adjacent samples differed. An intervening move can be missed.
Each row passed POST 4Ch three times and took the error branch once.

| Affinity | Four PIT deltas in hex | Peak service in failing interval | Observed moves in failing interval |
| --- | --- | --- | --- |
| Default | 16E1 16EE 178D 1927 | 139.1 us | 2 |
| CPU 4 | 16D4 16FD 3C67 1802 | 7946.8 us | 0 |
| CPU 16 | 18A2 1716 16BB 16FD | 73.4 us | 0 |

The CPU 4 outlier exceeds the entire nominal 4.83 ms refresh test.
The samples do not establish its cause. Pinning alone cannot ensure
timely observation. Reject an affinity requirement. No release or
cross-machine performance inference follows from this short probe.

### Synthetic real-mode IRQ windows

Both IBM firmware loops use a byte TEST, conditional jump and LOOP.
My5170 enables interrupts just before the first TEST. My5160 already
has interrupts enabled at its last PIT write. Both then check a
longer interval with only twelve iterations and expect no IRQ.
The private poll4 fixture uses independent guest code and vector 20h.
After a scalar IN boundary, start elapsed service at zero. Sum measured
service ticks at 10 MHz. Request an interrupt only after reaching the
chosen interval at a VP exit. The guest handler writes the polled byte
and executes IRET. Require the correct final HLT location, byte and
acknowledgement count. Each trial starts with a recreated VP.

| RAM route | 44 iterations, 36.9 us | 22 iterations, 18.5 us | 12 iterations, 213.7 us |
| --- | --- | --- | --- |
| Direct | 0/40 | 0/40 | 40/40 |
| Callback | 40/40 | 40/40 | 0/40 |
| Callback if interval at most 50 us | 40/40 | 40/40 | 40/40 |

Direct execution can reach masked HLT in one entry even when measured
service is longer than the target interval. Observation on every read
also changes service cost enough to break the negative control. The
third row selects a known synthetic interval before starting. It
does not verify deadline discovery, mapping transitions during a
live interval, interrupt controller wiring or real IBM POST. There
is no synthetic IRQ or fixed threshold in the production sources.
See scheduling_controls in the [receipts](t594-s171-receivers.json).

### My5160 interrupt and floppy diagnostics

Private Standard x64 links used the selected IBM XT firmware, unmodified
360 KiB media with overlay, the host ISA and x87 request, the original
PIT, PIC and FDC, and measured service. A link-time observer sampled
PIT channel zero and the master PIC during deadline queries. For an
unmasked, unserved timer within 60 PIT input clocks, the probe withdrew
writable GPA loans during entry and restored them after return. Later
links also tried this during an unmasked pending FDC deadline. Addresses
below describe observations only. No decision used a BIOS offset.
The probes used extra register queries and logging, including file I/O
during injection. These are causal controls, unsuitable for benchmarking.

| Probe | Result |
| --- | --- |
| guard1 | PIT only. The read at E371h exited at GPA 046Bh with six PIT clocks remaining. Vector 8 followed. No second delivery in the negative window. Reached 256 KB OK and 601. |
| guard2 | FDC observation allowed seek to cylinder 22h. During IRQ0 injection the access to vector address 20h failed at EF3Fh with UNSUPPORTED. |
| guard3 | Restoring direct memory during pending interrupts and PIC service avoided that failure. After EOI the handler's IRET at F952h hit GPA 03F4h and failed. |
| guard4 | Retried the original access on the VP after a scheduling exit. No MMIO completion for the withdrawn RAM. Passed both PIT windows and delivered IRQ6 repeatedly. No ENTER within 18 seconds. |
| guard5 | Same link. First footer at 83359 ms. Enter was sent before confirming the full instructions. The complete welcome screen remained after pause and resume. Two pause acknowledgements and normal exit. No next page. |
| guard6 | Full prompt at 82125 ms. Sent Enter after another 750 ms. No settings page in 15 seconds. Two pause acknowledgements and clean exit. Probe returned 3 for the missing response. |
| guard7 | Forced one direct entry after each held access. Passed both PIT windows again but returned to 601. |

The guard6 FDC terminal observer recorded 220 successful completions.
The first million sampled exits included 806030 held accesses. Sampling
repeatedly found F951h, the handler POP after EOI. Even where DOS boots,
repeatedly denying access can stall unrelated CPU work for the duration
of a device operation. Reject both this policy and a blind one-entry
retry rule. Require native forward progress and distinguish ordinary
memory, interrupt delivery, handler stacks, fetches and polling. No
transfer or scheduling change from these probes ships.

The two port 61h exits at FA2Ch and FA35h took 110 and 175 QPC counts
respectively. Even their sum at 10 MHz is only 28.5 us. The register-only
delay loop produced no observed intermediate exit. The XT keyboard's
12500 us reset and 300000 us self-test remain in machine_board.c.
Port 60h returned zero at FA50h and E238h. There were no later port 60h
reads in this run. The F93Ch timer handler kept toggling the clock.
This reproduces the [XT keyboard boundary](t594-s169-pages.md#xt-checkpoint)
even with the complete prompt. Do not manufacture a reset, BAT reply
or scan code. Memory polling alone cannot address the register loop.
Keep the My5160 Setup response gate open. See xt_deadline_probes in the
[receipts](t594-s171-receivers.json).
