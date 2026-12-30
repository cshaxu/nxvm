#include "x86-core-base/machine/yield_interface.h"
#include "ide_interface.h"
#include "resources_interface.h"
#include "x86-core-base/machine/port_interface.h"

enum {
    DLL_RUNOS_BOARD_IDE_START = 1u, DLL_RUNOS_BOARD_IDE_TO_MEMORY = 8u,
    DLL_RUNOS_BOARD_IDE_ACTIVE = 1u, DLL_RUNOS_BOARD_IDE_ERROR = 2u, DLL_RUNOS_BOARD_IDE_INTERRUPT = 4u, DLL_RUNOS_BOARD_IDE_MASTER = 32u
};

/* Legacy primary task file and IRQ14 stay on Board. BAR4 owns only
 * the bus-master registers for both channels. */
static lib_status dll_runos_board_read_register(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    const dll_runos_board_ide *ide = owner;
    const lib_u32 offset = port & 7u;
    const dll_runos_board_ide_channel *channel = port & 8u ? &ide->secondary : &ide->primary;
    const lib_u32 control = channel->command | ((lib_u32)channel->status << 16);
    const lib_u32 reg = offset < 4u ? control : channel->table;
    *value = reg >> ((offset & 3u) * 8u);
    return LIB_STATUS_OK;
}

static void dll_runos_board_set_command(dll_runos_board_ide *ide, dll_runos_board_ide_channel *channel, lib_u8 value)
{
    const lib_bool start = (value & DLL_RUNOS_BOARD_IDE_START) != 0u;
    if (start && !(channel->command & DLL_RUNOS_BOARD_IDE_START)) {
        channel->status |= DLL_RUNOS_BOARD_IDE_ACTIVE;
        if (channel == &ide->primary && !(value & DLL_RUNOS_BOARD_IDE_TO_MEMORY)) ide->write_phase = DLL_RUNOS_BOARD_WRITE_START;
        /* Service DMA outside the VP before the guest can sleep awaiting its IRQ. */
        x86_core_base_machine_yield_budget(ide->bus->core);
    }
    if (!start && (channel->status & DLL_RUNOS_BOARD_IDE_ACTIVE)) {
        channel->status &= ~DLL_RUNOS_BOARD_IDE_ACTIVE;
        if (channel == &ide->primary) {
            ide->cancel = LIB_TRUE;
            ide->write_phase = DLL_RUNOS_BOARD_WRITE_IDLE;
        } else if (ibmpc_hardware_chips_optical_atapi_dma(ide->cd->chip, LIB_NULL)) ibmpc_hardware_chips_optical_atapi_complete(ide->cd->chip, LIB_FALSE);
    }
    channel->command = value & (DLL_RUNOS_BOARD_IDE_START | DLL_RUNOS_BOARD_IDE_TO_MEMORY);
}

static lib_status dll_runos_board_write_register(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    dll_runos_board_ide *ide = owner;
    const lib_bool optical = (port & 8u) != 0;
    if (optical && !ide->cd) return LIB_STATUS_OK;
    dll_runos_board_ide_channel *channel = optical ? &ide->secondary : &ide->primary;
    const lib_u8 mask = optical && ide->cd->units == 2 ? 0x60u : DLL_RUNOS_BOARD_IDE_MASTER;
    for (lib_u32 i = 0; i < bytes; ++i, value >>= 8u) {
        const lib_u32 offset = (port & 7u) + i;
        const lib_u8 lane = (lib_u8)value;
        if (offset == 0u) dll_runos_board_set_command(ide, channel, lane);
        if (offset == 2u) {
            channel->status &= ~(mask | (lane & (DLL_RUNOS_BOARD_IDE_ERROR | DLL_RUNOS_BOARD_IDE_INTERRUPT)));
            channel->status |= lane & mask;
        }
        if (offset >= 4u && offset < 8u) {
            const lib_u32 shift = (offset - 4u) * 8u;
            channel->table = ((channel->table & ~(0xffu << shift)) | ((lib_u32)lane << shift)) & ~3u;
        }
    }
    return LIB_STATUS_OK;
}

/* The secondary compatibility connector can be empty. Its data lines
 * float high, including alternate status. Zero can indicate a device
 * still becoming ready and causes a delayed detection retry. */
static lib_status dll_runos_board_floating_bus(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)owner;
    (void)port;
    (void)tick;
    *value = LIB_UINT32_MAX;
    return LIB_STATUS_OK;
}

static void dll_runos_board_packet_irq(void *context, lib_bool asserted)
{
    if (asserted) ibmpc_hardware_board_base_pic_irq_source_assert(context);
    else ibmpc_hardware_board_base_pic_irq_source_deassert(context);
}

