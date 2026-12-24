# M2 T35 Host optical throughput

### M2 T35 S1 Device ceiling and attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | New after T34 at 7f6ecdd78b. |
| Admission And Approval | Owner ordered optical throughput before Vista installation. Joint delivery after implementation. |
| Objective | Measure host device reads and locate avoidable work in guest I/O. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Attribute the dominant cost and select S2 work. |
| Original Owner Request | Optimize only Windows optical device access. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S2 Media and read efficiency

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S1. |
| Admission And Approval | Owner ordered optical throughput before Vista installation. Joint delivery after implementation. |
| Objective | Verify media generation, reuse capacity and batch sequential reads. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Verify bounded storage, counted media, fallback reads and disposal. |
| Original Owner Request | Optimize only Windows optical device access. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S3 Completion and scheduling

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S2. |
| Admission And Approval | Owner ordered optical throughput before Vista installation. Joint delivery after implementation. |
| Objective | Trace whole guest transactions and retain only measured scheduling improvements. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Identify boundaries and preserve synchronous controller behavior unless stalls justify overlap. |
| Original Owner Request | Optimize only Windows optical device access. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S4 Integrated release

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S3. |
| Admission And Approval | Owner ordered optical throughput before Vista installation. Joint delivery after implementation. |
| Objective | Release RunOS and verify real NT5 and NT6 optical reads. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | One joint qualification, evidence transfer and review against the proposal. |
| Original Owner Request | Optimize only Windows optical device access. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

## Device measurements

Read the owner's Windows 7 RTM x86 GRMCULFRER_CN_DVD via a Windows
CD-ROM volume handle. No image data read outside the device stack.
FSCTL_GET_RETRIEVAL_POINTERS reported 93019 clusters from 6935 for
sources/boot.wim. The real guest trace independently starts at LBA
6935. Timed 128 MiB there per size with QueryPerformanceCounter.
Cache state uncontrolled, repeated range likely warm. No claim about
physical media, cold SSD throughput or historical speedup.

| KiB | verify2 us | length us | seek us | read us | read p95/p99 us | read MiB/s | combined MiB/s |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 2 | 29.96 | 33.86 | 0.76 | 87.70 | 147/232 | 22 | 12.82 |
| 32 | 30.97 | 33.52 | 0.79 | 129.29 | 191/273 | 242 | 161 |
| 64 | 30.37 | 33.74 | 0.82 | 144.09 | 232/316 | 434 | 299 |
| 128 | 30.23 | 32.68 | 0.78 | 164.75 | 229/292 | 759 | 547 |
| 256 | 34.76 | 39.32 | 0.86 | 254.87 | 336/464 | 981 | 758 |
| 1024 | 30.80 | 35.60 | 0.85 | 440.46 | 544/604 | 2270 | 1969 |

CHECK_VERIFY2 succeeded with zero bytes. CHECK_VERIFY on the same read
handle returned four bytes (count 1). The provider checks this before
each media command. Only a valid unchanged generation permits reuse.
Without a count, query capacity again and bypass speculation.

Same range through production Storage, including a probe for each request,
with byte comparisons against independent device reads outside the QPC
interval. Process CPU includes comparison. Device request count derives
from window misses with successful full reads. Consecutive batches can
fetch up to one extra window past the measured range.

| KiB | requests | misses | ms | MiB/s | p95/p99 us | CPU ms |
| --- | --- | --- | --- | --- | --- | --- |
| 32 | 4096 | 257 | 270.932 | 472 | 344/510 | 46.9 |
| 64 | 2048 | 256 | 171.524 | 746 | 407/507 | 78.1 |
| 128 | 1024 | 256 | 147.526 | 868 | 493/606 | 62.5 |

256 discontinuous reads matched. Last two sectors passed. Read-ahead
is synchronous, allocated per active sequential reader (512 KiB).
A miss on a discontinuity reads exactly the request. A failed larger
read retries the demand extent. No worker, outstanding request or
speculative completion crosses removal, reset or exit.

## Diagnostic attribution

Local diagnostic link only, identical storage path. QPC spans first
READ to last provider return in the indicated contiguous region.
IRQ assertions, yields, VP returns and DMA work are between entries,
excluding last completion. VP time includes scheduling inside WHP.
Firmware reads are polled. No claim of equivalent cache state.

| Work | MiB | READs | VP returns | IRQ | yields | DMA ms | host MiB | read ms | probe ms | wall ms | MiB/s |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Win7 loader | 181.68 | 3090 | 6259 | 0 | 3089 | 17.61 | 193 | 194 | 207 | 1957 | 92.84 |
| Win7 TYPE | 181.60 | 5812 | 31179 | 5830 | 5830 | 50.63 | 182 | 455 | 511 | 18872 | 9.62 |
| Vista loader | 138.14 | 2350 | 4776 | 0 | 2349 | 11.32 | 147 | 134 | 140 | 1547 | 89.27 |
| Vista TYPE span | 135.81 | 4346 | 23474 | 4359 | 4359 | 37.79 | 136 | 343 | 359 | 13215 | 10.28 |

Win7 loader reached 4.7% of the largest host batch rate. WinPE TYPE
reached 0.49%. Neither metric is a raw bandwidth ceiling. Win7 averaged
8.85 DMA calls per native read interval, versus two before takeover.
The 1361 gaps following ten-sector tails accounted for 15.704 s in
the observed 128 KiB groups. Vista spent 11.45 s of its 13.215 s
native span inside WHvRunVirtualProcessor, versus 980 ms during
loader reads. The VP interval is not a guest instruction count.
No evidence of a comparable DMA, IRQ or read stall. Do not claim the
entire gap belongs to TYPE. Skipping device verification or redesigning
completion cannot recover VP time. Keep synchronous completion and
the mandatory Machine yield before checked DMA. No new asynchronous
work or host file path authorized.

## Eight review gates

