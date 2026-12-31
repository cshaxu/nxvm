#include "ohci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"

void app_runos_board_ohci_reset(app_runos_board_ohci *hc)
{
    ibmpc_hardware_chips_optical_ohci_reset(hc->chip);
    hc->scan = 0;
}

void app_runos_board_ohci_close(app_runos_board_ohci *hc)
{
    ibmpc_hardware_chips_optical_ohci_destroy(hc->chip);
    for (unsigned i = 0; i < IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS; ++i)
        app_runos_storage_optical_close(&hc->drives[i]);
}

/* Preserve a controller slot across host letter changes. The device
 * number, not its current volume or letter, names an attached drive. */
static lib_bool app_runos_board_retain(app_runos_storage_optical *drive, app_runos_storage_optical *found, lib_size count)
{
    for (lib_size i = 0; i < count; ++i) {
        if (!found[i].letter || found[i].number != drive->number || found[i].bus != drive->bus) continue;
        drive->letter = found[i].letter;
        app_runos_storage_optical_close(&found[i]);
        found[i].letter = 0;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void app_runos_board_scan(app_runos_board_ohci *hc)
{
    const lib_u32 present = app_runos_storage_optical_letters();
    if (present == hc->letters) return;
    hc->letters = present;
    app_runos_storage_optical found[26];
    lib_size count = app_runos_storage_optical_discover(found, 26, LIB_FALSE);
    for (lib_size i = 0; i < hc->fixed_count; ++i) {
        app_runos_storage_optical *drive = hc->fixed[i];
        if (app_runos_board_retain(drive, found, count)) continue;
        app_runos_storage_optical_close(drive);
        drive->letter = 0;
    }
    for (unsigned i = 0; i < IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS; ++i) {
        app_runos_storage_optical *drive = &hc->drives[i];
        if (!drive->letter || app_runos_board_retain(drive, found, count)) continue;
        ibmpc_hardware_chips_optical_ohci_connect(hc->chip, i, LIB_NULL);
        app_runos_storage_optical_close(drive);
        drive->letter = 0;
    }
    unsigned port = 0;
    for (lib_size i = 0; i < count; ++i) {
        if (!found[i].letter) continue;
        while (port < IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS && hc->drives[port].letter) ++port;
        if (port == IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS) {
            app_runos_storage_optical_close(&found[i]);
            continue;
        }
        hc->drives[port] = found[i];
        ibmpc_hardware_chips_optical_device source = app_runos_storage_optical_source(&hc->drives[port]);
        ibmpc_hardware_chips_optical_ohci_connect(hc->chip, port, &source);
    }
}

lib_bool app_runos_board_ohci_service(app_runos_board_ohci *hc, lib_u64 ticks)
{
    if (ticks >= hc->scan) {
        app_runos_board_scan(hc);
        hc->scan = ticks + 500000000u;
    }
    return ibmpc_hardware_chips_optical_ohci_service(hc->chip, ticks, (hc->endpoint.pci.command & 4u) != 0);
}

static lib_status app_runos_board_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes <= 4u - (address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_board_read_mmio(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)observe;
    const app_runos_board_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 value = ibmpc_hardware_chips_optical_ohci_read(hc->chip, index);
    lib_memory_copy(lib_uptr_to_pointer(dest), (lib_u8 *)&value + (address & 3u), bytes);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_write_mmio(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    app_runos_board_ohci *hc = owner;
    unsigned index = (address & 4095u) / 4;
    lib_u32 value = 0;
    lib_memory_copy((lib_u8 *)&value + (address & 3u), lib_uptr_to_pointer(source), bytes);
    ibmpc_hardware_chips_optical_ohci_write(hc->chip, index, value);
    return LIB_STATUS_OK;
}

lib_status app_runos_board_ohci_install(app_runos_board_pci_bus *bus, app_runos_board_ohci *hc)
{
    hc->endpoint.pci = (app_runos_board_pci_function){
        .identity = 0x00055255u, .class_revision = 0x0c031010u,
        .interrupt = bus->power->usb_irq, .wired_irq = APP_RUNOS_BOARD_USB_IRQ,
        .master_capable = LIB_TRUE, .bars = {{.bytes = 4096, .owner = hc}}
    };
    hc->chip = ibmpc_hardware_chips_optical_ohci_create(app_runos_board_optical_bus_bind(&hc->endpoint, bus), 0x00065255u);
    if (!hc->chip) return LIB_STATUS_NO_MEMORY;
    const app_runos_board_ports *ports = bus->power->ports;
    for (unsigned i = 0; ports && i < ports->config.count; ++i) {
        app_runos_board_usb_serial_init(&hc->serial[i], ports->config.usb[i]);
        ibmpc_hardware_chips_optical_ohci_attach(hc->chip,
            IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS + i, &hc->serial[i].function);
    }
    app_runos_board_scan(hc);
    bus->slots[5] = &hc->endpoint.pci;
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = 4096,
        .callbacks = {app_runos_board_read_mmio, app_runos_board_write_mmio, app_runos_board_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, hc);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, hc, 0, 0);
}
