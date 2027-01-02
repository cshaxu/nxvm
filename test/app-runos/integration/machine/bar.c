#include "board/net_interface.h"
#include "lib/types/memory_interface.h"
#include "board/display_interface.h"
#include "board/power_interface.h"
#include "board/profile_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "bar_payload.h"

#ifdef __MINGW32__
#include <winhvplatform.h>
#include <winerror.h>

/* Observe the actual VP result, not a software path counter. */
static lib_u32 control_exits, app_runos_test_integration_machine_pixel_exits;
static lib_u64 app_runos_test_integration_machine_revoked;
HRESULT WINAPI __real_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE, UINT32, void *, UINT32);
HRESULT WINAPI __wrap_WHvRunVirtualProcessor(WHV_PARTITION_HANDLE vm, UINT32 index,
    void *buffer, UINT32 bytes)
{
    const HRESULT status = __real_WHvRunVirtualProcessor(vm, index, buffer, bytes);
    const WHV_RUN_VP_EXIT_CONTEXT *exit = buffer;
    if (SUCCEEDED(status) && exit->ExitReason == WHvRunVpExitReasonMemoryAccess) {
        const UINT64 page = exit->MemoryAccess.Gpa >> 22u;
        if (page == (0xe5000000u >> 22u)) ++control_exits;
        if (page == (0xe4000000u >> 22u) || page == (0xe8000000u >> 22u)) ++app_runos_test_integration_machine_pixel_exits;
    }
    return status;
}

HRESULT WINAPI __real_WHvUnmapGpaRange(WHV_PARTITION_HANDLE, WHV_GUEST_PHYSICAL_ADDRESS, UINT64);
HRESULT WINAPI __wrap_WHvUnmapGpaRange(WHV_PARTITION_HANDLE vm,
    WHV_GUEST_PHYSICAL_ADDRESS address, UINT64 bytes)
{
    const HRESULT status = __real_WHvUnmapGpaRange(vm, address, bytes);
    if (SUCCEEDED(status) && (address == 0xe4000000u || address == 0xe8000000u))
        app_runos_test_integration_machine_revoked += bytes;
    return status;
}
#endif

static lib_status app_runos_test_integration_machine_read_io(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)port;
    (void)tick;
    *value = *(const lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_status app_runos_test_integration_machine_write_io(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    (void)port;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)owner = (lib_u8)value;
    return LIB_STATUS_OK;
}

static lib_status app_runos_test_integration_machine_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    return (address & 4095u) == 0u && bytes == 1u ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status app_runos_test_integration_machine_read_memory(void *owner, lib_u32 address, lib_uptr dest,
    lib_uptr bytes, lib_bool observe)
{
    (void)address;
    (void)observe;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)dest = *(const lib_u8 *)owner;
    return LIB_STATUS_OK;
}

static lib_status app_runos_test_integration_machine_write_memory(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    (void)address;
    lib_test_assert(bytes == 1u);
    *(lib_u8 *)owner = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static void app_runos_test_integration_machine_check_unmapped(x86_core_base_machine_context *core, lib_u32 address)
{
    lib_u8 byte = 0;
    const lib_status status = x86_core_base_machine_memory_read(core, address, &byte, 1u);
    lib_test_assert(status != LIB_STATUS_OK || byte != 0x63u);
}

static void app_runos_test_integration_machine_check_queue_ram(app_runos_board_pci_bus *bus, app_runos_board_pci_function *other)
{
    const x86_core_base_machine_memory_access read = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ;
    const x86_core_base_machine_memory_access write = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
    app_runos_board_pci_function usb = {.command = 4};
    bus->slots[5] = &usb;
    lib_u32 value = 0x12345678u;
    lib_test_assert(app_runos_board_pci_transfer(bus, other, 0xe8370, &value, 4, read) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(app_runos_board_pci_transfer(bus, &usb, 0xe8370, &value, 4, write) == LIB_STATUS_OK);
    value = 0;
    lib_test_assert(app_runos_board_pci_transfer(bus, &usb, 0xe8370, &value, 4, read) == LIB_STATUS_OK);
    lib_test_assert(value == 0x12345678u);
    lib_test_assert(app_runos_board_pci_transfer(bus, &usb, 0xefffe, &value, 4, write) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(app_runos_board_pci_transfer(bus, &usb, 0xdfffe, &value, 4, read) == LIB_STATUS_UNSUPPORTED);
    bus->slots[5] = LIB_NULL;
    app_runos_board_pci_function mpt = {.identity = 0x00301000u, .command = 4};
    bus->slots[6] = &mpt;
    lib_test_assert(app_runos_board_pci_transfer(bus, &mpt, 0xe85bc, &value, 4, write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, &mpt, 0xf0000, &value, 4, read) == LIB_STATUS_UNSUPPORTED);
    bus->slots[6] = LIB_NULL;
}

static void app_runos_test_integration_machine_check_prd(app_runos_board_pci_bus *bus, app_runos_board_pci_function *device)
{
    const x86_core_base_machine_memory_access read = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ;
    const x86_core_base_machine_memory_access write = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
    const lib_u32 table = 0x20000u;
    static lib_u8 data[65536u + 512u], copy[sizeof(data)];
    for (lib_size i = 0; i < sizeof(data); ++i) data[i] = (lib_u8)(i ^ (i >> 8));

    lib_u32 entries[] = {0x30000u, 0u, 0x4fe00u, 0x80000200u};
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, entries, sizeof(entries), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, data, sizeof(data), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x4fe00u, copy, 512u, read) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(copy, data + 65536u, 512u));
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, copy, sizeof(copy), read) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(copy, data, sizeof(data)));

    /* Consecutive descriptors can span the hardware boundary together.
     * A write over the table itself must use the original second PRD. */
    lib_u32 adjacent[] = {table, 0u, table + 65536u, 0x80000200u};
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, adjacent, sizeof(adjacent), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, data, sizeof(data), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, copy, sizeof(copy), read) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(copy, data, sizeof(data)));

    /* A bad tail must leave the first span intact. */
    entries[2] = 0xa0000u;
    data[0] = 0xffu;
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, entries, sizeof(entries), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, data, sizeof(data), write) == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x30000u, copy, 1u, read) == LIB_STATUS_OK);
    lib_test_assert(copy[0] == 0u);

    entries[2] = 0x4ff00u;
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, entries, sizeof(entries), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, data, sizeof(data), read) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x2fff8u, entries, 8u, write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, 0x2fff8u, data, sizeof(data), read) == LIB_STATUS_INVALID_ARGUMENT);

    /* Scattering over the PRD list must not change the second destination. */
    entries[0] = table;
    entries[1] = 256u;
    entries[2] = 0x40000u;
    entries[3] = 0x80000100u;
    lib_test_assert(app_runos_board_pci_transfer(bus, device, table, entries, sizeof(entries), write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_ide_transfer(bus, device, table, data, 512u, write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x40000u, copy, 256u, read) == LIB_STATUS_OK);
    lib_test_assert(!lib_memory_compare(copy, data + 256u, 256u));
}