1. Real reads above. Stock visible Windows Vista 6000 and Windows 7
   7600 x86 Setup with LSI and installed XP disk in Overlay. Language
   screens observed by 45.234 and 43.156 s. After Shift+F10,
   TYPE E:\sources\boot.wim to NUL followed by conditional read-ok
   and console color change succeeded on both. Monotonic key to display
   bounds 14.344 and 18.516 s (40 ms polling). File rates at least
   9.63 and 9.81 MiB/s. T34's 4.93 was a lower bound only. No matched
   historical speedup claim. 100 and 500 MiB/s challenges reached at
   Storage for 64 and 128 KiB, not in the full guest observations.

   Win2000 SP2 PCscsi D: directory and bootmgr read succeeded after
   Ctrl+Esc Run. The first Windows-key attempt opened no shell.
   SC_CLOSE exit 344 ms. XP SP3 PCscsi E: and hot OHCI F: showed
   both WIM sizes and conditional dvd-ok after the hot drive bootmgr
   read. Mount requested at +18 s, confirmed by +54.344 s including
   fixed observation delay. Exit 0 took 6.594 s versus T34 3.563 s.
   Keep this outlier. Diagnostic follow-up with the same media took
   3.578 s. No data read for the last 3.17 s, only 1.06 ms of probes.
   No reproduced optical stall. Cause of the single slow exit unknown.
2. Same lexical C decision count against 7f6ecdd78b. Production
   decisions 12 to 26, peak 10 to 14 for validity, seek and fallback.
   Test decisions 5 to 13, peak 6 to 9 for short transfer and cleanup.
3. Storage owns each buffer with its live handle. MMC remains the sole
   packet interpreter. Existing bus reset keeps the media binding and
   has no outstanding host request. The next probe authorizes reuse.
4. Production +55/-5, tests +40/-1. Single device reader, one release
   path on change and close. MMC validates the nonempty range. No new
   defensive CDB checks, OS detection, async state or wrapper service.
5. No dependency changes outside the test source. App to optical
   interface as before. Board still owns memory and interrupt delivery.
6. Optical regression added to runos.control once using the linked
   product object. Short speculative read, actual read failure and
   invalid handle cleanup covered. Dropping the Windows mount during
   continuous I/O interrupted request index 7681. Subsequent mounts
   and reads succeeded. No physical USB or same-capacity physical swap
   available. Reuse T34 reset and ATAPI takeover evidence, unchanged
   transfer protocols. No fresh physical transport rate claimed.
7. RunOS Windows Large run-d156c525-4aa6-4a0f-b675-01fe55b0e85e
   passed in 54.888 s including build 18.898, discovery 0.059,
   publication 0.027 and tests 24.975. 15 batches, 30 JUnit cases
   including 21 integrations. No other App built or tested.
   Publication run-22c8e042-ac93-48b6-bd91-c57b1948a9df installed
   826788 bytes SHA256 9c74131058bed6fa7722793b6b7b12ba1ea8732682b964bd31beac5072fba3f9.
   XP without DVD at +35 s used 1.046875 CPU seconds over 8 s
   (13.09% of one core versus T34 11.70%). No mounted device or
   sequential window on that path. Single process observations cannot
   isolate optical cost. Retain the observed spread. Removed 115
   scratch files (40943556 bytes), verified empty slot. Five disks
   retained, O above 279 GiB at checks. Keep receipts and build caches.
8. Same verified source for SCSI, ATAPI and USB. No consumer-specific
   cache, bus changes or frozen edits. No modified driver, firmware or
   installation source. No historical binary rerun.

S1 P1 6ebdf8b6de. S2 to S4 joint S4 P1 59310d1e73. T35 closes with
the measured guest gap retained. Future work should isolate native
consumer processing from boot decompression before considering any
further I/O redesign. Vista installation remains queued.

## Changed function scores

- src/app-runos/storage/optical.c | runos_optical_close 2 -> 2, runos_optical_refresh 10 -> 14, read_blocks 3 -> 11, discard_window - -> 1, read_device - -> 3
- test/app-runos/integration/machine/control.c | main 6 -> 6
- test/app-runos/storage/optical.c | check_optical_window - -> 9

### M2 T35 S5 Guest optical throughput correction

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after S4 at 8cd22387d6, no successor. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Measure first boot.wim request through guest completion. Target Vista under one second and SSD-class native guest reads. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Attribute guest and host intervals before changing completion. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S6 LSI request sizing and loader costs

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S5. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Audit firmware latency and prototype larger inline scatter lists in Shared x86-nxvm and RunOS diagnostics. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Establish loader limits and verify that the guest driver accepts the advertised frame. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S7 Native guest attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S6. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Distinguish TYPE, binary reads, host scheduling, and controller queue depth. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Separate guest consumption from optical device service. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S8 Batched optical reads and request sizing

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S7. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Increase LSI request capacity and quantify host service options with actual guest commands. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Qualify frame bounds, control replies and media validity before release. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

## S5 through S9 optical delivery

S5 admission 65fa79ff7a. S6 to S8 development evidence below, joint
S9 Shared P1 6f4a5d83cb, NXVM P2 70f76d2a2b and runos P3 2423e1d836.
The S4 closure above is historical. The owner subsequently required
actual guest reads and a one-second Vista loader challenge.

### Timed boundaries

Vista RTM x86 boot.wim is 144849680 bytes. Count the uninterrupted
range from LBA 4964 through 70728 sectors, including the final partial
sector. Scratch QPC trace from first MPT request submission to final
DMA and reply, including time running the guest between requests.
One sample per development condition, no historical executable rerun.
Host optical device handles only. Cache state uncontrolled.

| Loader | Requests | Wall ms | VP ms | Read ms | Verify ms | DMA ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| S5 | 2350 | 1813.50 | 1079.9 | 153.31 | 180.51 | 16.80 |
| S8 | 2350 | 1606.18 | 997.58 | 138.01 | 147.59 | 11.26 |

S8 spans +2.362 to +3.968 s from launch. 86.01 MiB/s with 4781
VP returns, 2349 intervening yields and no injected controller IRQ.
389.87 ms inclusive controller time. No attribution of sample spread
to the larger frame. The loader still requests mostly 31 sectors.
Median intervening VP time was 303 us on those with no device read,
2474 us after 16-sector tails without a device read. Includes hypervisor
and scheduling, not proof of a particular guest algorithm. A processor
affinity trial took 2141 ms. High QoS already took 1679 ms before
the trace ended two commands short. Neither change retained. Removing
all measured device reads and verification alone would still leave
1321 ms. No relaxation of generation checks or fabricated shortcut.

