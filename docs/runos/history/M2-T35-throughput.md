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
