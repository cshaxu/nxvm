#include "optical_pci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"

static void app_runos_board_level(void *context, lib_bool asserted)
{
    app_runos_board_optical_pci *endpoint = context;
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(endpoint->pci.interrupt);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(endpoint->pci.interrupt);
}

static lib_bool app_runos_board_dma(void *context, lib_u32 address, void *data, lib_size bytes,
    lib_bool to_memory)
{
    app_runos_board_optical_pci *endpoint = context;
    return app_runos_board_pci_transfer(endpoint->bus, &endpoint->pci, address, data, bytes,
        to_memory ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE :
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static void app_runos_board_yield(void *context)
{
    app_runos_board_optical_pci *endpoint = context;
    if (endpoint->single_target) app_runos_storage_optical_begin_probe(endpoint->single_target);
    x86_core_base_machine_yield_budget(endpoint->bus->core);
}

ibmpc_hardware_chips_optical_bus app_runos_board_optical_bus_bind(app_runos_board_optical_pci *endpoint, app_runos_board_pci_bus *bus)
{
    endpoint->bus = bus;
    endpoint->single_target = LIB_NULL;
    return (ibmpc_hardware_chips_optical_bus){app_runos_board_level, app_runos_board_dma, app_runos_board_yield, endpoint};
}

lib_bool app_runos_board_scsi_service(app_runos_board_scsi *s)
{
    if (!s->lsi) return ibmpc_hardware_chips_optical_scsi_service(s->chip);
    const lib_bool serviced = ibmpc_hardware_chips_optical_mpt_service(s->mpt);
    if (s->endpoint.single_target) app_runos_storage_optical_end_probe(s->endpoint.single_target);
    return serviced;
}

void app_runos_board_scsi_reset(app_runos_board_scsi *s)
{
    if (s->endpoint.single_target) app_runos_storage_optical_end_probe(s->endpoint.single_target);
    if (s->lsi) ibmpc_hardware_chips_optical_mpt_reset(s->mpt);
    else ibmpc_hardware_chips_optical_scsi_reset(s->chip);
}

static lib_status app_runos_board_in32(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    *value = ibmpc_hardware_chips_optical_mpt_read(owner, port & 255u);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_out32(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if (bytes == 4) ibmpc_hardware_chips_optical_mpt_write(owner, port & 255u, value);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes == 4 && !(address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_board_read32(void *owner, lib_u32 address, lib_uptr dest, lib_uptr bytes, lib_bool observe)
{
    (void)bytes;
    if (observe) return LIB_STATUS_UNSUPPORTED;
    lib_u32 value = ibmpc_hardware_chips_optical_mpt_read(owner, address & 0xfffu);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, 4);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_write32(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    (void)bytes;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), 4);
    ibmpc_hardware_chips_optical_mpt_write(owner, address & 0xfffu, value);
    return LIB_STATUS_OK;
}

static lib_status app_runos_board_install_mpt(app_runos_board_scsi *s, app_runos_board_pci_bus *bus, const ibmpc_hardware_chips_optical_device *drives)
{
    static const char board_name[16] = "RunOS SPI";
    s->mpt = ibmpc_hardware_chips_optical_mpt_create(
        app_runos_board_optical_bus_bind(&s->endpoint, bus), drives, s->units, board_name);
    if (!s->mpt) return LIB_STATUS_NO_MEMORY;
    if (s->units == 1u) s->endpoint.single_target = s->drives;
    s->endpoint.pci = (app_runos_board_pci_function){
        .identity = 0x00301000u, .class_revision = 0x01000001u,
        .interrupt = bus->power->scsi_irq, .wired_irq = APP_RUNOS_BOARD_SCSI_IRQ,
        .master_capable = LIB_TRUE, .bars = {
            {.bytes = 256, .io = LIB_TRUE, .owner = s->mpt, .ports = {.read = app_runos_board_in32, .write = app_runos_board_out32}},
            {.bytes = 65536, .owner = s->mpt}
        }
    };
    bus->slots[6] = &s->endpoint.pci;
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = APP_RUNOS_BOARD_HIGH_PCI_FIRST, .bytes = 65536,
        .callbacks = {app_runos_board_read32, app_runos_board_write32, app_runos_board_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, s->mpt);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, s->mpt, 0, 0);
}

lib_status app_runos_board_scsi_install(app_runos_board_scsi *s, app_runos_board_pci_bus *bus)
{
    ibmpc_hardware_chips_optical_device drives[IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    for (lib_size i = 0; i < s->units; ++i)
        drives[i] = app_runos_storage_optical_source(&s->drives[i]);
    if (s->lsi) return app_runos_board_install_mpt(s, bus, drives);
    app_runos_board_pci_function *pci = &s->endpoint.pci;
    *pci = (app_runos_board_pci_function){
        .identity = 0x20201022u, .class_revision = 0x01000010u,
        .interrupt = bus->power->scsi_irq, .wired_irq = APP_RUNOS_BOARD_SCSI_IRQ,
        .master_capable = LIB_TRUE, .bars = {{
            .bytes = 128, .io = LIB_TRUE,
            .ports = {.read = ibmpc_hardware_chips_optical_scsi_read, .write = ibmpc_hardware_chips_optical_scsi_write}
        }}
    };
    s->chip = ibmpc_hardware_chips_optical_scsi_create(app_runos_board_optical_bus_bind(&s->endpoint, bus), drives, s->units);
    if (!s->chip) return LIB_STATUS_NO_MEMORY;
    pci->bars[0].owner = s->chip;
    bus->slots[6] = pci;
    return LIB_STATUS_OK;
}