### Product results and eight checks

1. Vista Overlay binary file copy including disk writes took 3839 ms
   for a traced 137.66 MiB prefix (4405 requests). Expanded frame
   prototype copied all bytes, confirmed by DIR, within 2359 ms.
   Its traced 133.97 MiB prefix took 2163 ms (669 requests). These
   partial traces have different endpoints. Do not infer loader gains.
   Read-only diagnostic COPY /B of sources/boot.wim plus bootmgr to
   NUL took 781 ms including echo and color. Traced native 135.31 MiB
   prefix in 697.51 ms (1091 commands). No write to source or disk.
2. Lexical changed decisions unchanged 15, peak 11. scatter 11 to 11,
   facts 1 to 1, doorbell 6 to 6. check_mpt 14 to 21 including test
   loops and assertions. No new production branches.
3. One request size governs storage, IOC Facts, doorbell and inline
   SGE bounds. No chain support or high DMA addresses advertised.
   MMC, DMA ownership, interrupts and reset retained.
4. Shared C +8/-8, tests +32/-9. App source unchanged. No new API,
   workaround in firmware or alternate transport.
5. Existing controller and matching test only. Ten frozen trees match
   the pin (404 files, 394 manifest entries).
6. IOC Facts, two-segment and 36 discontiguous 64-bit descriptor
   inquiry, untouched gaps, configuration, IRQ, reset and absence
   exercised. Reuse unchanged S4 NT5 PCscsi and T34 ATAPI and USB
   evidence. Physical USB not available for new measurements.
7. Windows Large run-48486652-1578-414d-8f72-53b99fd9664e passed in
   70.762 s. Build 15.862, discovery 1.117, publish 0.374, tests
   40.251. 598 selected, 585 JUnit entries in 40 batches, 21 RunOS
   integrations. Publication run-3a00b042-5091-4108-8648-7480fe4f194a
   refreshed 13 PC releases and RunOS 826824 bytes (+36), SHA256
   20dfc0358507e695b3883d94f360ac03431779ae269e633a11a4ec21a8f5ee3a.
8. That preview on visible Setup with LSI and XP Overlay read
   boot.wim plus bootmgr to NUL. Enter to conditional green read-ok
   took 594 ms on Vista and 859 ms on Windows 7. Vista Setup language
   screen detected at 23.906 s, Windows 7 at 19.765 s. Initial Win7
   fullscreen attempt lost typed characters, invalid command, no
   throughput result. Retried only that check in a normal window.
   The screenshots confirm both names and success. Includes guest
   caching, command parsing and display. No claim of physical SSD
   parity. Reclaimed 91 owned temporary files (50086708 bytes).
   Verified empty slot. Original disks unchanged, O above 278 GiB
   at checks. Keep build caches and qualification receipts.

S9 hardware change delivered. T35 remains open for the one-second
firmware read goal and 500 MiB/s challenge. Profile VP execution and
host scheduling on the loader path before changing execution policy.

### M2 T35 S9 Guest throughput qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S8. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Verify the expanded LSI frame and separate firmware WIM loading from WinPE throughput. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared x86-nxvm optical transports and tests only as needed. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Require correct DMA and takeover. Report the one-second loader target separately from native guest reads. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S10 Loader execution attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S9. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Attribute the remaining inter-request time to guest, hypervisor and host service. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage, Board and tests, shared optical and transient WHP counter diagnostics only. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Host device timing, real NT5 and NT6 media, one Windows Large by impact with only RunOS integrations. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Record measured boundaries and retain only verified improvements. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

## S10 and S11 Vista loader result

Shared P1 05434d7de2, NXVM P2 d55a1e0ae2, runos P3 664ed30e32.
S10 consumed the S9 firmware gap. S11 used the same read-only media,
guest and SCSI path. Windows-mounted optical volume only, unknown
host cache state, visible desktop and XP disk in Overlay. No timing
of an old executable. No guest, ROM, controller or disk change.

| Diagnostic | WIM ms | VP calls ms | Nested faults sampled | Launch to last reply ms |
| --- | ---: | ---: | ---: | ---: |
| S10 attribution | 1537.04 | 959.14 | 35056 | 3900.58 |
| S10 broad prototype | 946.97 | 360.15 | 0 | 3240.71 |
| S11 ordinary RAM | 881.88 | 358.00 | 380 | 3228.64 |

Sampled WHP counters every 64 VP returns. S10 interior 4736 returns
covered 952.81 ms of host call intervals, 492.89 ms reported VP total
and 235.41 ms hypervisor runtime. S11 interior 4672 returns covered
353.28, 324.94 and 116.14 ms respectively. These are overlapping
observations, not additive CPU times. First touch dominated the gap.
S10 broad populate cost 149.37 ms for the large RAM span, plus two
unnecessary framebuffer calls removed in S11. Do not extrapolate to
unmeasured hosts. S11 process working set 1048 MiB at 2.234 s and
1069 MiB at 3.188 s for 1 GiB guest RAM. Earlier residency is a cost.

### Eight review gates

1. Exact trace spans all 2350 READ commands, LBA 4964, 70728 sectors,
   first submission through final reply. 156.64 MiB/s, 45.1% less
   wall than S9, 4750 VP returns, 2349 intervening yields, zero MPT
   IRQ. Host read 127.92 ms for 147 MiB, verification 124.90 ms,
   DMA 9.90 ms within 354.76 ms controller work. The one-second
   target was met for reads only. This is not a 500 MiB/s result.
2. Changed production lexical decisions 32 to 38. whp_update 30 to
   30, whp_map 4 to 4, new whp_populate 7. Mapping test main 13 to 13.
3. WHP owns the optional hint after successful mapping. No pin,
   lifetime extension or changed permissions. Older hosts without
   [the export](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvadvisegparange)
   retain demand paging, as does a declined hint.
4. Shared C +28/-4, test +6/-2, App source unchanged. No per-I/O work.
   No second map or CPU. One test extended in place.
