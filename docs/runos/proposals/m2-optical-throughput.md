# M2 host optical throughput

Follow [T34](../history/M2-T34-boot.md) before Vista installation.
Aim for SSD-class sequential reads from Windows-mounted DVDs. Measure
the guest against the same Windows optical device on the same host.
Preserve [host mapping and boot](../README.md#host-optical-drives).

## Scope

Use the read-only Windows CD-ROM device as the sole data source, including
for mounted images. No backing-file lookup, ISO path, direct image read,
guest helper, driver change or controller substitution. If the device
stack itself proves limiting after optimization, report the evidence and
return for an owner decision before considering a separate file path.
Keep physical media results distinct from mounted image results.

RunOS Storage owns discovery, handles, media validity and host I/O.
Board owns PCI routing, DMA authorization and interrupts. Keep guest
protocols in the existing x86-nxvm optical models. Admit any shared
changes explicitly with their consumers. Preserve frozen trees.

## Candidate stages and convergence ledger

| Stage | Work and exit evidence |
| --- | --- |
| S1 Device ceiling and attribution | Time host reads of matching LBA ranges with observed request sizes and larger sequential blocks. Separate media checks, seek, read, CPU, DMA, guest waits and other work. Record request sizes, contiguous runs, VM exits, yields, interrupts and segments per command. |
| S2 Media and read efficiency | Eliminate redundant capacity queries and proven redundant verification. Preserve replacement detection including same-size swaps. Evaluate offset reads, bounded sequential read-ahead and reuse. Show useful bytes, actual host bytes, call counts and random access impact. |
| S3 Completion and scheduling | Where measured stalls justify it, overlap prefetch with consumption using existing Windows facilities. Trace PCscsi and LSI DMA, ATAPI PIO/DMA and OHCI scheduling separately. Remove proven redundant boundary crossings without changing guest protocol or interrupt order. |
| S4 Integrated release | Compare the released preview to the device ceiling. Check each transport, firmware handoff, hotplug, failures, responsiveness and cleanup. Record remaining limits and eight review findings before Vista installation. |

Keep speculative buffers proportional to active sequential readers.
Stop read-ahead on seeks. A failed speculative read must not fail a
valid requested range. Never serve stale bytes after replacement or
logical eject. On reset, removal and shutdown drain or cancel pending
work before releasing storage. Only the executor commits guest memory,
completion and IRQ state. Preserve per-drive sense, lock, unit attention,
bus-master checks, RAM boundaries and exact completion counts.

## Measurement and acceptance

[T33](../history/M2-T33-storage.md) measured 21.20 guest seconds for
144849680 bytes plus a hot-drive lookup. [T34](../history/M2-T34-boot.md)
reported a Windows 7 lower bound of 4.93 MiB/s and a separate partial
trace of 3990 READ(10) commands including Setup traffic. Neither is a
matched storage-only measurement.

Use a monotonic host clock and verified byte counts. Time first request
through final completion separately from guest file copy, directory
queries, AutoPlay, Setup decompression and observer delay. Identify cache
state and distinguish physical, cached and unknown reads. Record host
CPU, elapsed time, MiB/s, guest/device ratio, idle overhead, read latency
tails, attach-to-readable delay and Setup source readiness. Report
overlapping times separately. No historical build reruns or synthetic
success. Challenge mounted sequential reads at 100 MiB/s then 500 MiB/s
where the device permits. Explain gaps against measured limits per bus.

Verify installed Windows 2000 SP2 and XP SP3 in Overlay with PCscsi,
Vista and Windows 7 x86 Setup with LSI, ATAPI and USB optical checks
under the [T34 contract](../history/M2-T34-boot-proposal.md). Include
actual boot.wim reads, mixed drives, nonsequential reads, end of media,
read errors, removal during transfer, reinsertion, reset and normal exit.
Preserve boot order, identities, native driver takeover and guest inputs.
Use the [media policy](../etc/operations/policy/source-policy.md#local-test-disks).
Keep targeted diagnostics separate from one joint impact-scoped Windows
delivery with RunOS-only integrations. Report unavailable physical USB
evidence. Lost coverage, stale data, unexplained regression or missing
attribution blocks closure.