lib_status dll_runos_board_ide_attach(x86_core_base_machine_context *core, dll_runos_board_pci_bus *bus, dll_runos_board_ide *ide)
{
    if (ide->cd) {
        dll_runos_board_atapi *cd = ide->cd;
        ibmpc_hardware_chips_optical_device drives[2];
        for (lib_size i = 0; i < cd->units; ++i)
            drives[i] = dll_runos_storage_optical_source(&cd->drives[i]);
        cd->chip = ibmpc_hardware_chips_optical_atapi_create(drives, cd->units,
            "RunOS DVD-ROM                           ", dll_runos_board_packet_irq, cd->irq);
        if (!cd->chip) return LIB_STATUS_NO_MEMORY;
    }
    x86_core_base_machine_port_route secondary[9];
    for (lib_u16 i = 0; i < 9u; ++i)
        secondary[i] = (x86_core_base_machine_port_route){
            .address = i == 8u ? 0x376u : (lib_u16)(0x170u + i),
            .owner = ide->cd ? (void *)ide->cd->chip : (void *)ide,
            .read = ide->cd ? ibmpc_hardware_chips_optical_atapi_read : dll_runos_board_floating_bus,
            .write = ide->cd ? ibmpc_hardware_chips_optical_atapi_write : LIB_NULL
        };
    lib_status status = x86_core_base_machine_install_port_routes(core, secondary, 9u);
    if (status != LIB_STATUS_OK) return status;

    ide->bus = bus;
    dll_runos_board_ide_reset(ide);
    dll_runos_board_pci_function *controller = &bus->fixed[1];
    controller->wired_irq = DLL_RUNOS_BOARD_ATA_IRQ;
    controller->identity = 0x00025255u;
    controller->class_revision = 0x01018001u;
    controller->master_capable = LIB_TRUE;
    bus->slots[1] = controller;
    controller->bars[4] = (dll_runos_board_pci_bar){
        .bytes = 16u, .io = LIB_TRUE, .owner = ide,
        .ports = {.read = dll_runos_board_read_register, .write = dll_runos_board_write_register}
    };
    return LIB_STATUS_OK;
}

void dll_runos_board_ide_reset(dll_runos_board_ide *ide)
{
    *ide = (dll_runos_board_ide){.bus = ide->bus, .cd = ide->cd, .primary.status = DLL_RUNOS_BOARD_IDE_MASTER};
    if (ide->cd) {
        ide->secondary.status = ide->cd->units == 2 ? 0x60 : DLL_RUNOS_BOARD_IDE_MASTER;
        ibmpc_hardware_chips_optical_atapi_reset(ide->cd->chip);
    }
}

static lib_status dll_runos_board_transfer(void *context, lib_bool to_memory, lib_u8 *data, lib_u32 bytes)
{
    dll_runos_board_ide *ide = context;
    const dll_runos_board_pci_function *controller = &ide->bus->fixed[1];
    if (ide->cancel || !controller->bars[4].enabled ||
        to_memory != ((ide->primary.command & DLL_RUNOS_BOARD_IDE_TO_MEMORY) != 0u))
        return LIB_STATUS_INVALID_STATE;
    const lib_status status = dll_runos_board_ide_transfer(ide->bus, controller, ide->primary.table,
        data, bytes, to_memory ? X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE :
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ);
    if (status == LIB_STATUS_OK) {
        if (to_memory) ide->read_bytes += bytes;
        else ide->written_bytes += bytes;
    }
    return status;
}

lib_bool dll_runos_board_ide_service(dll_runos_board_ide *ide, ibmpc_hardware_board_base_state *board)
{
    lib_u8 *data;
    const lib_u32 length = (ide->secondary.status & DLL_RUNOS_BOARD_IDE_ACTIVE)
        ? ibmpc_hardware_chips_optical_atapi_dma(ide->cd->chip, &data) : 0;
    if (length) {
        const dll_runos_board_pci_function *controller = &ide->bus->fixed[1];
        lib_bool ok = (ide->secondary.command & DLL_RUNOS_BOARD_IDE_TO_MEMORY) && controller->bars[4].enabled &&
            dll_runos_board_ide_transfer(ide->bus, controller, ide->secondary.table, data, length,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) == LIB_STATUS_OK;
        ide->secondary.status = (ide->secondary.status & ~DLL_RUNOS_BOARD_IDE_ACTIVE) | DLL_RUNOS_BOARD_IDE_INTERRUPT | (ok ? 0 : DLL_RUNOS_BOARD_IDE_ERROR);
        ibmpc_hardware_chips_optical_atapi_complete(ide->cd->chip, ok);
        return LIB_TRUE;
    }
    /* One executor per process, zero EXT count requests 65536 sectors. */
    static lib_u8 staging[65536u * 512u];
    if (!(ide->primary.status & DLL_RUNOS_BOARD_IDE_ACTIVE) && !ide->cancel) return LIB_FALSE;
    /* Let the guest run once between write submission and IRQ14. Immediate
     * completion can exhaust the SP2 Setup volume with EDB logs. A halted
     * guest returns here directly, without waiting for a different IRQ. */
    if (ide->write_phase == DLL_RUNOS_BOARD_WRITE_START && !ide->cancel) {
        ide->write_phase = DLL_RUNOS_BOARD_WRITE_SLICE;
        return LIB_TRUE;
    }
    ide->write_phase = DLL_RUNOS_BOARD_WRITE_IDLE;
    lib_bool serviced = LIB_FALSE;
    const lib_status status = ibmpc_hardware_board_base_service_ata_dma(board, staging,
        sizeof(staging), dll_runos_board_transfer, ide, &serviced);
    ide->cancel = LIB_FALSE;
    if (!serviced) return LIB_FALSE;
    ide->primary.status = (ide->primary.status & ~DLL_RUNOS_BOARD_IDE_ACTIVE) | DLL_RUNOS_BOARD_IDE_INTERRUPT;
    if (status != LIB_STATUS_OK) {
        ide->primary.status |= DLL_RUNOS_BOARD_IDE_ERROR;
        ++ide->faults;
    }
    return LIB_TRUE;
}
