#include "optical_pci_interface.h"
#include "power_interface.h"
#include "x86-core-base/machine/yield_interface.h"

static void level(void *context, lib_bool asserted)
{
    runos_optical_pci *endpoint = context;
    if (asserted) x86_nxvm_board_pic_irq_source_assert(endpoint->pci.interrupt);
    else x86_nxvm_board_pic_irq_source_deassert(endpoint->pci.interrupt);
}

static lib_bool dma(void *context, lib_u32 address, void *data, lib_size bytes,
    lib_bool to_memory)
{
    runos_optical_pci *endpoint = context;
    return runos_pci_transfer(endpoint->bus, &endpoint->pci, address, data, bytes,
        to_memory ? X86_CORE_MACHINE_MEMORY_ACCESS_WRITE :
            X86_CORE_MACHINE_MEMORY_ACCESS_READ) == LIB_STATUS_OK;
}

static void yield(void *context)
{
    runos_optical_pci *endpoint = context;
    x86_core_machine_yield_budget(endpoint->bus->core);
}

x86_optical_bus runos_optical_bus_bind(runos_optical_pci *endpoint, runos_pci_bus *bus)
{
    endpoint->bus = bus;
    return (x86_optical_bus){level, dma, yield, endpoint};
}

lib_status runos_scsi_install(runos_scsi *s, runos_pci_bus *bus)
{
    x86_optical drives[X86_SCSI_TARGETS];
    for (lib_size i = 0; i < s->units; ++i)
        drives[i] = runos_optical_source(&s->drives[i]);
    runos_pci_function *pci = &s->endpoint.pci;
    *pci = (runos_pci_function){
        .identity = 0x20201022u, .class_revision = 0x01000010u,
        .interrupt = bus->power->scsi_irq, .wired_irq = RUNOS_SCSI_IRQ,
        .master_capable = LIB_TRUE, .bars = {{
            .bytes = 128, .io = LIB_TRUE,
            .ports = {.read = x86_scsi_read, .write = x86_scsi_write}
        }}
    };
    s->chip = x86_scsi_create(runos_optical_bus_bind(&s->endpoint, bus), drives, s->units);
    if (!s->chip) return LIB_STATUS_NO_MEMORY;
    pci->bars[0].owner = s->chip;
    bus->slots[6] = pci;
    return LIB_STATUS_OK;
}
