#include "ohci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"

void runos_ohci_reset(runos_ohci *hc)
{
    x86_ohci_reset(hc->chip);
    hc->scan = 0;
}

void runos_ohci_close(runos_ohci *hc)
{
    x86_ohci_destroy(hc->chip);
    for (unsigned i = 0; i < X86_USB_PORTS; ++i)
        runos_optical_close(&hc->drives[i]);
}

static lib_bool bound(const runos_ohci *hc, lib_u32 number, lib_u32 letters)
{
    for (lib_size i = 0; i < hc->fixed_count; ++i)
        if (hc->fixed[i]->number == number && (letters & (1u << (hc->fixed[i]->letter - 'A'))))
            return LIB_TRUE;
    for (unsigned i = 0; i < X86_USB_PORTS; ++i) {
        const runos_optical *drive = &hc->drives[i];
        if (drive->letter && drive->number == number) return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void scan(runos_ohci *hc)
{
    const lib_u32 present = runos_optical_letters();
    lib_u32 letters = present & ~hc->reserved;
    lib_u32 added = letters & ~hc->letters;
    hc->letters &= letters;
    for (unsigned i = 0; i < X86_USB_PORTS; ++i) {
        runos_optical *drive = &hc->drives[i];
        if (!drive->letter || (letters & (1u << (drive->letter - 'A')))) continue;
        x86_ohci_connect(hc->chip, i, LIB_NULL);
        runos_optical_close(drive);
        drive->letter = 0;
    }
    for (char letter = 'A'; added; ++letter, added >>= 1) {
        if (!(added & 1u)) continue;
        unsigned i = 0;
        while (i < X86_USB_PORTS && hc->drives[i].letter) ++i;
        if (i == X86_USB_PORTS) break;
        runos_optical drive;
        if (!runos_optical_probe(&drive, letter)) continue;
        if (bound(hc, drive.number, present)) {
            runos_optical_close(&drive);
            continue;
        }
        hc->drives[i] = drive;
        hc->letters |= 1u << (letter - 'A');
        x86_optical source = runos_optical_source(&hc->drives[i]);
        x86_ohci_connect(hc->chip, i, &source);
    }
}

lib_bool runos_ohci_service(runos_ohci *hc, lib_u64 ticks)
{
    if (ticks >= hc->scan) {
        scan(hc);
        hc->scan = ticks + 500000000u;
    }
    return x86_ohci_service(hc->chip, ticks, (hc->endpoint.pci.command & 4u) != 0);
}

static lib_status query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status read_mmio(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const runos_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 value = x86_ohci_read(hc->chip, index);
    lib_memory_copy(lib_uptr_to_pointer(dest), (lib_u8 *)&value + (address & 3u), bytes);
    return LIB_STATUS_OK;
}

static lib_status write_mmio(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    runos_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 value = 0;
    lib_memory_copy((lib_u8 *)&value + (address & 3u), lib_uptr_to_pointer(source), bytes);
    x86_ohci_write(hc->chip, index, value);
    return LIB_STATUS_OK;
}

lib_status runos_ohci_install(runos_pci_bus *bus, runos_ohci *hc)
{
    hc->endpoint.pci = (runos_pci_function){
        .identity = 0x00055255u, .class_revision = 0x0c031010u,
        .interrupt = bus->power->usb_irq, .wired_irq = RUNOS_USB_IRQ,
        .master_capable = LIB_TRUE, .bars = {{.bytes = 4096, .owner = hc}}
    };
    hc->chip = x86_ohci_create(runos_optical_bus_bind(&hc->endpoint, bus), 0x00065255u);
    if (!hc->chip) return LIB_STATUS_NO_MEMORY;
    bus->slots[5] = &hc->endpoint.pci;
    const x86_core_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = 4096,
        .callbacks = {read_mmio, write_mmio, query},
        .mode = X86_CORE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, hc);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_machine_set_memory_device_range(bus->core, hc, 0, 0);
}