static void app_runos_test_integration_machine_check_transfer(app_runos_board_pci_bus *bus, app_runos_board_pci_function *device,
    ibmpc_hardware_board_base_pic_bus *master, ibmpc_hardware_board_base_pic_bus *slave)
{
    const x86_core_base_machine_memory_access write = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
    const x86_core_base_machine_memory_access read = X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ;
    lib_u32 source = 0x11223344u, copy = 0u;
    lib_test_assert(!ibmpc_hardware_board_base_pic_scan_interrupt(master, slave));
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x1ffffeu, &source, 4u, write) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x1ffffeu, &copy, 4u, read) == LIB_STATUS_OK);
    lib_test_assert(copy == source);
    ibmpc_hardware_board_base_pic_irq_source_assert(device->interrupt);
    lib_test_assert(ibmpc_hardware_board_base_pic_get_interrupt(master, slave) == 0x73u);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(device->interrupt));
    ibmpc_hardware_board_base_pic_irq_source_deassert(device->interrupt);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(device->interrupt));

    /* The tail of each crossing must fail before the first write. */
    const lib_u32 blocked[] = {0x9fffeu, 0xff000u, APP_RUNOS_BOARD_MEMORY_BYTES - 2u,
        0xe1000000u, 0xfffffffeu};
    for (lib_size i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i)
        lib_test_assert(app_runos_board_pci_transfer(bus, device, blocked[i], &source, 4u, write)
            == LIB_STATUS_UNSUPPORTED);
    lib_u16 edge;
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x9fffeu, &edge, 2u, read) == LIB_STATUS_OK);
    lib_test_assert(edge == 0u);
    lib_test_assert(x86_core_base_machine_set_address_clear_mask(bus->core, 0x100000u) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x100000u, &source, 4u, write)
        == LIB_STATUS_UNSUPPORTED);
    lib_test_assert(x86_core_base_machine_set_address_clear_mask(bus->core, 0u) == LIB_STATUS_OK);
    /* Guest left the command register selected. Preserve both decodes. */
    lib_test_assert(x86_core_base_machine_bus_write(bus->core, 0xcfcu, 3u) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_pci_transfer(bus, device, 0x1000u, &copy, 4u, read)
        == LIB_STATUS_INVALID_STATE);
    ibmpc_hardware_board_base_pic_irq_source_assert(device->interrupt);
}

static void app_runos_test_integration_machine_exchange(app_runos_board_pci_bus *bus,
    app_runos_board_net *net, lib_u32 bytes, lib_u8 *reply, lib_u16 length)
{
    app_runos_board_pci_bar *bar = &net->pci.bars[1];
    lib_u32 rx[] = {0x80000000u, 0, LIB_UINT32_MAX, 1536u << 16};
    lib_u32 tx[] = {0xa00c0000u, 0, 0x32000, 0x02000000u};
    const lib_u32 buffers[] = {0x30000, 14, 0x3000e, bytes - 14};
    lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x40000, rx, sizeof(rx)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x31000, tx, sizeof(tx)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x32000, buffers, sizeof(buffers)) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(net, 4, 4, 0x40000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(net, 2, 1, 1) == LIB_STATUS_OK);
    app_runos_board_net_service(net);
    lib_test_assert(bar->ports.write(net, 4, 4, 0x31000) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(net, 2, 1, 0x10) == LIB_STATUS_OK && net->pending);
    app_runos_board_net_service(net);
    lib_test_assert(x86_core_base_machine_memory_read(bus->core, 0x31000, tx, sizeof(tx)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_read(bus->core, 0x40000, rx, sizeof(rx)) == LIB_STATUS_OK);
    if (!(net->pci.command & 4)) {
        lib_test_assert(tx[0] == 0xa00c0000u && rx[0] == 0x80000000u);
    } else {
        lib_test_assert(tx[0] == 0xa00ca000u && rx[0] == 0x8000a000u);
        lib_test_assert((rx[3] & 0xffffu) == (0xc000u | length));
        lib_test_assert(x86_core_base_machine_memory_read(bus->core, 0x40010, reply, length) == LIB_STATUS_OK);
    }
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
    lib_test_assert(bar->ports.write(net, 1, 1, 0xff) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
}

/* Exercise both OFFER and ACK with posted receive descriptors. */
static void app_runos_test_integration_machine_lease(app_runos_board_pci_bus *bus, app_runos_board_net *net)
{
    lib_u8 packet[302] = {
        255,255,255,255,255,255, 2,0x52,0x55,0x4e,0x4f,0x53, 8,0,
        0x45,0,1,32,0,0,0,0,64,17,0x79,0xce,0,0,0,0,255,255,255,255,
        0,68,0,67,1,12,0,0, 1,1,6,
        [278] = 99,130,83,99, 53,1,1,
        60,8,'M','S','F','T',' ','5','.','0', 55,3,1,43,15,0,255
    };
    static const lib_u8 policy[] = {43,6,1,4,0,0,0,2,255};
    for (unsigned i = 0; i < 4; ++i) {
        const lib_u8 kind = (i & 1u) ? 3 : 1;
        packet[284] = kind;
        packet[287] = i == 0 ? 'X' : 'M';
        packet[298] = i == 1 ? 6 : 43;
        lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x30000, packet, sizeof(packet)) == LIB_STATUS_OK);
        lib_u8 reply[342];
        app_runos_test_integration_machine_exchange(bus, net, sizeof(packet), reply, sizeof(reply));
        lib_test_assert(reply[284] == (kind == 1 ? 2 : 5));
        lib_test_assert(reply[303] == 15 && reply[304] == 10);
        if (i < 2) lib_test_assert(reply[315] == 255);
        else lib_test_assert(!lib_memory_compare(reply + 315, policy, sizeof(policy)));
        lib_test_assert(!lib_memory_compare(reply + 305, "runos.test", 10));
    }
}