5. Existing Base storage query checks address and backing. Excludes
   ROM, framebuffer, parity, remapped aliases and small regions. No
   new public API, device policy, product branch or Soft dependency.
6. Moving provider, map/unmap fault recovery and untouched last byte
   checked with 4 MiB. Ten frozen trees, 404 files and 394 entries
   verified. Reuse S4 and S9 transport coverage. No new physical USB
   or NT5 speed measurement.
7. Windows run-b5f0507e-6da9-470d-86a1-348674d43967 took 34.640 s
   including 20.611 build and 0.096 publication. Failed at stale Soft
   inventory in a private CTest root. Verified inactive slots, removed
   eight exact generated pointers only. Publication
   run-b946e188-6443-443c-8c31-633a5e0bbdd4 unchanged. Resume
   run-36e9d5b0-47c2-4991-9e3b-9bded7bb1746 passed in 32.266 s,
   tests 24.423 s. Three retained batches, 13 executed, 35 selected
   including 21 RunOS integrations. No rebuild or republication.
   Refreshed three WHP PCs and RunOS 828050 bytes (+1226), SHA256
   31822175238f38070dd18d87678437b034f21667310873e2e4ebd6133b3d9a9d.
8. Release external process I/O samples show a 161.4 MiB burst from
   +2.240 to +3.169 s. Includes other reads and sampling uncertainty.
   Only diagnostics attribute exact WIM commands. Vista Setup detected
   at 19.734 s, binary COPY of boot.wim plus bootmgr to NUL through
   conditional green success took 703 ms. S9 native 594 ms remains
   faster. Single command bounds include screen update, not evidence
   of native acceleration. Removed 32 scratch files, 6734636 bytes.
   Empty verified slot. O above 276 GiB at checks. Retain receipts,
   selected screenshot and persistent build caches.

S11 delivered. Keep the separate SSD throughput challenge open.

### M2 T35 S11 WHP ordinary RAM population

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S10. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Reduce nested faults on large optical loads without changing guest or device semantics. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | Shared P1 x86-core-whp mapping and regression, NXVM P2 NXVM/MyPC110/MyOB300 WHP releases, runos P3 preview and P4 record. No ABI, Soft or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Check real loader counters, mapping rollback and release coverage. Report resource costs and remaining throughput gap. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S12 Optical and VP cost attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S11. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Measure execution, handoff, timer, provider and DMA boundaries and locate control register intercepts. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS storage, Board, driver and tests. Shared WHP and x86-nxvm diagnostics. Explicitly scope shared changes before implementation. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Identify addressable overhead without changing guest semantics. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S13 Device validity

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S12. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Compare mounted-volume checks with media generation and test live dismount. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS storage, Board, driver and tests. Shared WHP and x86-nxvm diagnostics. Explicitly scope shared changes before implementation. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Retain generation checks wherever media identity cannot be proven. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S14 Machine handoff boundary

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S13. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Determine whether partition clock and DMA handoff can be batched at existing safe boundaries. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS storage, Board, driver and tests. Shared WHP and x86-nxvm diagnostics. Explicitly scope shared changes before implementation. No frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Account for paused-only APIs, pending control requests, APIC time and post-run semantics. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S15 Overlapping device reads

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S14. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Use the verified sequential window to overlap a bounded next device read with guest execution. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage and matching control tests, RunOS preview. No public API or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Require no stale data, correct mixed sizes, seek, short read, error and teardown. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S16 Control register attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S15. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Correlate WHP intercept deltas with port addresses and transfer sizes. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage and matching control tests, RunOS preview. No public API or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Preserve the original firmware, loader, processor semantics and command boundaries. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

## S12 through S17 work log

S12 QPC boundary instrumentation recorded 2346 complete commands,
138 MiB of the Vista loader prefix. The trailing four commands were
not available in the buffered trace. Do not compare this instrumented
interval as a full WIM result. The 1088.87 ms prefix included 386.48 ms
inside VP calls, 145.51 ms reading the Windows device, 162.05 ms
checking media and 14.85 ms DMA. The run loop also spent 80.92 ms
suspending and 71.08 ms resuming partition time, 15.91 ms arming and
9.57 ms draining the timer, 3.34 ms settling. These intervals cross
the submission boundary. Do not add them to inclusive controller
time or retroactively assign S11 residuals to individual functions.
Machine calls totaled 652.87 ms between interior samples. Subtracting
VP and partition time leaves about 114 ms including diagnostic hooks.

S13 retained generation checks on every media command. No evidence
that a volume mounted flag detects same-capacity medium replacement.
A combined device mount and forced dismount experiment was rejected
before execution. No direct image I/O. No new replacement proof.

S14 reviewed machine_routes.c, execution boundaries, driver.c and
the PCI transfer authorization path. Memory query needs a stopped or
paused owner. A synchronous transfer during a command write violates
the contract. Removing partition clock suspension across blocking host
I/O changes APIC timing. Keep those boundaries and overlap host reads
instead. No Machine API, clock policy, interrupt or device order change.

S15 queues at most one read into the consumed 512 KiB window when
another equal request would no longer fit. Reuses the existing Windows
thread pool and volume handle. No worker publishes guest state. Join
before changing position. Drain before releasing or closing. A miss
or short speculative transfer still reads the exact request. No
lookahead for uncounted media.

S16 correlated per-exit WHP control-register counters with the same
S12 read trace. Of 2345 intervals, 2208 after 31 sectors had four
intercepts each. Of 137 after 16 sectors, 98 had 932 each (91336),
37 had four and two had 924 and 928. The frequent sequence from
MPT request port C040 to timer 0608 ends at F000:754D, with the
return to C040 at F000:909C contributing zero control-register
intercepts. The endpoints do not identify each intermediate instruction.
No supported reason to skip guest mode changes or suppress CPU behavior.

### S17 P1 pause

Owner paused before performance acceptance. Retain the S11 release
664ed30e32 and its verified hash above. Source, tests and local candidate
saved together in a local Git stash. Do not publish that executable.
No product source or release change in this documentation checkpoint.

