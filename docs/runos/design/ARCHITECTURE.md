# Execution model

## One process per machine

runos.exe owns one machine, its console and window, media and shutdown.
Compose in-process components. The shared Machine executor runs the runos
driver. Do not create a second CPU loop on a separate worker, a server,
a worker pool or a frontend handoff protocol. A second instance uses a
second process and separate writable storage.

## Direct Loader

Resolve the requested original loader against its boot medium. Prepare guest
RAM, firmware services, boot device identity and real-mode vCPU state. Transfer
control directly to the loader inside WHP, skipping POST and boot sector code.
Treat the file as a boot image with an entry contract. A generic PE entry or
a jump to byte zero cannot be assumed.

Start with Windows 2000 SP4 x86 I386/SETUPLDR.BIN on read-only installation
media, then NTLDR on the installed system volume. BIOS BOOTMGR is a later,
separate profile. For each profile verify placement, CS:IP, stack, segments,
drive number, inherited low-memory data and any preceding loader fixups.
Reject unknown layouts and mismatched media before entry. Record actual BIOS
calls and device accesses. Verify disk identity and geometry across firmware
and native drivers. The original guest loader owns mode changes, hardware
detection and kernel handoff.

Guest Setup partitions and writes an instance-local disk. On reset keep the
process, UI and disk, reset volatile state and resolve the next loader from
the installed volume. Reading system files from a disk image requires a
volume reader or a verified matching copy. Direct Loader alone does not
provide a host-directory filesystem.

## NXVM integration

The App owns its CLI, Direct Loader and board. Exclude the NXVM PC product
configuration and software CPU from the runos runtime. Use public chip
interfaces and typed operations across module boundaries.

Target the public emulator_machine_driver interface. Machine owns execution
coordination, input queuing and frame exchanges. The in-process driver owns
WHP, RAM, firmware, virtual time, interrupts and PC devices. Its run callback
executes the vCPU and services exits. Stop and wake must interrupt a busy
vCPU and wake an idle one. Service executor callbacks at safe boundaries.
Join execution before releasing callback targets. Release UI frame borrowers
before destroying Machine. See the [component assessment](../etc/components.md).