static void app_runos_test_integration_machine_backlog(app_runos_board_pci_bus *bus, app_runos_board_net *net)
{
    app_runos_board_pci_bar *bar = &net->pci.bars[1];
    lib_u8 frame[60] = {0};
    lib_memory_copy(frame, net->intel.mac, 6);
    /* The previous end-of-list descriptor left the RU without resources. */
    lib_test_assert((net->regs[0] & 0x3cu) == 8u);
    const lib_u32 received = net->intel.counters[9];
    for (unsigned i = 0; i <= APP_RUNOS_BOARD_RX_SLOTS; ++i) {
        frame[14] = (lib_u8)i;
        app_runos_board_receive_frame(net, frame, sizeof(frame));
    }
    lib_test_assert(net->backlog.count == APP_RUNOS_BOARD_RX_SLOTS);
    lib_test_assert(net->intel.counters[9] == received);
    for (unsigned i = 0; i < APP_RUNOS_BOARD_RX_SLOTS; ++i) {
        const lib_u32 rx[] = {0x80000000u, 0x40000u, LIB_UINT32_MAX, 1536u << 16};
        lib_u8 tag;
        lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x40000, rx, sizeof(rx)) == LIB_STATUS_OK);
        lib_test_assert(bar->ports.write(net, 4, 4, 0x40000) == LIB_STATUS_OK);
        lib_test_assert(bar->ports.write(net, 2, 1, i ? 2u : 1u) == LIB_STATUS_OK);
        app_runos_board_net_service(net);
        lib_test_assert(x86_core_base_machine_memory_read(bus->core, 0x40000 + 16 + 14, &tag, 1) == LIB_STATUS_OK);
        lib_test_assert(tag == i && net->intel.counters[9] == received + i + 1u);
        lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
        lib_test_assert(bar->ports.write(net, 1, 1, 0xff) == LIB_STATUS_OK);
    }
    lib_test_assert(!net->backlog.count);
    app_runos_board_receive_frame(net, frame, sizeof(frame));
    lib_test_assert(net->backlog.count == 1);
    lib_test_assert(bar->ports.write(net, 2, 1, 4) == LIB_STATUS_OK);
    app_runos_board_net_service(net);
    app_runos_board_receive_frame(net, frame, sizeof(frame));
    lib_test_assert(!net->backlog.count);
}

static void app_runos_test_integration_machine_mdi(app_runos_board_net *net)
{
    app_runos_board_pci_bar *bar = &net->pci.bars[1];
    lib_u32 value;
    /* Read PHY 1 status with completion IRQ enabled, then use the
     * serial EEPROM and poll MDI without acknowledging that IRQ. */
    lib_test_assert(bar->ports.write(net, 16, 4, 0x28210000u) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
    lib_test_assert(bar->ports.write(net, 14, 2, 0) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.write(net, 16, 4, 0x08210000u) == LIB_STATUS_OK);
    lib_test_assert(bar->ports.read(net, 16, 0, &value) == LIB_STATUS_OK && value == 0x1821782du);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
    lib_test_assert(bar->ports.write(net, 1, 1, 8) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(net->pci.interrupt));
}

static void app_runos_test_integration_machine_net(app_runos_board_pci_bus *bus, app_runos_board_net *net)
{
    static const lib_u8 arp[60] = {
        255,255,255,255,255,255, 2,0x52,0x55,0x4e,0x4f,0x53, 8,6,
        0,1,8,0,6,4,0,1, 2,0x52,0x55,0x4e,0x4f,0x53, 10,0,2,15,
        0,0,0,0,0,0, 10,0,2,2
    };
    lib_u8 rx[60];
    lib_test_assert(bus->slots[8] == &net->pci && net->pci.interrupt);
    lib_test_assert(x86_core_base_machine_memory_write(bus->core, 0x30000, arp, sizeof(arp)) == LIB_STATUS_OK);
    net->pci.command = 1;
    app_runos_test_integration_machine_exchange(bus, net, sizeof(arp), rx, sizeof(rx));
    net->pci.command = 5;
    app_runos_test_integration_machine_exchange(bus, net, sizeof(arp), rx, sizeof(rx));
    lib_test_assert(!lib_memory_compare(rx, arp + 6, 6));
    lib_test_assert(rx[21] == 2 && !lib_memory_compare(rx + 28, arp + 38, 4));
    app_runos_test_integration_machine_backlog(bus, net);
    app_runos_test_integration_machine_lease(bus, net);
    app_runos_test_integration_machine_mdi(net);
    app_runos_board_receive_frame(net, rx, sizeof(rx));
    lib_test_assert(net->backlog.count == 1);
    app_runos_board_net_reset(net);
    lib_test_assert(!net->backlog.count);
}

static void app_runos_test_integration_machine_gpu_write(x86_core_base_machine_context *core,
    lib_u32 offset, lib_u32 value)
{
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xf0000000u + offset, &value, 4u) == LIB_STATUS_OK);
}

static void app_runos_test_integration_machine_surface(app_runos_board_display *display)
{
    app_runos_board_pci_bar *port = &display->pci.bars[1];
    ibmpc_hardware_chips_svga_raster view;
    lib_u32 origin;
    const lib_u32 last = display->chip.bytes / 4u - 800u * 600u;
    lib_test_assert(port->ports.write(port->owner, 8, 4, last) == LIB_STATUS_OK);
    lib_test_assert(port->ports.write(port->owner, 8, 4, last + 1u) == LIB_STATUS_OK);
    lib_test_assert(port->ports.write(port->owner, 8, 4, LIB_UINT32_MAX) == LIB_STATUS_OK);
    lib_test_assert(port->ports.read(port->owner, 8, 0, &origin) == LIB_STATUS_OK && origin == last);
    lib_test_assert(app_runos_board_display_raster(display, &view) && view.pixels == display->chip.pixels + last);
    /* The next page is not a row boundary at 800 pixels per row. */
    lib_test_assert(port->ports.write(port->owner, 8, 4, 1024u) == LIB_STATUS_OK);
    lib_test_assert(port->ports.read(port->owner, 9, 0, &origin) == LIB_STATUS_OK && origin == 4u);
    lib_test_assert(app_runos_board_display_raster(display, &view) && view.pixels == display->chip.pixels + 1024u);
}

/* Fixed wire vectors independent of the host and guest C layouts. */
typedef lib_u32 app_runos_test_integration_machine_gpu_record[9];

static void app_runos_test_integration_machine_gpu_submit(x86_core_base_machine_context *core,
    app_runos_board_display *display, const app_runos_test_integration_machine_gpu_record *record)
{
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000, record, sizeof(*record)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_write(core, 12, 0x20000);
    app_runos_board_display_service(display);
}

