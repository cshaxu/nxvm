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
    lib_u32 interrupt_line;
} functions[] = {
    {0x00015255u, 0u, 0x06000001u, 0u},            /* Host bridge */
    {0x00025255u, 1u, 0x01010001u, RUNOS_ATA_IRQ}, /* Legacy IDE */
    {0x00035255u, 0u, 0x06010001u, 0u}             /* PCI to ISA */
};

static lib_u32 configuration(lib_u32 address)
{
    const lib_u32 slot = (address >> 11u) & 31u;
    /* Reject a disabled cycle, nonzero bus/function or an empty slot. */
    if ((address & 0x80ff0700u) != PCI_ENABLE ||
        slot >= sizeof(functions) / sizeof(functions[0])) return LIB_UINT32_MAX;

    switch (address & 0xfcu) {
    case 0x00u: return functions[slot].identity;
    case 0x04u: return functions[slot].command;
    case 0x08u: return functions[slot].class_revision;
    case 0x3cu: return functions[slot].interrupt_line;
    default: return 0u;
    }
}

static lib_status read_lane(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    const lib_u32 address = *(const lib_u32 *)owner;
    const lib_u32 word = port < PCI_DATA ? address : configuration(address);
    (void)tick;
    *value = (word >> ((port & 3u) * 8u)) & 0xffu;
    return LIB_STATUS_OK;
}

static lib_status select_address(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    (void)port;
    if (bytes == 4u) *(lib_u32 *)owner = value & 0x80fffffcu;
    return LIB_STATUS_OK;
}

lib_status runos_pci_install(x86_core_machine *core, lib_u32 *address)
{
    /* Split reads by lane. Keep OUT DX,EAX atomic so CF9 byte writes
     * continue to belong solely to the system reset controller. */
    x86_core_machine_port_route routes[9] = {0};
    for (lib_u16 i = 0u; i < 8u; ++i) {
        routes[i].address = (lib_u16)(PCI_ADDRESS + i);
        routes[i].owner = address;
        routes[i].read = read_lane;
        routes[i].byte_lane_end = i < 4u ? PCI_DATA : PCI_DATA + 4u;
    }
    routes[8] = (x86_core_machine_port_route){
        .address = PCI_ADDRESS, .owner = address, .write = select_address
    };
    return x86_core_machine_install_port_routes(core, routes, 9u);
}
