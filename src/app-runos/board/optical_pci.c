#include "optical_pci_interface.h"
#include "power_interface.h"
#include "resources_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/yield_interface.h"

static void level(void *context, lib_bool asserted)
{
    runos_optical_pci *endpoint = context;
    if (asserted) nxvm_hardware_board_base_pic_irq_source_assert(endpoint->pci.interrupt);
    else nxvm_hardware_board_base_pic_irq_source_deassert(endpoint->pci.interrupt);
}

static lib_bool dma(void *context, lib_u32 address, void *data, lib_size bytes,
    lib_bool to_memory)
{
    runos_optical_pci *endpoint = context;
    return runos_pci_transfer(endpoint->bus, &endpoint->pci, address, data, bytes,
        to_memory ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE :
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static void yield(void *context)
{
    runos_optical_pci *endpoint = context;
    if (endpoint->single_target) runos_optical_begin_probe(endpoint->single_target);
    x86_core_base_machine_yield_budget(endpoint->bus->core);
}

nxvm_hardware_chips_optical_bus runos_optical_bus_bind(runos_optical_pci *endpoint, runos_pci_bus *bus)
{
    endpoint->bus = bus;
    endpoint->single_target = LIB_NULL;
    return (nxvm_hardware_chips_optical_bus){level, dma, yield, endpoint};
}

lib_bool runos_scsi_service(runos_scsi *s)
{
    if (!s->lsi) return nxvm_hardware_chips_optical_scsi_service(s->chip);
    const lib_bool serviced = nxvm_hardware_chips_optical_mpt_service(s->mpt);
    if (s->endpoint.single_target) runos_optical_end_probe(s->endpoint.single_target);
    return serviced;
}

void runos_scsi_reset(runos_scsi *s)
{
    if (s->endpoint.single_target) runos_optical_end_probe(s->endpoint.single_target);
    if (s->lsi) nxvm_hardware_chips_optical_mpt_reset(s->mpt);
    else nxvm_hardware_chips_optical_scsi_reset(s->chip);
}

static lib_status in32(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    *value = nxvm_hardware_chips_optical_mpt_read(owner, port & 255u);
    return LIB_STATUS_OK;
}

static lib_status out32(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    if (bytes == 4) nxvm_hardware_chips_optical_mpt_write(owner, port & 255u, value);
    return LIB_STATUS_OK;
}

static lib_status query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return bytes == 4 && !(address & 3u) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status read32(void *owner, lib_u32 address, lib_uptr dest, lib_uptr bytes, lib_bool observe)
{
    (void)bytes;
    if (observe) return LIB_STATUS_UNSUPPORTED;
    lib_u32 value = nxvm_hardware_chips_optical_mpt_read(owner, address & 0xfffu);
    lib_memory_copy(lib_uptr_to_pointer(dest), &value, 4);
    return LIB_STATUS_OK;
}

static lib_status write32(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    (void)bytes;
    lib_u32 value;
    lib_memory_copy(&value, lib_uptr_to_pointer(source), 4);
    nxvm_hardware_chips_optical_mpt_write(owner, address & 0xfffu, value);
    return LIB_STATUS_OK;
}

static lib_status install_mpt(runos_scsi *s, runos_pci_bus *bus, const nxvm_hardware_chips_optical_device *drives)
{
    s->mpt = nxvm_hardware_chips_optical_mpt_create(runos_optical_bus_bind(&s->endpoint, bus), drives, s->units);
    if (!s->mpt) return LIB_STATUS_NO_MEMORY;
    if (s->units == 1u) s->endpoint.single_target = s->drives;
    s->endpoint.pci = (runos_pci_function){
        .identity = 0x00301000u, .class_revision = 0x01000001u,
        .interrupt = bus->power->scsi_irq, .wired_irq = RUNOS_SCSI_IRQ,
        .master_capable = LIB_TRUE, .bars = {
            {.bytes = 256, .io = LIB_TRUE, .owner = s->mpt, .ports = {.read = in32, .write = out32}},
            {.bytes = 65536, .owner = s->mpt}
        }
    };
    bus->slots[6] = &s->endpoint.pci;
    const x86_core_base_machine_memory_device_route route = {
        .physical_start = RUNOS_PCI_FIRST, .bytes = 65536,
        .callbacks = {read32, write32, query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_status status = x86_core_base_machine_install_memory_device_routes(bus->core,
        &route, 1, LIB_NULL, LIB_NULL, s->mpt);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_set_memory_device_range(bus->core, s->mpt, 0, 0);
}

lib_status runos_scsi_install(runos_scsi *s, runos_pci_bus *bus)
{
    nxvm_hardware_chips_optical_device drives[NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    for (lib_size i = 0; i < s->units; ++i)
        drives[i] = runos_optical_source(&s->drives[i]);
    if (s->lsi) return install_mpt(s, bus, drives);
    runos_pci_function *pci = &s->endpoint.pci;
    *pci = (runos_pci_function){
        .identity = 0x20201022u, .class_revision = 0x01000010u,
        .interrupt = bus->power->scsi_irq, .wired_irq = RUNOS_SCSI_IRQ,
        .master_capable = LIB_TRUE, .bars = {{
            .bytes = 128, .io = LIB_TRUE,
            .ports = {.read = nxvm_hardware_chips_optical_scsi_read, .write = nxvm_hardware_chips_optical_scsi_write}
        }}
    };
    s->chip = nxvm_hardware_chips_optical_scsi_create(runos_optical_bus_bind(&s->endpoint, bus), drives, s->units);
    if (!s->chip) return LIB_STATUS_NO_MEMORY;
    pci->bars[0].owner = s->chip;
    bus->slots[6] = pci;
    return LIB_STATUS_OK;
}