static void app_runos_test_integration_machine_clipped_stretch(x86_core_base_machine_context *core,
    app_runos_board_display *display)
{
    const app_runos_test_integration_machine_gpu_record stretch = {
        1, 36, 7, 0, display->chip.bytes - 8u, (3u << 16) | 8u, (2u << 16) | 1u, 16, 12
    };
    static const app_runos_test_integration_machine_gpu_record clips[] = {
        {3, 1, 4, 2}, {2, 2, 4, 2}, {LIB_UINT32_MAX, 0, 4, 2},
        {2, 1, APP_RUNOS_BOARD_STRETCH_LIMIT + 1, 2}, {2, 1, 4, 2}
    };
    app_runos_test_integration_machine_gpu_write(core, 24, 2);
    for (lib_size i = 0; i < sizeof(clips) / sizeof(clips[0]); ++i) {
        lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(stretch),
            clips[i], sizeof(stretch)) == LIB_STATUS_OK);
        app_runos_test_integration_machine_gpu_submit(core, display, &stretch);
        if (i + 1 == sizeof(clips) / sizeof(clips[0])) break;
        lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    }
    const app_runos_board_render *job = &display->control.render;
    lib_test_assert(display->control.queued && !display->control.pending);
    lib_test_assert(job->clip.x == 2 && job->clip.y == 1 && job->bytes == 8 && job->rows == 1);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
}

static void app_runos_test_integration_machine_solid_draw(x86_core_base_machine_context *core,
    app_runos_board_display *display)
{
    static app_runos_board_strip strip;
    strip.count = 3;
    static const app_runos_test_integration_machine_gpu_record invalid[] = {
        {1, 36, 8, 4, 64, 4, 2, 8, 0},
        {1, 36, 8, 0, 64, 4, 2, 8, 4},
        {1, 36, 8, 0, 64, (1u << 16) | 4u, 2, 8, 4},
        {1, 36, 8, 0, 64, 4, (1u << 16) | 2u, 8, 4}
    };
    const app_runos_test_integration_machine_gpu_record solid = {1, 36, 8, 0, 64, 4, 2, 8, 0};
    /* A textureless draw has zero source extents, address and pitch. */
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(solid));
    for (lib_size i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        app_runos_test_integration_machine_gpu_submit(core, display, &invalid[i]);
        lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.render.bytes);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    }
    for (strip.count = 0; strip.count <= 5; ++strip.count) {
        lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
            sizeof(strip)) == LIB_STATUS_OK);
        app_runos_test_integration_machine_gpu_submit(core, display, &solid);
        if (!strip.count || strip.count > 4) {
            lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
            app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
            continue;
        }
        lib_test_assert(display->control.queued && !display->control.pending && display->control.strip.count == strip.count);
        lib_test_assert(display->control.render.bytes == 4 && display->control.render.rows == 2);
        lib_test_assert(!display->control.render.source_width && !display->control.render.source_height);
        /* End the Board handoff. The GPU case checks actual pixels. */
        app_runos_board_display_finish(display, LIB_TRUE);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    }
    /* The pair of meshes crosses the original single-draw DMA limit.
     * Only the final draw may publish completion in either format. */
    for (unsigned mesh = 0; mesh < 2; ++mesh) {
        const lib_u32 bytes = mesh ? app_runos_board_mesh_bytes(APP_RUNOS_BOARD_MESH_LIMIT * 3 * 4)
                                   : APP_RUNOS_BOARD_COMPACT_BYTES;
        const lib_u32 packets = 1u + bytes / sizeof(solid);
        const app_runos_test_integration_machine_gpu_record invalid_list = {1, 36, 15, packets, packets + 1};
        const app_runos_test_integration_machine_gpu_record list = {1, 36, 15, packets, packets};
        const lib_u32 before = display->control.completed;
        strip.count = 3;
        if (mesh) {
            lib_test_assert((1 + 2 * packets) * sizeof(solid) > APP_RUNOS_BOARD_DRAW_BYTES);
            strip.inputs[0][0][0] = APP_RUNOS_BOARD_MESH_LIMIT;
            strip.inputs[0][0][1] = 4;
        }
        for (unsigned i = 0; i < 2; ++i) {
            const lib_u32 at = 0x20000 + (1u + i * packets) * (lib_u32)sizeof(solid);
            lib_test_assert(x86_core_base_machine_memory_write(core, at, &solid, sizeof(solid)) == LIB_STATUS_OK);
            lib_test_assert(x86_core_base_machine_memory_write(core, at + sizeof(solid), &strip,
                mesh ? sizeof(strip) : APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        }
        app_runos_test_integration_machine_gpu_write(core, 24, 1 + 2 * packets);
        app_runos_test_integration_machine_gpu_submit(core, display, &invalid_list);
        lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
        app_runos_test_integration_machine_gpu_submit(core, display, &list);
        lib_test_assert(display->control.accepted == 1 && display->control.offered == 2);
        app_runos_board_display_finish(display, LIB_TRUE);
        lib_test_assert(display->control.queued && !display->control.pending && display->control.completed == before);
        app_runos_board_display_service(display);
        lib_test_assert(display->control.accepted == 2 && display->control.render.bytes == 4);
        app_runos_board_display_finish(display, LIB_TRUE);
        lib_test_assert(!display->control.queued && display->control.completed == before + 1);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    }
    /* The original batch requires quads. The dense payload spans the
     * old stencil fields and requires an exact vector count instead. */
    for (unsigned format = 0; format < 2; ++format) {
        lib_u32 length = format ? app_runos_board_mesh_bytes(APP_RUNOS_BOARD_MESH_LIMIT * 3 * 4)
            : APP_RUNOS_BOARD_COMPACT_BYTES + 2 * APP_RUNOS_BOARD_BATCH_STRIDE;
        app_runos_test_integration_machine_gpu_write(core, 24, 1 + length / sizeof(solid));
        strip.inputs[0][0][0] = APP_RUNOS_BOARD_MESH_LIMIT;
        strip.stencil.enabled = format;
        for (unsigned n = 3; n <= 4; ++n) {
            strip.count = format ? 3 : n;
            strip.inputs[0][0][1] = n;
            lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
                sizeof(strip)) == LIB_STATUS_OK);
            app_runos_test_integration_machine_gpu_submit(core, display, &solid);
            if (n == 3) {
                lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
                app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
            } else {
                lib_test_assert(display->control.queued && !display->control.pending);
                app_runos_board_display_finish(display, LIB_TRUE);
                app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
            }
        }
    }
    strip.stencil.enabled = 0;
    /* Cross page boundaries in the same DMA submission. A partial
     * extension cannot be treated as a compact draw. */
    strip.count = 4;
    strip.vertex_constants[223][3] = 0x3f800000u;
    strip.extra_inputs[3][13][3] = 0x3f000000u;
    strip.textures[14] = (app_runos_board_texture){.width = 1, .height = 1, .pitch = 4,
        .offset = display->chip.bytes};
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_write(core, 24, sizeof(strip) / sizeof(solid));
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(solid));
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.queued && display->control.strip.vertex_constants[223][3] == 0x3f800000u);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(solid));
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.queued && display->control.strip.extra_inputs[3][13][3] == 0x3f000000u);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + sizeof(strip) / sizeof(solid));
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    strip.textures[14].offset -= 4;
    /* One slice fits. The second would start at the aperture end. */
    strip.textures[14].xrgb = 2u << 8;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    strip.textures[14].xrgb = 1u << 8;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &solid);
    lib_test_assert(display->control.queued && display->control.strip.textures[14].offset == display->chip.bytes - 4);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    strip.textures[14].width = 3;
    strip.textures[14].xrgb = APP_RUNOS_BOARD_L8;
    strip.state.source_xrgb = APP_RUNOS_BOARD_L8;
    const app_runos_test_integration_machine_gpu_record luma = {
        1, 36, 8, display->chip.bytes - 4, 64, (3u << 16) | 4u, (1u << 16) | 2u, 8, 4
    };
    strip.volume_depth = 2;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &luma);
    lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    strip.volume_depth = 0;
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(solid));
    app_runos_test_integration_machine_gpu_submit(core, display, &luma);
    lib_test_assert(display->control.queued && !display->control.strip.volume_depth);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_write(core, 24, 1 + sizeof(strip) / sizeof(solid));
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &luma);
    lib_test_assert(display->control.queued && display->control.strip.textures[14].offset == display->chip.bytes - 4);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    /* Two RG8 texels fit the last word. RGBA8 and RG16 need two. */
    strip.textures[14].width = 2;
    const lib_u32 wide[] = {APP_RUNOS_BOARD_Q8W8V8U8, APP_RUNOS_BOARD_V16U16};
    for (unsigned i = 0; i < 2; ++i) {
        strip.textures[14].xrgb = wide[i];
        lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
            sizeof(strip)) == LIB_STATUS_OK);
        app_runos_test_integration_machine_gpu_submit(core, display, &luma);
        lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.queued);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    }
    strip.textures[14].xrgb = APP_RUNOS_BOARD_V8U8;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(solid), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &luma);
    lib_test_assert(display->control.queued);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    /* One BC1 block must fit exactly. BC3 needs twice as much space. */
    const app_runos_test_integration_machine_gpu_record bc = {
        1, 36, 8, display->chip.bytes - 8, 64, (4u << 16) | 4u, (4u << 16) | 2u, 8, 16
    };
    const unsigned int invalid_views[] = {
        APP_RUNOS_BOARD_BC3, APP_RUNOS_BOARD_BC1 | (1u << 4), APP_RUNOS_BOARD_BC1 | APP_RUNOS_BOARD_CUBE
    };
    for (unsigned int index = 0; index < sizeof(invalid_views) / sizeof(invalid_views[0]); ++index) {
        strip.state.source_xrgb = invalid_views[index];
        lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(bc), &strip,
            sizeof(strip)) == LIB_STATUS_OK);
        app_runos_test_integration_machine_gpu_submit(core, display, &bc);
        lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.render.bytes);
        app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    }
    strip.state.source_xrgb = APP_RUNOS_BOARD_BC1;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000 + sizeof(bc), &strip,
        sizeof(strip)) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_submit(core, display, &bc);
    lib_test_assert(display->control.queued && display->control.render.source_width == 4);
    app_runos_board_display_finish(display, LIB_TRUE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_write(core, 24, 1);
}