- RunOS-only full run-1f2d8221-c234-4056-969c-6f934f1ce5c8 (70.494 s)
  published candidate run-5ae15fcb-3a19-451f-9502-0b269c4966ba locally.
  Native and SP2 console attachment failed with error 6. Resume
  run-b3667fa5-badd-49e1-85ff-402a37c9d76e (29.298 s) passed SP2,
  failed native fullscreen attachment. Final continuation
  run-6beddc36-9501-4b52-a31c-fcf99a72b620 (16.206 s) passed the last
  batch at original deadlines. 30 selected, 21 integrations.
- Visible Vista Setup detection 23.734 s. Native read command took
  6047 ms. The detailed candidate trace of all 2350 loader commands
  took 6705.63 ms (20.60 MiB/s), including 5313.69 ms in media probes.
  Queue delay 8.71 ms and join 93.83 ms. Do not infer causality from
  overlapping timings. Separately, 200 device checks averaged 46.48 us
  and volume checks 50.81 us without the concurrent guest load. Normal
  read-only Windows mount with handle release only. No forced removal.
- Investigate synchronous handle contention before any further rollout.
  Keep the S11 result and the 500 MiB/s challenge distinct. No Win7
  candidate result. No acceptance or T closure. Cleared 35 owned files
  (8669596 bytes), verified empty slot. Keep receipts and build caches.

### S17 P2 Resume and probe attribution

S11 RAM advice and all guest, CPU, media-generation and controller
contracts remain intact. The paused worker shared a synchronous file
object with CHECK_VERIFY. In a complete visible Vista diagnostic
(2350 commands), 275 overlapping probes cost 3994.00 ms, including
3973.05 ms concurrent with the read. 273 exceeded 1 ms. The other
2075 took 120.53 ms in total, only one above 1 ms. Queue dispatch
was not the main wait. This establishes serialization at that boundary,
not the device driver's internal reason for each long completion.

1. One independent overlapped file object reopened from the verified
   volume, no pool callbacks. Put data first to preserve allocator
   alignment. The first unaligned async diagnostic recorded no usable
   pending transfers. With aligned 512 KiB storage 275 completed.
   A 1 MiB stream window accounts for the preceding equal-sized demand
   request. No LBA, guest identity or firmware-specific condition.
2. First through last probe, Vista LBA 4964 through 75691 inclusive,
   70728 sectors, 660.58 ms (209.12 MiB/s approximate). 138 pending
   checks 21.00 ms, 2212 others 116.54 ms. Result retrieval including
   instrumentation 0.30 ms. Submission 12.46 ms inside the gaps.
   After 2210 ordinary 31-sector requests 349.69 ms, after 138 tails
   173.27 ms. No summing overlapping counters. S11 881.88 ms includes
   the final DMA reply, missing here. 500 MiB/s requires 276.28 ms.
   The observed gaps alone exceed that budget.
3. A seek, loss, replacement or close drains the one outstanding read
   before memory reuse. No speculative result reaches a different
   stream. A failed open retains synchronous windows and a short
   read falls back to exact demand. Uncounted media remain direct.
4. Storage owns the window, no public package or frozen tree changes.
   One 1 MiB buffer per active sequential counted drive, up 512 KiB.
   No second cache, background worker or device protocol change.
5. Production +80/-24 lines including the opaque pointer, test +23/-6.
   Lexical path estimate read_blocks 11 to 16, fill 6, submit 2,
   finish 3. Extra branches handle real I/O ownership and completion.
6. Extended matching control integration with exact sector bytes,
   full and short async completion, seek and pending media loss.
   Existing transport and NT5 evidence retained. No physical USB claim.
7. Obsolete Node path in CMake cache stopped run-df005523-d3dd-4451-9481-088339a5d767
   before tests at 27.397 s. Refreshed four Node entries in that graph.
   RunOS-only run-a99ae804-5a06-490b-ae7e-1d4b3f9e2222 passed in
   46.069 s, build 11.312, publication 0.024, tests 24.389, all 21
   integrations selected. Publication run-45aa7b28-a16c-45a2-a690-48ed0ba5d09d,
   830174 bytes (+2124), SHA256
   e14821fdba9f98cde4d8a462d228b96e84aaa0085f88ede4589c955993d477a0.
8. Visible Windows 7 x86 LSI Setup on the exact published preview.
   Shift+F10, COPY /B of E:\sources\boot.wim plus E:\bootmgr to NUL
   with conditional read-ok and green screen took 630.81 ms including
   input and display. WIM alone 190502752 bytes (T34), 288.01 MiB/s
   command lower bound. Host caching unknown. XP VHD in Overlay.
   Read-only Windows virtual disk attach and handle release only.
   No ISO file streams. No isolated desktop. Vista language-screen
   input attempts without a verified prompt or success marker excluded.

P2 cac3d2e87a delivered the storage change. Visible Vista reached the
language and install pages, but Shift+F10 did not yield a verified
command prompt. The last observer found a live process and visible
window. Do not count the Windows 7 marker or S11 result for Vista.
The paused S15 executable remains rejected. Removed 44 owned scratch
files (15496393 bytes), verified empty slot, O: 275.59 GiB sampled.
Retain receipts and persistent caches. No other task inputs staged.
Keep S17 open for native Vista, final-reply timing and remaining gaps.

### M2 T35 S17 Optical qualification

