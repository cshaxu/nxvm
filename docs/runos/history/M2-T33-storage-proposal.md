# M2 shared optical devices and storage controllers

T33 [delivered](M2-T33-storage.md) after [T32](../history/M2-T32-svga.md). Preserve [T31 behavior](../history/M2-T31-optical.md)
while making the guest hardware independently usable from x86-nxvm.
Leave boot priority, firmware support and VHD-independent selection to
[optical boot and handoff](../proposals/m2-optical-boot.md).

## Ownership

| Owner | Responsibility |
| --- | --- |
| RunOS storage and product | Windows discovery, device identity, drive letters, handles, media queries, scan cadence, deduplication, mapping and removal policy |
| RunOS board | Instantiate controllers, attach and detach drives, select PCI topology, BAR placement, IRQ routing and DMA connections |
| x86-nxvm | One MMC engine, ATAPI packet channel, AMD PCscsi, OHCI root hub and USB bulk-only optical transport |

Expose only media presence, capacity, change generation and batched
reads of 2048-byte sectors through a borrowed provider. Keep handles
with the provider. Keep sense, locking and logical unload per drive.
Distinguish empty media, replacement and read failure. Detach before
releasing the provider. OHCI receives port changes without scanning
host letters. No App types, Windows APIs or host policy in shared code.

Reuse existing IRQ, ATA and DMA facilities. Extract only the PCI bus
mechanisms required by actual controllers after tracing their consumers.
Keep board-specific assignments outside chip models. No parallel PCI
stack, dependency on RunOS, new storage backend or frozen tree change.
Historical boards do not acquire devices or mandatory link inputs.

## Candidate S sequence

1. Inventory T31 production and test paths. Map PCI, DMA, IRQ, reset,
   buffer and provider ownership. Record the migration and evidence
   ledger by device, with source, replacement, test and remaining gaps.
2. Move MMC and ATAPI with matching tests. Verify packet phases,
   PIO and DMA, per-unit sense, lock, eject and media replacement.
3. Separate the necessary PCI mechanisms and migrate AMD PCscsi.
   Verify target selection, FIFO, DMA completion, IRQ and reset.
4. Move OHCI and USB bulk-only optical transport. Return discovery to
   RunOS. Test attach, removal during transfer, stale completions,
   reinsertion and controller reset.
5. Audit all consumers, remove superseded implementations and verify
   standalone and product delivery. Update architecture and ownership.

## Acceptance

Build and test x86-nxvm without App headers or Windows drive access.
Match production and test ownership. Check historical link boundaries,
frozen identities and all eight quality gates. Group changes before
one impact-scoped Windows qualification with RunOS-only integration.

Use installed Windows 2000 SP2 and XP SP3 in Overlay. Check T31 bus
identities, multiple drives, file contents, media changes, hotplug,
reset, shutdown and handle release. Repeat the existing Vista x86 IDE
Setup boot checkpoint. Separate virtual-media evidence from physical
USB observations. Follow the [media rules](../etc/operations/policy/source-policy.md#local-test-disks).
Compare boot time, read throughput, idle cost and hotplug latency with
available T31 evidence. Record build and test cost and code size changes.
Block on lost functionality, remaining duplicate models, ownership
leaks or unexplained regressions. Hand off the verified controller and
target inventory to the next task.

## Convergence ledger

Freeze at S1. Track evidence and disposition in T33 history.

| Row | T31 source | Destination | Proof |
| --- | --- | --- | --- |
| M | mmc and storage/optical | shared optical target and borrowed provider | sectors, sense, generation, lock, empty and read errors |
| A | atapi and ide | packet channel and App bus master | signatures, PIO, DMA, IRQ15, reset |
| S | scsi and transfer | PCscsi and board PCI services | FIFO, selection, bounded DMA, reset, two DVDs |
| U | ohci and usb_disc | OHCI and bulk-only transport | attach, detach, reset, completion, reinsert |
| H | main and session | host storage and topology | identity, handles, scan schedule, failure cleanup |
| G | released guests | Windows release | both NT5 guests, Vista IDE boot, timings and limits |
| B | build and checks | opt-in library | standalone, both ABIs, historical isolation and frozen trees |