static void app_runos_test_integration_machine_gamma(x86_core_base_machine_context *core,
    const app_runos_board_display *display)
{
    const lib_u32 table = 4u * APP_RUNOS_BOARD_GAMMA_TABLE;
    const lib_u32 enable = 4u * APP_RUNOS_BOARD_GAMMA_ENABLE;
    for (lib_u32 i = 0; i < APP_RUNOS_BOARD_GAMMA_ENTRIES; ++i)
        app_runos_test_integration_machine_gpu_write(core, table + 4u * i, i * 0x010101u);
    app_runos_test_integration_machine_gpu_write(core, enable, 1);
    lib_test_assert(!app_runos_board_display_gamma(display));
    app_runos_test_integration_machine_gpu_write(core, table, 0xff123456u);
    lib_test_assert(!app_runos_board_display_gamma(display));
    app_runos_test_integration_machine_gpu_write(core, enable, 1);
    const lib_u32 *ramp = app_runos_board_display_gamma(display);
    lib_test_assert(ramp && ramp[0] == 0x123456u && ramp[255] == 0xffffffu);
    app_runos_test_integration_machine_gpu_write(core, table, 0);
    lib_test_assert(ramp[0] == 0x123456u);
    app_runos_test_integration_machine_gpu_write(core, enable, 0);
    lib_test_assert(!app_runos_board_display_gamma(display));
}

static void app_runos_test_integration_machine_rgb565(x86_core_base_machine_context *core,
    app_runos_board_display *display)
{
    app_runos_board_pci_bar *port = &display->pci.bars[1];
    const lib_u32 mode = (16u << 24) | (480u << 12) | 641u;
    const lib_u32 last = display->chip.bytes - 480u * 642u * 2u;
    const lib_u32 next = APP_RUNOS_BOARD_NEXT_SCANOUT * 4u;
    ibmpc_hardware_chips_svga_raster view;
    lib_test_assert(port->ports.write(port->owner, 0, 4, mode) == LIB_STATUS_OK);
    lib_test_assert(port->ports.write(port->owner, 4, 4, 642u) == LIB_STATUS_OK);
    lib_test_assert(port->ports.write(port->owner, 8, 4, 2048u) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_display_raster(display, &view));
    lib_test_assert(view.format == 16u && view.stride == 642u && view.width == 641u);
    lib_test_assert(view.pixels == display->chip.pixels + 1024u);
    app_runos_test_integration_machine_gpu_write(core, next, last);
    lib_test_assert(app_runos_board_display_origin(display) == 2048u);
    lib_test_assert(app_runos_board_display_retrace(display));
    lib_test_assert(display->control.scanout == last && app_runos_board_display_origin(display) == last / 2u);
    lib_test_assert(app_runos_board_display_raster(display, &view));
    lib_test_assert(view.pixels == (const lib_u8 *)display->chip.pixels + last);
    app_runos_test_integration_machine_gpu_write(core, next, last + 4u);
    lib_test_assert(app_runos_board_display_retrace(display) && display->control.scanout == last);
}

static void app_runos_test_integration_machine_snapshot(x86_core_base_machine_context *core,
    lib_u32 causes, lib_u32 serial)
{
    const lib_u32 address = 0xf0000000u + APP_RUNOS_BOARD_IRQ_SNAPSHOT * 4u;
    lib_u32 result;
    lib_test_assert(x86_core_base_machine_memory_read(core, address, &result, 4) == LIB_STATUS_OK);
    lib_test_assert(result == (APP_RUNOS_BOARD_SNAPSHOT_VALID | causes | (serial << APP_RUNOS_BOARD_SERIAL_SHIFT)));
}

