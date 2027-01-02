# runos PC architecture

## Composition and ownership

One process owns one machine from launch through guest resets to shutdown.
The M0 target was a single vCPU, 128 MiB RAM, SeaBIOS, VGA with a
compatible video BIOS, dual PIC, PIT, RTC/CMOS, AT DMA wiring, PS/2 input
and one fixed VHD on legacy ATA PIO. The first guest need not have a
filesystem that Windows can mount. No optical drive, floppy, network,
audio, USB or host drive projection is present in this configuration.

```text
runos composition
  Emulator UI and Session <-> Emulator Machine executor
                                 |
                         PC Machine driver
                        /                 \
             shared x86 Machine          PC Board
             Base maps + WHP             chips and firmware wiring
                        \                 /
                         shared port and memory routes
                                  |
                         ATA -> bounded VHD -> Storage
```

The RunOS board requests a 100 microsecond PIO sector service interval
on the Machine time axis. This affects reads and writes. Immediate service
exhausted the SP2 Setup volume with log files in [T8](../history/M1-T8-sp2.md).
Command delay stays zero. Keep this policy out of Core and the shared HDC.
Measure read and write costs separately before narrowing the interval.

At power-on the Windows product reads local civil time once. The RunOS
board seeds the RTC calendar in 24-hour packed BCD with Sunday as day 1
and places the century in CMOS 32h. The guest clock then follows Machine
time, including across warm reset. No host clock polling or VHD clock file.

