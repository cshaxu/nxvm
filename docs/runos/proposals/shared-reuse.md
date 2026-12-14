# Shared PC reuse proposal

Status is open for the Shared owners. These are unnumbered changes for
review. [Evidence](../etc/components.md) identifies the current dependencies.

## Ordered changes

| Priority | Boundary and proposed change | Proof and stop condition |
| --- | --- | --- |
| First independent change | In x86-nxvm make Board media values and display/input declarations consumable without linking board-base. Review keyboard_mapper.c and public media headers. Keep one declaration per type. | Link tiny non-Soft consumers of both leaves, inspect final link maps and test standalone builds. If declarations already suffice, remove only the redundant dependency. |
| Required for whole-board reuse | Coordinate with T594. Split backend construction from Board attachment. Resolve portable Machine services once per linked backend. Share route installation, firmware aliases and teardown. | Compare both graphs with identical device configuration. Inject failure at each registration, verify rollback, no dangling callbacks and no Soft CPU/FPU symbols in the WHP executable. Include observable builds. |
| Required for native speed | Share control, reset, input and frame exchange. Select the existing software budgets or WHP service/deadline policy at composition. Leave debugger and historical pacing optional. | Exercise busy cancellation, IF-clear halt, IRQ after HLT, reset, NMI, DMA visibility, zero ticks and pause. Compare ordered device effects and output, not identical instruction counts. |
| First disk | Add a fixed-VHD extent to the media path. Keep file semantics in Storage and the existing raw geometry rules for historical images. | Test identical raw and VHD payload sectors, last-sector bounds, malformed footer rejection, exclusive open, reconnect and host offline round trip. |
| After evidence | Evaluate PCI IDE DMA, timer cost and linear framebuffer separately. Share a mechanism only where hardware semantics match. | Require fixed-work measurements plus correct state, clock and pixel results before accepting throughput changes. |

Guard against a fake abstraction. Moving software-only scheduling into Base,
renaming x86-core-machine or adding a universal table of optional callbacks
does not establish replaceability. Prefer the existing link-selected executor
and concrete shared operations. Keep Soft-only observation tests intact.

## Consumer regression matrix

| Consumer | Preserve | Focused proof |
| --- | --- | --- |
| Default NXVM | Project BIOS, PC monitor, software speed choices and raw disks | DOS prompt, input and disk write, breakpoint and reset |
| My5160 | XT PPI, keyboard, XT storage and refresh | ROM POST, keyboard, transfer and refresh ordering |
| My5170 | AT wiring and WD1003 timing | Setup input, reset, CHS and command deadlines |
| MyDeskPro386 | Compaq controller and memory decode | Dual-drive routing, alias boundaries, write observers and A20 |
| MyPC110 | Portable chipset, cards and custom display | Bank transitions, card I/O and stable display checkpoint |
| MyOB300 | Firmware windows, card and display | Same input hashes, Main image and pause/resume on each qualified backend |
| runos | Unthrottled execution and one isolated disk | SeaBIOS POST, boot marker, IRQ wake, disk persistence and clean shutdown |
| MyRaidenII | Existing software Machine consumer | Rebuild and exercise V30 behavior after common Machine changes |
| MyNES | Emulator and Lib only | Verify input, presentation and shutdown if common layers change. Keep its link free of x86 dependencies. |

Use the repository's product gates in addition to these focused checks.
Record unavailable firmware or media as missing evidence. Do not infer
compatibility from another model's boot or a matching screenshot alone.