static void app_runos_test_integration_machine_gpu(app_runos_board_pci_bus *bus, app_runos_board_display *display)
{
    x86_core_base_machine_context *core = bus->core;
    app_runos_board_pci_bar *bar = &display->pci.bars[3];
    ibmpc_hardware_board_base_pic_irq_source *irq = display->pci.interrupt;
    const app_runos_test_integration_machine_gpu_record upload = {1, 36, 1, 0x30000, 64, 4, 0, 0, 0};
    const lib_u32 pixel = 0x10203040u;
    lib_u32 result;
    lib_test_assert(app_runos_board_pci_move(bus, bar, display->pci.bars[0].base, 2) == LIB_STATUS_OK);
    lib_test_assert(!bar->enabled);
    lib_test_assert(app_runos_board_pci_move(bus, bar, 0xf0000000u, 2) == LIB_STATUS_OK);
    lib_test_assert(bar->enabled);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x20000, upload, sizeof(upload)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x30000, &pixel, 4) == LIB_STATUS_OK);
    app_runos_test_integration_machine_gpu_write(core, 12, 0x20000);
    lib_test_assert(!display->control.queued);
    app_runos_board_pci_bar *port = &display->pci.bars[1];
    const lib_u32 visible = display->chip.mode;
    lib_test_assert(port->ports.write(port->owner, 8, 4, 1024u) == LIB_STATUS_OK);
    lib_test_assert(port->ports.read(port->owner, 8, 0, &result) == LIB_STATUS_OK && !result);
    app_runos_test_integration_machine_gpu_write(core, 0, 1);
    display->control.sampled = LIB_TRUE;
    lib_test_assert(!app_runos_board_display_retrace(display));
    lib_test_assert(display->control.sampled);
    lib_test_assert(x86_core_base_machine_memory_write(core, display->pci.bars[0].base, &pixel, 4) == LIB_STATUS_OK);
    lib_test_assert(!display->control.sampled && display->chip.pixels[0] == pixel);
    display->control.sampled = LIB_TRUE;
    app_runos_test_integration_machine_surface(display);
    lib_test_assert(!display->control.sampled);
    app_runos_test_integration_machine_gpu_write(core, 4, APP_RUNOS_BOARD_VSYNC);
    lib_test_assert(app_runos_board_display_retrace(display));
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000020u, &result, 4) == LIB_STATUS_OK);
    lib_test_assert(result == APP_RUNOS_BOARD_DMA_BYTES);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000024u, &result, 4) == LIB_STATUS_OK);
    lib_test_assert(result == sizeof(app_runos_board_strip));
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000028u, &result, 4) == LIB_STATUS_OK);
    lib_test_assert(result == APP_RUNOS_BOARD_DRAW_REVISION);
    app_runos_test_integration_machine_gamma(core, display);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf000001cu, &result, 4) == LIB_STATUS_OK);
    lib_test_assert(result == 4096u && !display->control.completed);
    lib_u32 remaining;
    const lib_u32 phase = 0xf0000000u + APP_RUNOS_BOARD_FRAME_REMAINING * 4u;
    display->until_retrace_ns = display->chip.period;
    lib_test_assert(x86_core_base_machine_memory_read(core, phase, &remaining, 4) == LIB_STATUS_OK && remaining == 65536);
    display->until_retrace_ns = 1;
    lib_test_assert(x86_core_base_machine_memory_read(core, phase, &remaining, 4) == LIB_STATUS_OK && remaining == 1);
    display->until_retrace_ns = 0;
    const lib_u32 next = APP_RUNOS_BOARD_NEXT_SCANOUT * 4u;
    app_runos_test_integration_machine_gpu_write(core, next, 0);
    lib_test_assert(app_runos_board_display_origin(display) == 1024u);
    lib_test_assert(app_runos_board_display_retrace(display) && !display->control.scanout);
    app_runos_test_integration_machine_gpu_write(core, next, 8192u);
    lib_test_assert(!app_runos_board_display_origin(display));
    display->control.sampled = LIB_TRUE;
    lib_test_assert(app_runos_board_display_retrace(display) && display->control.scanout == 8192u);
    lib_test_assert(!display->control.sampled);
    lib_test_assert(app_runos_board_display_origin(display) == 2048u);
    app_runos_test_integration_machine_gpu_write(core, next, display->chip.bytes - 4u);
    lib_test_assert(app_runos_board_display_retrace(display) && display->control.scanout == 8192u);
    app_runos_test_integration_machine_gpu_write(core, next, 8192u);
    lib_test_assert(port->ports.write(port->owner, 8, 4, 1024u) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_display_retrace(display) && display->control.scanout == result);
    app_runos_test_integration_machine_gpu_write(core, next, 0);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_VSYNC);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    lib_test_assert(port->ports.write(port->owner, 0, 4, 0) == LIB_STATUS_OK);
    lib_test_assert(!display->control.next_surface);
    lib_test_assert(!display->chip.mode && app_runos_board_display_retrace(display));
    display->until_retrace_ns = display->chip.period;
    lib_test_assert(x86_core_base_machine_memory_read(core, phase, &remaining, 4) == LIB_STATUS_OK && remaining == 65536);
    ++display->until_retrace_ns;
    lib_test_assert(x86_core_base_machine_memory_read(core, phase, &remaining, 4) == LIB_STATUS_OK && !remaining);
    display->until_retrace_ns = 0;
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    lib_test_assert(display->control.scanout == result);
    app_runos_test_integration_machine_rgb565(core, display);
    lib_test_assert(port->ports.write(port->owner, 0, 4, visible) == LIB_STATUS_OK);
    lib_test_assert(port->ports.read(port->owner, 8, 0, &result) == LIB_STATUS_OK && !result);
    app_runos_test_integration_machine_gpu_write(core, 4, 7);
    lib_test_assert(!display->control.pending && !ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    display->pci.command |= 4u;
    app_runos_test_integration_machine_gpu_write(core, 12, 0x20000);
    lib_test_assert(display->control.queued && !ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    app_runos_test_integration_machine_gpu_write(core, 12, 0x40000);
    display->control.sampled = LIB_TRUE;
    app_runos_board_display_service(display);
    lib_test_assert(!display->control.sampled && display->chip.pixels[16] == pixel);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000010u, &result, 4) == LIB_STATUS_OK && result == 1);
    app_runos_board_display_viewport(display, 0x82890500u);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000008u, &result, 4) == LIB_STATUS_OK && result == 7);
    app_runos_test_integration_machine_snapshot(core, 7, 1);
    app_runos_test_integration_machine_gpu_write(core, 4, APP_RUNOS_BOARD_VIEWPORT);
    app_runos_test_integration_machine_snapshot(core, APP_RUNOS_BOARD_VIEWPORT, 0);
    app_runos_test_integration_machine_gpu_write(core, 4, 7);
    display->control.completed = APP_RUNOS_BOARD_SERIAL_MAX;
    app_runos_test_integration_machine_snapshot(core, 7, APP_RUNOS_BOARD_SERIAL_MAX);
    display->control.completed += 2u;
    app_runos_test_integration_machine_snapshot(core, 7, 0);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0xf0000010u, &result, 4) == LIB_STATUS_OK &&
        result == APP_RUNOS_BOARD_SERIAL_MAX + 2u);
    display->control.completed = 1;
    app_runos_test_integration_machine_gpu_write(core, 8, 6);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    app_runos_test_integration_machine_gpu_write(core, 8, 1);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    const app_runos_test_integration_machine_gpu_record overrun = {
        1, 36, 1, 0x30000, display->chip.bytes - 3u, 4, 0, 0, 0
    };
    app_runos_test_integration_machine_gpu_submit(core, display, &overrun);
    lib_test_assert(display->control.completed == 1 && display->control.pending == APP_RUNOS_BOARD_FAULT);
    /* A valid destination must not authorize a partial source row. */
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    const app_runos_test_integration_machine_gpu_record partial = {
        1, 36, 7, display->chip.bytes - 4u, 64, (2u << 16) | 4u, (1u << 16) | 2u, 4, 8
    };
    app_runos_test_integration_machine_gpu_submit(core, display, &partial);
    lib_test_assert(display->control.pending == APP_RUNOS_BOARD_FAULT && !display->control.render.bytes);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_FAULT);
    app_runos_test_integration_machine_solid_draw(core, display);
    app_runos_test_integration_machine_clipped_stretch(core, display);
    app_runos_test_integration_machine_gpu_write(core, 24, 1);
    lib_test_assert(display->control.completed == 17); /* upload, two lists, five compact, batch, mesh, extended, wide, multi, L8, RG, BC1 and stretch */
    const app_runos_test_integration_machine_gpu_record z = {1, 36, 13, 0xff123456u, 80, 4, 2, 8, 0};
    const app_runos_test_integration_machine_gpu_record mask = {1, 36, 14, 0x78ffffffu, 80, 4, 1, 8, 0};
    display->chip.pixels[20] = display->chip.pixels[21] = display->chip.pixels[22] = 0xab000000u;
    app_runos_test_integration_machine_gpu_submit(core, display, &z);
    lib_test_assert(display->chip.pixels[20] == 0xab123456u && display->chip.pixels[22] == 0xab123456u);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_submit(core, display, &mask);
    lib_test_assert(display->chip.pixels[20] == 0x78123456u && display->chip.pixels[21] == 0xab000000u &&
        display->chip.pixels[22] == 0xab123456u);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    /* Acknowledge N only after sampling its fence. N+1 may finish
     * before the ISR can access the board again. Reuse the mask. */
    app_runos_test_integration_machine_gpu_submit(core, display, &mask);
    app_runos_test_integration_machine_gpu_write(core, APP_RUNOS_BOARD_NEXT_COUNT * 4, 1);
    app_runos_test_integration_machine_gpu_write(core, APP_RUNOS_BOARD_NEXT_SUBMIT * 4, 0x20000);
    lib_test_assert(display->control.posted && display->control.completed == 20);
    app_runos_test_integration_machine_snapshot(core, APP_RUNOS_BOARD_COMPLETE, 20);
    lib_test_assert(display->control.posted && ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_board_display_service(display);
    lib_test_assert(!display->control.posted && display->control.completed == 21);
    lib_test_assert(display->control.pending & APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    /* Repeat the same mask via both packed queue positions. */
    lib_test_assert(x86_core_base_machine_memory_read(core,
        0xf0000000u + APP_RUNOS_BOARD_PACKED_SUBMIT * 4u, &result, 4) == LIB_STATUS_OK &&
        result == APP_RUNOS_BOARD_PACKET_MASK);
    app_runos_test_integration_machine_gpu_write(core, APP_RUNOS_BOARD_PACKED_SUBMIT * 4, 0x20001);
    app_runos_test_integration_machine_gpu_write(core, APP_RUNOS_BOARD_PACKED_NEXT * 4, 0x20001);
    lib_test_assert(display->control.queued && display->control.posted &&
        display->control.descriptor == 0x20000 && display->control.packets == 1 &&
        display->control.next_descriptor == 0x20000 && display->control.next_packets == 1);
    app_runos_board_display_service(display);
    app_runos_test_integration_machine_snapshot(core, APP_RUNOS_BOARD_COMPLETE, 22);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    app_runos_board_display_service(display);
    app_runos_test_integration_machine_snapshot(core, APP_RUNOS_BOARD_COMPLETE, 23);
    app_runos_test_integration_machine_gpu_write(core, 8, APP_RUNOS_BOARD_COMPLETE);
    const lib_u32 before_clear = display->control.completed;
    /* A render submission cannot complete before readback. Revoking
     * decode drops the pending write as well as its interrupt. */
    const app_runos_test_integration_machine_gpu_record clear = {1, 36, 6, 0xff336699u, 64, 4, 2, 8, 8};
    app_runos_test_integration_machine_gpu_submit(core, display, &clear);
    lib_test_assert(display->control.queued && display->control.render.operand == clear[3] &&
        !display->control.render.clip.width);
    lib_test_assert(display->control.completed == before_clear && !display->control.pending && !display->control.strip.count);
    lib_test_assert(app_runos_board_pci_move(bus, bar, 0, 0) == LIB_STATUS_OK);
    lib_test_assert(!display->control.render.bytes && !display->control.queued && display->chip.pixels[16] == pixel);
    lib_test_assert(!display->control.active && !ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
}

void app_runos_test_integration_machine_check_bar(x86_core_base_machine_context *core)
{
    lib_u8 latch = 0, other = 0;
    app_runos_board_pci_function device = {
        .identity = 0x00055255u, .master_capable = LIB_TRUE, .wired_irq = 11u,
        .bars = {
            {.bytes = 4096u, .prefetch = LIB_TRUE, .owner = &latch},
            {.bytes = 16u, .io = LIB_TRUE, .owner = &latch, .ports = {app_runos_test_integration_machine_read_io, app_runos_test_integration_machine_write_io}},
            {.bytes = 16u, .io = LIB_TRUE, .owner = &other, .ports = {app_runos_test_integration_machine_read_io, app_runos_test_integration_machine_write_io}}
        }
    };
    app_runos_board_pci_bus bus = {.core = core, .slots = {[4] = &device}};
    const x86_core_base_machine_memory_device_route memory = {
        .physical_start = APP_RUNOS_BOARD_PCI_FIRST, .bytes = 4096u,
        .callbacks = {app_runos_test_integration_machine_read_memory, app_runos_test_integration_machine_write_memory, app_runos_test_integration_machine_query},
        .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY
    };
    lib_test_assert(x86_core_base_machine_install_memory_device_routes(core, &memory, 1u,
        LIB_NULL, LIB_NULL, &latch) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_memory_device_range(core, &latch, 0, 0) == LIB_STATUS_OK);
    ibmpc_hardware_board_base_pic_bus *master, *slave;
    lib_test_assert(ibmpc_hardware_board_base_pic_initialize(&master, &slave, core,
        IBMPC_HARDWARE_BOARD_BASE_PIC_TOPOLOGY_CASCADED) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_bind(&device.interrupt, master, slave,
        device.wired_irq) == LIB_STATUS_OK);
    static _Alignas(4096) lib_u32 pixels[IBMPC_HARDWARE_CHIPS_SVGA_MIN_BYTES / sizeof(lib_u32)];
    app_runos_board_power profile = {0};
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_bind(&profile.display_irq,
        master, slave, APP_RUNOS_BOARD_DISPLAY_IRQ) == LIB_STATUS_OK);
    bus.power = &profile;
    app_runos_board_net net = {0};
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_bind(&profile.net_irq, master, slave, APP_RUNOS_BOARD_NET_IRQ) == LIB_STATUS_OK);
    lib_test_assert(app_runos_board_net_install(&net, &bus, 0) == LIB_STATUS_OK);
    app_runos_board_display display = {0};
    lib_test_assert(app_runos_board_display_install(core, &bus, &display, pixels, sizeof(pixels)) == LIB_STATUS_OK);
    bus.power = LIB_NULL; /* Keep the test endpoint in slot four. */
    lib_test_assert(!app_runos_board_display_active(&display));
    lib_test_assert(app_runos_board_pci_install(core, &bus) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x1000u, app_runos_test_integration_machine_bar_code, app_runos_test_integration_machine_bar_code_bytes) == LIB_STATUS_OK);
    const x86_core_base_machine_run_budget limit = {.ticks = 1000000000u};
    x86_core_base_machine_run_result result;
    /* Four single transfers, one paired submission and one empty fence. */
    for (lib_u32 transfer = 1; transfer <= 6; ++transfer) {
        lib_test_assert(x86_core_base_machine_run(core, limit, &result) == LIB_STATUS_OK);
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && display.control.queued);
        app_runos_board_display_service(&display);
        lib_test_assert(display.control.completed == transfer);
    }
    lib_test_assert(x86_core_base_machine_run(core, limit, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_u8 marker;
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x500u, &marker, 1u) == LIB_STATUS_OK);
    lib_test_assert(marker == 1u && latch == 0x63u);
    lib_test_assert(!device.bars[2].enabled);
    app_runos_test_integration_machine_check_unmapped(core, 0xe0000000u);
    lib_test_assert(app_runos_board_display_active(&display));
    lib_test_assert(pixels[0] == 0xff123456u);
    ibmpc_hardware_chips_svga_raster raster;
    lib_test_assert(app_runos_board_display_raster(&display, &raster));
    lib_test_assert(raster.width == 800 && raster.height == 600 && raster.stride == 800);
    lib_test_assert(pixels[raster.width * raster.height - 1u] == 0xabcdefu);