Resumed by owner after [P1](../history/M2-T35-throughput.md#s17-p1-pause). [P2](../history/M2-T35-throughput.md#s17-p2-resume-and-probe-attribution) cac3d2e87a delivered independent reads and retains S11 RAM advice. P3 records qualification limits. Vista native read and final-reply timing remain open.

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S16. |
| Admission And Approval | Owner rejected device-only performance evidence. Joint delivery after implementation. |
| Objective | Qualify sequential overlap and report the loader and native read limits. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage and matching control tests, RunOS preview. No public API or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | RunOS Large once, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | Deliver guest throughput with the Windows optical device only. |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

S17 P3 f6e3388b41 reviewed after NXVM T612 S2 b1df2edfac. Close the prefetch repair with explicit transfer of both missing Vista timings to S22. No throughput waiver or technical credit for the missing samples. Owner directs one joint verification after S18 through S21.

### M2 T35 S18 Partition clock

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S17. |
| Admission And Approval | Owner approved S18 through S22 after T612 S2 b1df2edfac. Joint delivery after implementation. |
| Objective | Audit automatic VP time resume, caller pause, timer delivery and software-only service. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | P1 admission. Shared WHP private executor and Machine, affected previews and evidence in S22. No public API or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Joint Large at S22, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | 保留已有全部优化，争取客户机光驱读取速度达到500MiB/s。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S19 Control register attribution

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S18. |
| Admission And Approval | Owner approved S18 through S22 after T612 S2 b1df2edfac. Joint delivery after implementation. |
| Objective | Correlate firmware requests, WHP native returns and continuation with actual control register time. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | Temporary WHP and MPT diagnostic only. No public ABI or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Single coordinated Large at S22, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | 保留已有全部优化，争取客户机光驱读取速度达到500MiB/s。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S20 Controller handoff

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S19. |
| Admission And Approval | Owner approved S18 through S22 after T612 S2 b1df2edfac. Joint delivery after implementation. |
| Objective | Overlap single-target verification with the existing mandatory pause. Preserve DMA order and drain at service and reset. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS board, driver and matching integration. No public ABI or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Single coordinated Large at S22, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | 保留已有全部优化，争取客户机光驱读取速度达到500MiB/s。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S21 Media generation

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S20. |
| Admission And Approval | Owner approved S18 through S22 after T612 S2 b1df2edfac. Joint delivery after implementation. |
| Objective | Use the idle prefetch handle for one command-scoped generation query without changing the validity policy. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | RunOS Storage and optical tests. No public ABI or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Single coordinated Large at S22, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | 保留已有全部优化，争取客户机光驱读取速度达到500MiB/s。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### M2 T35 S22 Joint qualification

| Field | Required record |
| --- | --- |
| Identifier Mode | Continuation after S21. |
| Admission And Approval | Owner approved S18 through S22 after T612 S2 b1df2edfac. Joint delivery after implementation. |
| Objective | Qualify S18 through S21 together. Carry both Vista timing obligations, distinguish Windows 7 and report 500 MiB/s gap. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | Shared WHP P2, NXVM shared consumer release P3 if affected, RunOS source, tests and release next, then evidence. No public ABI or frozen changes. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Single coordinated Large at S22, current media evidence, eight checks, cleanup, publication and remote verification. |
| Original Owner Request | 保留已有全部优化，争取客户机光驱读取速度达到500MiB/s。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### S18 through S22 engineering results

Joint owner-approved delivery after T612 S2. S18 P1 aac5669393.
S22 P2 Shared 09b5813295, P3 NXVM d59d7ed109, P4 RunOS acd0fd32aa.
S19 through S21 use this joint evidence, with no separate release cycles.

- S18. On a local APIC WHP probe three 80 ms suspended intervals followed
  by native entry gave TSC deltas 292300, 314080 and 276640, masked timer
  counts 9999260, 9966260, 9936120 and 9908120. Repeated suspend succeeded.
  Fixed the probe register field and missing reset mapping before sampling.
  [Native entry resumes time](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvsuspendpartitiontime).
  Omit explicit resume only on ready native entry without pending stores.
  Keep explicit resume for software service and halt, and suspend on return.
  Do not credit this change for every optical command.
- S19. Visible Vista loader, separate instrumented trace, 769.0972 ms
  from first service to last reply. Between commands 4744 native exits
  (2349 each at ports 0608h and C040h, 14 at 20h, 32 other) and 9396
  software continuations. Firmware uses a timeout clock around MPT posts.
  [VP counters](https://learn.microsoft.com/en-us/virtualization/api/hypervisor-platform/funcs/whvgetvirtualprocessorcounters)
  counted 102184 control register accesses in 57.8566 ms. These are
  hypervisor counters, not that many user-mode exits.
  After 2210 reads of 31 sectors the gaps totaled 331.0074 ms with
  8840 accesses costing 8.3786 ms. After 138 tails of 16 sectors
  the gaps totaled 263.4989 ms with 93340 accesses costing 49.4722 ms
  (98 gaps with 932 accesses, 38 with four and two with 924 or 928).
  Control register handling accounts for about 19% of tail gaps.
  The post-reply interval includes guest processing. Aggregate counters
  cannot identify individual instructions. Do not bypass guest work.
- S20. Only the single-target LSI board can start a non-DMA probe at
  post before yielding. Keep Machine pause for DMA, reply and IRQ.
  End unused work at service or reset. No speculative target selection
  on multiple units, no change to PCscsi, IDE or OHCI.
- S21. The mounted device returned pending on 128/128 counted checks.
  At 10 MHz, submission totaled 10693 ticks and wait 27032 ticks.
  Use the existing idle overlapped reader to overlap this check with
  handoff. Keep demand verification when reading ahead or no reader is
  eligible. Consume the result once, preserve change counts, cancel and
  drain before release. No new handles, threads or relaxed media checks.

### S22 measurements and disposition

Visible LSI Vista loader diagnostic with final objects and only post/reply
timing. 2350 contiguous reads, LBA 4964 through 75691, 70728 sectors
(138.14 MiB), first post through final reply including DMA and IRQ
644.1911 ms, **214.44 MiB/s**. Post to reply 180.3189 ms total
(p50 57.4, p95 155.6, p99 432.9 microseconds). Inter-command gaps
463.8722 ms by subtraction. S11 881.88 ms to S22 means 26.95% less
elapsed in these samples. S17 stopped before final reply. No paired
baseline or claim of attribution to one patch. Preserve S11 RAM policy
and S17 independent reader. The one-second read goal holds. At 500 MiB/s
the entire interval would need to fit 276.28 ms. Even removing all service
would miss this target. Future work needs guest-side gap attribution.

Published RunOS, original read-only Windows DVD attachments, Overlay,
visible desktop. COPY /B of boot.wim plus bootmgr to NUL, Enter through
conditional read-ok and green display. Rates credit WIM bytes only.

| Guest | WIM bytes | ms | MiB/s | Historical ms |
| --- | ---: | ---: | ---: | ---: |
| Vista 6000 | 144849680 | 1052.95 | 131.19 | S11 703 |
| Windows 7 7600 | 190502752 | 569.70 | 318.90 | S17 630.81 |

Vista Shift+F10 did not open a prompt at language selection. Used the
recovery menu command prompt without running repair. Windows 7 used
Setup Shift+F10. Vista was 349.95 ms slower than S11. Different entry
state, unmeasured cache state and visible response delay preclude isolating
a storage regression or claiming parity from these single samples.
Keep this slower observation open as a performance limitation. Neither
command times pure device I/O. No ISO file stream, raw host disk access,
guest writes to the base disk, installation or new firmware.

### S22 eight review gates

Cumulative review follows the preceding T35 gates and S12 through S17
measurements above. Final delta aac5669393 to acd0fd32aa.

1. Integrated performance and limitations above. Both read commands
   succeeded. 500 MiB/s remains an unmet challenge.
2. Same C decision count on touched functions, zero denotes absent.
   yield 1/2, runos_optical_bus_bind 1/1, runos_scsi_reset 2/3,
   install_mpt 3/4, runos_scsi_service 0/3, run 45/44, finish_window 3/0,
   discard_window 4/4, prefetch 2/3, runos_optical_refresh 14/14,
   fill_window 5/5, read_blocks 16/17, finish_io 0/2,
   runos_optical_begin_probe 0/6, runos_optical_end_probe 0/3,
   verify_medium 0/4, whp_partition_time 3/6, check_scsi 7/7,
   check_optical_window 14/14. Decisions 106/124, maximum 45/44.
   Added decisions distinguish native entry, unambiguous target,
   pending read versus probe, short read and cancellation.
3. WHP owns clock control. Board owns dispatch and single-target binding.
   Storage owns the Windows request and window. No frozen tree edits.
4. RunOS production +65/-16 lines, tests +10/-2, Shared C +4.
   Preview 830430 to 830607 bytes. One completion path replaces the
   read-only helper. Reuse the same handle and cancel before close.
5. Machine now calls Board service instead of selecting the chip.
   Board calls Storage. No private imports, backend checks or ABI change.
6. Existing matching optical and machine cases extended in place.
   Affected Windows Large passed 35 selections (13 unit, one check,
   21 RunOS integration). Other App integration excluded by scope.
   Reuse previous NT5 and unchanged transport evidence.
7. run-865d7ac4-b17b-433f-b82c-8b17b9f5da2b 32.121 s includes
   build 19.563 s and publication 0.082 s. Stale generated CTest
   pointers for contract slots stopped testing. Removed stale pointers
   under leases and resumed publication run-271dc090-f9ff-4487-a386-38d257511d4e
   in run-59ace268-effe-4926-a5c8-c02901bc6302, 35.753 s including
   28.280 s tests. Total 67.874 s. No second build or publication.
   Three WHP PCs and preview delivered. Git review required the previous
   push receipt after P2. Recovered without repeating qualification.
8. Preserve media semantics on all transports. Only single-target MPT
   knows the target before DMA. Other paths verify on demand. Software
   continuations and halted service cannot rely on native resume.

Mount holders exited. Verified empty T35 slot after removing 14908010
bytes. Retired settled publication duplicates only, preserving caches,
receipts, journals and user media. Free space sampled 275.87 GiB after
cleanup. S22 closes T35 with recorded challenge misses. No new T admitted.

S23 reopens S22 at owner direction. The slower recovery command remains unexplained pending attribution.

### M2 T35 S23 Vista read and loader gaps

| Field | Required record |
| --- | --- |
| Identifier Mode | Corrective after S22 ce3d903806. No later T. |
| Admission And Approval | Owner reopened T35 for the 1052.95 ms command and 463.87 ms gaps. |
| Objective | Separate guest command, controller, host and VP time. Fix measured avoidable costs without changing firmware, clocks, media or guest. |
| Non-goals | No image file reads, firmware or guest changes, new drivers or OS installation. |
| Reference Baseline | T33 and T34 optical traces and published T34 preview. |
| Candidate Proposal | [Host optical throughput](../history/M2-T35-throughput-proposal.md). |
| Files And ABI Surface | P1 admission, diagnostic slot, targeted measured fixes by owner and coordinated release if changed, then audit and closure. |
| Applicable Rules | Guide reading set, shared execution, architecture, documentation, coding, media and performance rules. |
| Verification | Windows Large for all affected consumers, mapping tests, RunOS integrations only, visible NT6 measurement, reuse unchanged NT5 optical evidence. |
| Expected Markers | Verified counts and timings, preserved controller identity, safe change and release. |
| Asset Needs | Owner DVDs mounted read-only, installed NT5 disks in Overlay, 275 GiB floor. |
| Reporting Requirements | Throughput, gaps, release scope, eight gates, costs and cleanup. |
| Stop Conditions | Stale bytes, unsafe ownership, missing evidence or functional regression. |
| Exit Criteria | Explain timing boundaries and address verified causes. Preserve safety, report uncertainty, verify published hash and actual remote. |
| Original Owner Request | 把这个退化和两次控制器请求之间的463.87ms到底花在哪了彻底查清楚，能优化的全部优化掉。 |
| Similar-Issue Sweep | Review PCscsi, MPT, ATAPI and OHCI, media replacement, reset, errors and close. |

### S23 attribution

P1 61c7899fe6. S22 saved only endpoints. Its 463.8722 ms subtraction
cannot be decomposed retrospectively and the 1052.95 ms sample has no
command timestamps. A recovery menu by itself does not explain either.
Keep both observations. No old binaries, warm-ups or control runs.

Separate visible Vista diagnostics instrumented the current path to
identify contention, then extended counters for clock and exit categories.
QPC timestamps surround MPT post, service, media check, block read, reply
and WHP entry. Subtract trace writes between requests separately. The
command uses Enter to the conditional green read-ok screen. Two launches
each issued 1122 commands, 70953 sectors, 1106 full 64-sector reads.

| Vista COPY interval, ms | Fault investigation | Extended instrumentation |
| --- | ---: | ---: |
| Enter to first post | 3.05 | 3.92 |
| Post to service | 57.90 | 52.22 |
| Media verification inside service | 47.59 | 32.99 |
| Read callback including data copy | 24.93 | 22.28 |
| Other service including scatter and interrupt | 21.18 | 20.46 |
| WHP in inter-command gaps | 195.63 | 237.26 |
| Other host work in gaps | 75.11 | 65.21 |
| Logging between commands | 18.38 | 16.19 |
| Last reply to green | 40.86 | 39.20 |
| Total | 484.62 | 489.73 |

An outstanding 1 MiB prefetch monopolized the only OVERLAPPED. Even a
completed but uncollected read forced the next command onto synchronous
CHECK_VERIFY. At 137 window crossings this cost 40.09 ms (median 295 us)
versus 7.46 ms total on the other 984 interior commands (median 0.3 us).
Use one event per request on the existing reader so both operations can
be pending independently. At these crossings 27.36 ms remained. Windows
can still queue requests internally. The local difference is 12.73 ms,
not the entire historical 350 ms gap. No generation checks removed.
The last observed memory exit for all 1122 posts targeted FEBE0040h,
the LSI request doorbell. VP intervals ending in memory exits accounted
for 219.11 ms, including the guest code leading to those exits.

### S23 loader intervals

Same 2350 transfers and 70728 sectors in both traces. First trace
822.755 ms = 225.269 service + 44.058 log writes + 553.428 gaps.
Extended trace 685.379 ms = 181.246 service + 34.088 log writes +
470.045 gaps. Exclude logging only when breaking down the gaps.

| Extended trace, mutually exclusive gap intervals | ms |
| --- | ---: |
| WHP native calls ending at 0608h | 287.97 |
| WHP native calls ending at C040h | 25.96 |
| Other WHP calls including cancellation | 30.56 |
| Explicit clock resume | 46.58 |
| Completed software continuations | 19.85 |
| Other host work outside native calls | 59.13 |

A terminating port labels the whole VP interval, not the cost of the
port instruction. After the 138 short 16-sector tails, 100 intervals
with over 1 ms of native execution consumed 257.608 ms in VP calls.
The other 38 consumed 1.560 ms. Cancellation sampled 16 long intervals
at CS base 20000h including offsets 0789h and 025Ch, also flat code
outside the firmware. S19 control-register bursts fit this distribution.
These are guest execution windows, not proof of one exact guest function.
The 30.18 ms ending on cancellation includes work before the deadline.
Clock suspension (66.24 ms across command cycles) is principally after
post, so do not add it to gaps. Host remainder includes Machine,
register and timer work. Retain APIC time across software-only budgets,
pause for DMA, interrupt ordering and guest execution. Neither omitting
all device service nor removing only the 125.56 ms outside WHP from
the gaps would fit the 276.28 ms total challenge.

### S23 release and review

P2 49edbd5cbf. Preview SHA-256
613c1ede36c4c592fa75bd877016c2ba8784b386418cc2fd1f1680c5657bd9dd.
Visible LSI, Windows read-only DVD attachment, installed XP Overlay.
The original mount path stopped resolving (error 3) between investigations.
The owner media directory was found on a different volume. No ISO stream,
repair, installation or forced dismount. Final COPY to green read-ok:

- Vista 6000 recovery prompt 402.37 ms, WIM-only lower bound 343.31 MiB/s.
- Windows 7 7600 Setup prompt 521.99 ms, 348.05 MiB/s.

1. Both release observations beat S22. Same Vista recovery entry also
   yielded 484.62 ms before the fix. No causal assignment of the old
   spike to entry method, host load, volume or patch. Sampling, cache and
   volume differ. Never treat the local savings as a 650 ms speedup.
2. C counts against ce3d903806, absent zero. finish_io 2/2,
   runos_optical_begin_probe 6/5, runos_optical_end_probe 3/3,
   verify_medium 4/4, discard_window 4/6, prefetch 3/2, fill_window
   5/7, read_blocks 17/17, check_optical_window 14/14, reset 1/1,
   runos_firmware_report 5/5, finish_trace 0/2. Decisions 53/56,
   maximum 17 unchanged. Added event creation and closure distinguish
   partial allocation. A fragment needs a separator only if present.
3. Storage owns both requests and their lifetimes. No new device,
   firmware image, thread, public interface or frozen changes.
4. Production +49/-31 lines, tests +1. Preview +757 bytes to 831364.
   Share completion and cancellation. Failed event allocation preserves
   a single outstanding read and synchronous verification.
5. No new component edge. Keep MPT policy in Board, Win32 in Storage.
6. Existing optical loss case now begins a probe during prefetch.
   RunOS-only Large, eight units, check and 21 integrations passed.
   run-2edc149a-d3a5-4afe-8504-e9f41a9156c0 failed after 78.171 s.
   POST paused inside a SeaBIOS debug line, joining the fragment to
   the keyboard record. Terminate fragments on pause and reset. Port
   writes already flush a full buffer. No timeout or assertion change.
7. Changed compiled inputs required new preview qualification.
   run-5081629e-678a-4fad-a9e3-9d1861fc3b96 passed 35.809 s including
   5.000 build, 0.024 publish, 21.487 test. Review rejected the carried
   pending output array as an unpushed parent. Used EXECUTION steps 4/5,
   existing inputs and publication verifiers, exact index and parent,
   verified remote before and after. No receipt edits or automatic
   baseline advance claimed. Future Shared tooling should separate
   rebuilt paths from pending commit IDs.
8. Independent events, same validated reader. Drain both on media
   loss. Preserve synchronous fallback and demand reads on all transports.
   All holders exited. Verified empty slot after 16023662 bytes removed.
   Free space 279.79 GiB at cleanup.

S23 delivered. T35 paused for the owner-directed NXVM handoff. No next S
admitted. Retain the 500 MiB/s gap, remaining host residual and limits on
historical attribution. No Vista installation admission.

### S23 handback

Owner directed Vista installation after T612 S3. Close T35 on S23 delivery b2f34bbf7f. Keep the missed throughput challenge and attribution limits above. Reuse the S23 Large and subsequent T612 S3 Windows coverage. No new performance sample.
