# RunOS candidate contracts

[Queue](../states/QUEUE.md) owns the order. These are unadmitted proposals.
The [dependency review](../etc/components.md) distinguishes verified
components from product work. The [roadmap](../design/ROADMAP.md) owns
milestone exits.

For each package use the previous acceptance as entry evidence. Start
with the Td S4 graph for the first package. The two paragraphs below
each heading describe proposed stages and their combined exit. Scope
each implementation delivery to a tested change and its evidence.
Apply the [seven review gates](../../rules/CODING.md#seven-review-gates)
to every stage. Select a [verification tier](../../rules/EXECUTION.md#verification-tiers)
per round and finish every S with Large and a seven-gate self-audit.
Specify the workload, source-to-test map, non-overlapping
commands and time limits before execution.
Run each stage's required gates before advancing. Keep review and
closure separate under [Execution](../../rules/EXECUTION.md).

RunOS owns App wiring and product tests. Stop at a reproducible caller
before proposing any shared change. Declare affected targets separately.
Preserve the P57 eight-tree freeze, Soft timing, Machine contract parity
and all 19 existing release artifacts. Use the [source policy](../etc/operations/policy/source-policy.md)
before firmware or media work. No protected content belongs in Git.

## App and Machine

Use the existing root provider and an App-local Windows x64 target. Check link
maps, capability failure before acquiring media and the same consumer object
against both Machine providers. Production must exclude the Soft CPU and FPU.

Bind 128 MiB, a reset alias and a synthetic ROM. Verify a guest-written
signature, HLT, a second reset, partial creation failure and cleanup retry. No
external firmware or disk.

## Execution and lifecycle

Use the synthetic guest for busy execution, masked HLT, IRQ, NMI, pause,
resume and stop. Distinguish host wake requests, measured service and guest
time. Leave historical poll compensation and CPU-rate matching disabled.

Measure drift, idle CPU and cancellation tails through Emulator. Check exact
effects, frozen pause time, VP recreation and no stale callback. Block on
spinning idle, lost wake or unbounded stop.

## Hardware profile

Review the address map, port ranges, IRQ/DMA assignments, reset ordering,
CPUID exposure, CMOS, BIOS discovery, VGA and disk resource reservations.
Check the selected firmware requirements before freezing the layout.

Produce one versioned resource table and conflict tests for overlaps, aliases
and absent devices. Reserve expansion space for PCI BARs, LFB, ACPI and APIC.
Do not enumerate unimplemented hardware.

## PC Board

Compose existing chip owners through public Board and Machine routes. Verify
PIC cascade, PIT edges, RTC reporting, ISA DMA arbitration, 8042, A20 and PS/2
delivery with synthetic probes.

Compare traces with the frozen table across resets. Require ordered memory
effects and interrupts. Leave the FDC and optical drive absent.

## Firmware and VGA

Qualify system and VGA ROM provenance, build inputs, hashes, reset mapping and
option ROM discovery. Check serial progress, ordered VGA access and keyboard
interaction.

Require correct memory reporting, the expected no-boot-device outcome, reset
back to POST and clean stop. An unidentified ROM or a silent hang blocks M0.

## Fixed VHD

Exercise an exclusive lease and validated fixed extent on disposable images.
Cover malformed footers, 512-byte sector limits, capacity overflow,
conflicting opens, write errors, flush and close.

Verify first and last sectors, rejection past the end, unchanged footer and an
offline Windows mount after release. Preserve existing raw callers. Never use
a raw fallback.

## IDE and DOS

Wire legacy ATA with LBA28 and coherent CHS, CMOS and BIOS reporting. Trace
status, data transfers, IRQ, failure and reset between sectors.

Boot a DOS VHD through the original MBR to a prompt. Write a marker, reboot,
exit, reopen and verify both marker and footer. Hold the disk lease through
reset.

## Display and input

Exercise VGA text and graphics, Console and Window, keyboard and mouse, focus
changes and reset. Compare actual client pixels and recorded input at matched
generations.

Evaluate VBE and a linear aperture against the routed path. Document the
driver, dirty-handoff and lifetime requirements or a concrete limitation. No
direct access to planar, banked or latched VRAM.

## Machine performance

Run the [performance matrix](../design/PERFORMANCE.md#qualification-gates) after functional acceptance. Compare matched work against recorded early baselines.

Publish distributions, raw samples, host configuration and correctness
evidence. Resolve unexplained regressions and failed control or persistence
checks before NT boot.

## Windows boot

Use an identified, compatible preinstalled SP4 x86 VHD. Record BIOS disk
reads, NTLDR, kernel and HAL progress and handoff to the installed IDE driver.

Prove system-volume access after driver takeover and repeat cold boot with
stable device identity. A boot logo alone is insufficient.

## Windows desktop

Check rendered desktop content, keyboard, mouse, file writes and reads.
Exercise pause, resume, guest restart, shutdown and a new process.

Verify persistent guest state and intact disk bounds. Record HAL, service pack
and drivers. Keep this preinstalled result distinct from Setup.

## Windows Setup

On a disposable bootable VHD, stage authorized local installation files
separately from the destination. Verify a supported in-guest launch method and
source accessibility across partition selection and every reboot.

Observe original Setup phases through first desktop and an independent cold
boot. No host Setup process, second disk or optical dependency. If the source
cannot survive installation, record the exact blocker and revisit the layout
before acceptance.

## Windows qualification

Compare preinstalled and newly installed systems separately. Define duration,
repeat count and limits before running application, sustained-load, idle and
restart trials.

Require matched application results, responsive input, bounded shutdown,
correct guest time and durable writes. Preserve failures and reconcile the M1
controls before closing M2.

## Consumer regression matrix

| Consumer | Preserve | Focused proof |
| --- | --- | --- |
| Default NXVM | Project BIOS, PC monitor, software speed choices and raw disks | DOS prompt, input and disk write, breakpoint and reset |
| My5160 | XT PPI, keyboard, XT storage and refresh | ROM POST, keyboard, transfer and refresh ordering |
| My5170 | AT wiring and WD1003 timing | Setup input, reset, CHS and command deadlines |
| MyDeskPro386 | Compaq controller and memory decode | Dual-drive routing, alias boundaries, write observers and A20 |
| MyPC110 | DSTN, chipset and cards | Bank transitions, card I/O and stable display checkpoint |
| MyOB300 | Firmware windows, card and display | Same input hashes, Main image and pause/resume on each qualified backend |
| runos | Unthrottled execution and one isolated disk | SeaBIOS POST, boot marker, IRQ wake, disk persistence and clean shutdown |
| MyRaidenII | Existing software Machine consumer | Rebuild and exercise V30 behavior after common Machine changes |
| MyNES | Emulator and Lib only | Verify input, presentation and shutdown if common layers change. Keep its link free of x86 dependencies. |

Use the repository's product gates in addition to these focused checks.
Record unavailable firmware or media as missing evidence. Do not infer
compatibility from another model's boot or a matching screenshot alone.
