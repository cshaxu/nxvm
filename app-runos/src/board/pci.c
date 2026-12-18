#include "pci_interface.h"
#include "resources_interface.h"
#include "x86-core-base/machine/port_interface.h"

#define PCI_ADDRESS 0xcf8u
#define PCI_DATA 0xcfcu
#define PCI_ENABLE 0x80000000u

/* Private RunOS virtual IDs. Single-function devices, bus zero.
 * Fixed compatibility decoding, no relocatable BARs or bus mastering. */
static const struct {
    lib_u32 identity;
    lib_u32 command;
    lib_u32 class_revision;
} functions[] = {
    {0x00015255u, 0u, 0x06000001u}, /* Host bridge */
    {0x00025255u, 1u, 0x01010001u}, /* Legacy IDE */
    {0x00035255u, 0u, 0x06010001u}  /* PCI to ISA */
};

void runos_pci_reset(runos_pci_bus *bus)
{
    *bus = (runos_pci_bus){.ide_line = RUNOS_ATA_IRQ};
}

static lib_bool present(lib_u32 address, lib_u32 slot)
{
    return (address & 0x80ff0700u) == PCI_ENABLE &&
        slot < sizeof(functions) / sizeof(functions[0]);
}

static lib_u32 configuration(const runos_pci_bus *bus)
{
    const lib_u32 address = bus->address;
    const lib_u32 slot = (address >> 11u) & 31u;
    if (!present(address, slot)) return LIB_UINT32_MAX;

    switch (address & 0xfcu) {
    case 0x00u: return functions[slot].identity;
    case 0x04u: return functions[slot].command;
    case 0x08u: return functions[slot].class_revision;
    case 0x0cu: return bus->cache_line[slot];
    case 0x3cu: return slot == 1u ? bus->ide_line : 0u;
    default: return 0u;
    }
}

static lib_status read_lane(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const runos_pci_bus *bus = owner;
    const lib_u32 word = port < PCI_DATA ? bus->address : configuration(bus);
    (void)tick;
    *value = (word >> ((port & 3u) * 8u)) & 0xffu;
    return LIB_STATUS_OK;
}

static lib_status select_address(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_pci_bus *bus = owner;
    (void)port;
    if (bytes == 4u) bus->address = value & 0x80fffffcu;
    return LIB_STATUS_OK;
}

static lib_status write_data(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    runos_pci_bus *bus = owner;
    const lib_u32 slot = (bus->address >> 11u) & 31u;
    /* Both writable fields occupy byte zero. Interrupt Line is software
     * metadata only, the compatibility channel remains wired to IRQ14. */
    if (port != PCI_DATA || !present(bus->address, slot)) return LIB_STATUS_OK;
    (void)bytes;
    const lib_u32 offset = bus->address & 0xfcu;
    if (offset == 0x0cu) bus->cache_line[slot] = (lib_u8)value;
    if (offset == 0x3cu && slot == 1u) bus->ide_line = (lib_u8)value;
    return LIB_STATUS_OK;
}

lib_status runos_pci_install(x86_core_machine *core, runos_pci_bus *bus)
{
    /* Split reads by lane. Keep OUT DX,EAX atomic so CF9 byte writes
     * continue to belong solely to the system reset controller. */
    x86_core_machine_port_route routes[10] = {0};
    runos_pci_reset(bus);
    for (lib_u16 i = 0u; i < 8u; ++i) {
        routes[i].address = (lib_u16)(PCI_ADDRESS + i);
        routes[i].owner = bus;
        routes[i].read = read_lane;
        routes[i].byte_lane_end = i < 4u ? PCI_DATA : PCI_DATA + 4u;
    }
    routes[8] = (x86_core_machine_port_route){
        .address = PCI_ADDRESS, .owner = bus, .write = select_address
    };
    routes[9] = (x86_core_machine_port_route){
        .address = PCI_DATA, .owner = bus, .write = write_data
    };
    return x86_core_machine_install_port_routes(core, routes, 10u);
}