The diagram shows runtime data flow. For source dependencies, product
startup selects the profile and invokes the Machine composition root.
That root binds Board, firmware and storage through their contracts.
These providers never import the composition root or each other's
internals. Shared services never import App code. Inside each owner,
entry points depend on private mechanisms and those mechanisms depend
on narrower primitives. Return events through the declared contract.
Check these directions in the [task audit](../../rules/CODING.md#eight-review-gates).

| Owner | Responsibility |
| --- | --- |
| runos | Parse arguments, validate the instance, choose a stable equipment profile, compose public contracts and order shutdown. |
| Emulator | Own input queue, executor thread, actions, frame exchange and presentation. Run the PC driver on that executor. |
| Machine | Own guest time, run/wait arbitration, reset and the lifetime of borrowed physical memory. |
| Core Base | Own the physical map, port routes, execution contracts and clock conversion mechanisms. |
| Core WHP | Own host partition, vCPU, exit completion, cancellation and measured service. |
| Board and chips | Board wires addresses, interrupts and clocks. Each chip owns its registers and protocol state. |
| Media | One provider owns logical capacity and the backing lease. The controller consumes bounded sectors. |

The [Machine provider](../../../cmake/MachineProvider.cmake) already resolves
WHP at executable link time. Select x86-core-whp explicitly, require
HOST_SERVICE and check capability and final symbols. Do not rely on
the default Soft provider. The [dependency review](../etc/components.md)
distinguishes that proven mechanism from the new Board profile. Reject
unavailable hardware execution before opening a writable disk. Keep
historical CPU/FPU identities, precision waits and repeated-poll accounting
out of this profile. A bounded service interval remains necessary.

[Linear qualification](../../nxvm/etc/evidence/t599-s1.md) demonstrated
mapped storage with one diagnostic binding. [T11](../history/M1-T11-display.md)
samples the owned XRGB buffer while execution is stopped and compares
visible bits against the protected latest publication. Window derives
damage from complete frames. No slot pointer survives observation.
Never borrow the test interception
of WHP calls in production. The initial VGA and option ROM path remains
routed. Firmware POST does not depend on a new display API.

## Boot and reset

1. Open the detached image using the selected Storage medium. Direct
   requires an exclusive writable lease. Overlay shares the read-only base
   and holds modified pages privately until close, including across reset. Fail
   before guest execution on a sharing conflict or unsupported container.
2. Install RAM, VGA aperture, option ROM and system ROM with its high reset
   alias. Derive CMOS, firmware memory reporting, disk identification and
   interrupt routing from the same equipment profile. Freeze the map.
3. Enter the x86 reset vector. SeaBIOS performs POST and loads the disk boot
   sector. Guest code handles MBR, volume boot and the operating system loader.
   This supersedes Direct Loader. The App has no NT loader or registry parser.
4. On reset keep the process, UI and disk lease. Stop execution, settle
   pending device I/O, reset volatile board state and restart firmware.
   Executor reset alone does not reset devices or clear RAM.
5. On close stop admission, interrupt a busy VP or wake a waiting one,
   join execution and retire UI frame borrowers before freeing Machine.
   Release the VP and its borrowed mappings before backing memory. Surface
   write and close failures. Keep resources alive if teardown requires retry.

## Profile acceptance before Board implementation

Freeze a versioned table with one owner per range and signal. Include
RAM, aliases, MMIO, VGA and ROM extents, I/O decode, IRQ trigger and
routing, DMA channels, CPUID exposure, CMOS fields and reset defaults.
Check overlaps, gaps and absent resources against the selected firmware.
The synthetic reset probe precedes this decision and cannot define the
shipped profile. Recheck IDE discovery if PCI enumeration changes.

Keep firmware VGA and native scanout as two states of one PCI adapter.
Both use the Emulator frame exchange. Keep register access separate
from mapped RAM. Changing scanout must replace stale mode, palette
and cursor state before publishing a frame. Do not infer bus master
access from the presence of a linear aperture.

[RunVid 1.1](../history/M1-T21-display.md#s1-evidence) used the old
private PCI identity and cached BAR0 mapping. It is retired with that
identity. Historical results remain scoped to the old adapter.

[NT6 WDDM Basic](WDDM.md) uses one optional BAR3 on the existing adapter.
Board owns the transfer layout. The guest package and host consume that
contract separately. Hardware 9Ex and Glass remain unqualified.

## Disk-equipped PCI profile

With a fixed disk attached, the App installs a fixed bus-zero host
bridge, compatibility IDE and ISA bridge at slots 0, 1 and 2. The
configuration latch belongs to the session and clears on system reset.
Read CF8–CFF by byte lanes. Only a dword write to CF8 selects a cycle.
The byte reset command at CF9 remains separate. Disabled, other-bus,
absent slot and nonzero function reads return all ones.

These are virtual class devices with private IDs (5255h, devices 1–3).
No physical chipset identity or global vendor assignment is claimed.
The primary IDE function uses compatibility ports 1F0h–1F7h,
3F6h and IRQ14. [T12](../history/M1-T12-ide.md) enables bus
mastering via BAR4 with PCI command gating. The App owns descriptor
access and RAM authorization. The ATA controller owns transfers and
completion. Retain the PIO path. System firmware needs IDE when a host bridge appears.
Diskless startup retains its earlier topology.

## One evolving hardware profile

See the [display contract](../etc/display-firmware.md).
One 5255:0004 VGA display occupies slot 3. Host rendering stays independent of guest hardware identity.
BAR0 reserves a power-of-two window for 16 through 256 MiB of direct VRAM. Only the requested pages decode. BAR2+16 reads the backed byte count. Firmware controls use BAR1 I/O. [S10](../history/M1-T25-native.md#s10-independent-vbe-add-on) removed the old MMIO BAR. S19 uses a separate 32-byte I/O BAR2 for extended scanout controls. The independent NT5 miniport uses VBE. RunGuest handles settled viewport changes on updated installations.
A zero mode returns scanout to VGA. Both paths share one window. The Board defines one display independently of storage.
[Display independence](../etc/gpu-virtualization.md#display-independence)
requires identical display hardware even without a disk. Guest drivers
select modes and negotiate capabilities through the device interface.

Prefer interfaces recognized by original drivers across the NT generations.
The following are compatibility targets, not promises of chip accuracy.
Establish the initial disk boot before adding features. Preserve installed
machine identity, including controller mode and interrupt topology, across
launches. Changes affecting the installed HAL require explicit migration.

| Interface | Baseline and planned evolution | Proof before exposure |
| --- | --- | --- |
| Processor | One WHP VP at host execution speed. Consider restricted CPUID exposure for early NT. | Verify Setup and later boots with consistent feature reporting. Do not promise historical silicon behavior. |
| Platform | Legacy AT decode first. Aim for i440FX-style PCI and PIIX3-style ISA and IDE functions. | Verify PCI configuration, BARs, command bits, reset and routing against actual driver probes before advertising identities. |
| Disk | Legacy task file, LBA28 and 512-byte sectors. Retain PIO with PCI IDE compatibility mode. Use bus-master DMA for throughput. RunOS opts into [ATA48](../history/M1-T12-ide.md#s7-acceptance) on synchronous fixed media. Retain the 32-bit sector count limit and require guest driver support beyond LBA28. | BIOS and driver see the same capacity and disk. Advertise DMA only after descriptor bounds, direction, completion, IRQ, reset and error tests pass. |
| Interrupts and power | Dual 8259A for the first single-CPU target. Windows 2000 SP2 uses the [ACPI profile](../history/M1-T22-acpi.md#s1-takeover-evidence) with a 116-byte FADT, local APIC and I/O APIC. Requalify separately on XP. | Match firmware tables to implemented devices, PIC handoff, IRQ routing, timer and shutdown. ACPI is required for Vista and Windows 7 coverage. |
| Display | Standard VGA and text cells first. Optional PCI 800x600 XRGB for SP2. | Preserve planar and latch semantics. Direct mapping needs proven linear mode, coherent frame capture and a matching guest driver. |
| Input | Reuse i8042, keyboard and PS/2 mouse. | Validate A20, reset, keyboard input and mouse IRQs through guest code. |

SeaBIOS is the preferred firmware for qualification. Verify its platform
detection, CMOS memory fallback, ISA IDE probe without PCI, ROM decode,
timer calibration, A20 and VGA option ROM together. Do not infer ACPI
support from a successful POST. Record firmware provenance, build options,
license and hashes before adopting or distributing any image.

## VBE ownership

T32 places the optional SVGA device and VBE extension in x86-nxvm.
The chip owns modes, pitch, origin, bank, restore candidates, retrace
and pending flips. Capture borrows a raster and the existing VGA DAC
snapshot. The shared firmware owns INT 10h chaining and both protected
interfaces. It consumes a build profile and the chip limits. No App
or host-window dependency enters the device or firmware.

RunOS selects PCI identity, slot and branding, binds BARs, VRAM and
IRQ11, supplies the workspace hint and viewport policy, loads the ROM
and packages the guest add-ons. Legacy boards do not bind this device. Machine owns time and ordering, WHP maps ordinary
linear pixels and revokes mappings, Emulator presents completed frames.
Keep register effects and bank changes observable. See the
[service plan](../history/M1-T25-native-proposal.md#t25-remaining-sequence).

## Isolated Ethernet

ACPI routes PCI slots 8 and 9 to shared IRQ3 via separate PIC sources.
The 82557C uses a 4 KiB memory BAR and 64-byte I/O BAR over one SCB.
Machine services CU and RU work after yielding. Transfers use PCI RAM
authorization. Reset clears controller state and recreates routed links.
The optional Windows transport owns sockets. It borrows frames only during
synchronous calls at Machine boundaries. Winsock wakes the halt wait or
yields the running VP when the device listener is free. GPU completion
retains priority. No worker mutates guest memory. During receive-list
exhaustion each link can hold eight accepted frames in order. Further
arrivals drop. Start or Resume rechecks DMA permissions and descriptors
before completing transfers. Abort and reset discard the backlog.
The private peer answers DHCP, ARP and IPv4 echo on one isolated link.
Only this peer offers the MS-DHCPE 2.2.2.1 disable-NetBIOS suboption
when the vendor class is MSFT 5.0 and the parameter list requests 43.
Keep that choice out of the NIC, forwarding and future bridged networks.
See the [S27 evidence](../history/M2-T36-vista.md#s27-isolated-ethernet).

## Storage boundary

For fixed VHD validate footer cookie, type, checksum, declared size,
alignment, file extent and controller addressability. For a standard
512-byte footer and N logical sectors require file size N * 512 + 512.
Expose only sectors 0 through N-1. Reject malformed images, dynamic and
differencing VHD, VHDX and capacity overflow. Never retry as raw media.
Preserve the footer across writes, reset and reopen. Verify the last valid
sector, one past it, and offline Windows mounting with disposable media.
A stream flush alone does not establish power-loss durability.

## Guest installation and host devices

For M1 use a disposable bootable VHD with locally staged Setup files.
Keep the source readable through formatting and reboots. Launch Setup
only inside the guest. Validate the layout on original media before
documenting it as supported. Never infer installation from booting
a prepared system or ask the host to mount an active guest disk.

T40 S10 keeps the PCI aperture at 0x80000000 for 1024 and 2048 MiB.
The 4096 MiB x86 profile moves it to 0xE0000000. The top 512 MiB
is reserved for PCI and system resources, without RAM remapping.
CMOS and Machine advertise the low RAM boundary. Firmware reserves
its tables inside that limit. ACPI and PCI BAR decoding share the
aperture and DMA stays inside actual Machine RAM.

T34 retains 1 GiB. Windows virtual/SCSI optical targets use slot 6
INTA on IRQ5. Product requires scsi_controller in the INI. Select
Am53C974 (pcscsi) or Fusion MPT 53C1030 (lsi) before POST. Both
support targets 0 through 6, one LUN each. Board owns PCI mapping,
IRQ and checked RAM transfers. Queue DMA after the current CPU access.
Only OHCI and MPT can DMA into ordinary E-segment RAM for the
firmware's queues and replies. F-segment remains excluded.
Use the pinned Debian 256 KiB SeaBIOS at reset, with its high alias
and low shadow, and unchanged VGA image. Supply fw_cfg bootorder
paths for occupied fixed positions and potential USB ports. Firmware
matches currently present targets during POST and again after reset.
Media signatures, operating system and boot order cannot change buses.
Secondary IDE serves two other non-USB drives or SCSI overflow. With
ACPI off, expose only two launch-time optical drives on IDE.
ACPI slot 5 INTA maps OHCI to IRQ10. The executor owns root port
changes, control and bulk lists and done queue DMA. USB optical devices
and additional host discs use eight virtual full-speed ports. The shared
MMC command engine owns per-disc sense, locking and local unload.
The optional x86-nxvm optical chip target owns that engine, the ATAPI
task file, PCscsi, MPT SPI, OHCI and USB bulk-only transport. Storage
owns the read-only Windows handles and lends sector providers. Board
binds drive identities, PCI functions, IRQs and RAM transfers, including
IRQ15 and secondary IDE DMA through the existing PRD path. Disconnect
a USB provider on the executor before releasing its handle. The first free unit is used
in letter order. Without an optical device the channel stays disconnected.
Host media changes retain the device position. The firmware uses El Torito.
There is no ISO parser. Floppy discovery stays in M4. For host directories and volume
roots, start with read-only filesystem projection. Never expose raw host
disks implicitly. Guest drive letters are assigned by the OS. Defer writable
projection, NTFS synthesis and persistent differencing disks.

[Execution and measurement](PERFORMANCE.md) · [Hardware research](../etc/hardware.md)