#ifdef __MINGW32__
    lib_test_assert(control_exits == 0u && app_runos_test_integration_machine_pixel_exits == 0u);
    lib_test_assert(app_runos_test_integration_machine_revoked == 2u * IBMPC_HARDWARE_CHIPS_SVGA_MIN_BYTES);
#endif
    app_runos_board_pci_bar *port = &display.pci.bars[1];
    ibmpc_hardware_board_base_pic_irq_source *irq = display.pci.interrupt;
    lib_test_assert(irq && display.pci.line == APP_RUNOS_BOARD_DISPLAY_IRQ);
    lib_u32 value;
    app_runos_board_display_viewport(&display, 0x82890500u);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    lib_test_assert(port->ports.write(port->owner, 12, 4, 1) == LIB_STATUS_OK);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    app_runos_board_display_viewport(&display, 0x826703e4u);
    lib_test_assert(port->ports.read(port->owner, 12, 0, &value) == LIB_STATUS_OK);
    lib_test_assert(value == 0xc26703e4u);
    lib_test_assert(port->ports.write(port->owner, 12, 4, 2) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    /* Only an acknowledged, different target can span a mode drop. */
    lib_test_assert(display.resizing);
    const lib_u32 original = display.chip.mode;
    lib_test_assert(port->ports.write(port->owner, 0, 4, 0) == LIB_STATUS_OK);
    lib_test_assert(display.resizing && !app_runos_board_display_active(&display));
    lib_test_assert(port->ports.write(port->owner, 0, 4, original) == LIB_STATUS_OK);
    lib_test_assert(!display.resizing && app_runos_board_display_active(&display));
    app_runos_board_display_viewport(&display, 0x80000000u | (600u << 16) | 800u);
    lib_test_assert(port->ports.write(port->owner, 12, 4, 2) == LIB_STATUS_OK);
    lib_test_assert(!display.resizing);
    app_runos_board_display_viewport(&display, 0x82890500u);
    lib_test_assert(!display.resizing);
    lib_test_assert(port->ports.write(port->owner, 12, 4, 2) == LIB_STATUS_OK);
    lib_test_assert(display.resizing);
    lib_test_assert(port->ports.write(port->owner, 0, 4, 0) == LIB_STATUS_OK);
    lib_test_assert(port->ports.write(port->owner, 0, 4, 0) == LIB_STATUS_OK);
    lib_test_assert(!display.resizing);
    lib_test_assert(port->ports.write(port->owner, 0, 4, original) == LIB_STATUS_OK);
    app_runos_board_display_viewport(&display, 0u);
    lib_test_assert(ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    lib_test_assert(port->ports.write(port->owner, 12, 4, 0) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(irq));
    app_runos_test_integration_machine_gpu(&bus, &display);
    app_runos_test_integration_machine_net(&bus, &net);
    app_runos_test_integration_machine_check_queue_ram(&bus, &device);
    app_runos_test_integration_machine_check_prd(&bus, &device);
    app_runos_test_integration_machine_check_transfer(&bus, &device, master, slave);
    lib_test_assert(app_runos_board_pci_reset(&bus) == LIB_STATUS_OK);
    lib_test_assert(!ibmpc_hardware_board_base_pic_irq_source_is_asserted(device.interrupt));
    lib_test_assert(!app_runos_board_display_active(&display));
    ibmpc_hardware_board_base_pic_finalize(master, slave);
    app_runos_test_integration_machine_check_unmapped(core, 0xe1000000u);
    lib_test_assert(!device.command && !device.bars[1].enabled);
}
