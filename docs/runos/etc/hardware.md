# Hardware selection notes

The design chooses guest interfaces by driver coverage and transfer path.
The research below informs the [machine profile](../design/ARCHITECTURE.md).
It does not qualify any guest, import source or authorize firmware distribution.

## Why legacy PCI IDE with a DMA path

[QEMU's i440FX machine](https://www.qemu.org/docs/master/system/i386/pc.html)
is a precedent for PCI, an ISA bridge, legacy peripherals and PCI IDE.
Keep the conventional primary task file and interrupt path usable by early
drivers. A later PCI IDE bus master can transfer larger buffers on the same
disk. Do not require AHCI, NVMe or a paravirtual boot driver. The
[NT disk driver history](https://jeffpar.github.io/kbarchive/kb/136/Q136990/)
illustrates differences even between NT 3.5 and 3.51. Test firmware disk
reads and subsequent guest driver takeover separately.

## Firmware feasibility

The [default NXVM BIOS](../../../src/app-nxvm/firmware/README.md) belongs to
the default product. Its [boot routine](../../../src/app-nxvm/firmware/boot.asm)
tries floppy then hard disk. Its [parameter table](../../../src/app-nxvm/firmware/build.c)
uses 100 cylinders, 16 heads and 63 sectors. [Disk services](../../../src/app-nxvm/firmware/disk.asm)
lack the extended LBA path and [memory services](../../../src/app-nxvm/firmware/system.asm)
assume 15 MiB above 1 MiB. Preserve that historical product's behavior.

SeaBIOS provides an [ISA IDE fallback](https://github.com/coreboot/seabios/blob/master/src/hw/ata.c)
in its QEMU configuration when no PCI devices are enumerated, a
[CMOS fallback](https://github.com/coreboot/seabios/blob/master/src/fw/paravirt.c)
for memory discovery and [optional CD boot](https://github.com/coreboot/seabios/blob/master/src/Kconfig).
These are separate conditions. Adding even one PCI device can remove the
IDE fallback. Qualify PCI enumeration and the PCI IDE function together
before enabling that topology. Verify how the selected firmware discovers
the VGA ROM and supplies tables. Pin a revision before implementation.

## Display compatibility

See [display and GPU research](gpu-virtualization.md) for stock driver
evidence, Windows 7 Aero requirements and the proposed cross-host graphics
contract. The [M1 device study](../history/M1-T26-devices-proposal.md) retains
its separate Windows 2000 and XP stock-driver acceptance requirements.

## Guest qualification questions

| Target | What to verify |
| --- | --- |
| NT 3.1 and 3.5 | [Prior VirtualBox observations](https://www.os2museum.com/wp/installing-windows-nt-3-x-in-virtualbox/) suggest Setup CPU-family checks. Try a small disk and 32 MiB first. NT 3.1 lacks an in-box ATAPI CD driver. A preinstalled VHD avoids a CD requirement. |
| NT 3.51 and 4.0 | Verify legacy IDE, CHS translation, accessible boot partition and HAL selection with the exact service pack. |
| Windows 2000 SP2 OEM x86 | First NT acceptance target. Start with a prepared single-processor legacy IDE disk. M1 tests in-guest Setup on a separate disposable single-VHD fixture. Record source layout, boot environment and reboot continuity. |
| XP and Server 2003 | Validate PCI IDE takeover, DMA negotiation, shutdown and timer behavior. |
| Vista through Windows 7 and corresponding Server releases | Verify [ACPI firmware requirements](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/acpi-bios), APIC topology and boot drivers. Verify CPU features and paging for 32-bit x86 guests only, including PAE where used. |

The [fixed VHD layout](https://learn.microsoft.com/en-us/archive/msdn-magazine/2009/april/windows-with-c-the-virtual-disk-api-in-windows-7)
keeps the payload contiguous. Guest logical capacity excludes the footer.
A future host optical backend must validate access rights and data-sector
reads with physical and host-mounted media. No mounted disc was tested here.
