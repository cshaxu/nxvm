#include "board/resources_interface.h"
#include "usb_serial_interface.h"
#include "../product/resources_interface.h"
#include "../storage/optical_window_interface.h"
#include "lib/types/test_interface.h"

#define APP_RUNOS_TEST_BOARD_COUNT(a) (sizeof(a) / sizeof((a)[0]))

static void app_runos_test_board_check_memory(void)
{
    lib_u64 end = 0;
    for (lib_size i = 0; i < APP_RUNOS_TEST_BOARD_COUNT(app_runos_board_memory_map); ++i) {
        const app_runos_board_range r = app_runos_board_memory_map[i];
        lib_test_assert(r.first <= r.last && r.first >= end);
        if (i < 5u) lib_test_assert(r.first == end);
        end = (lib_u64)r.last + 1u;
    }
    lib_test_assert(APP_RUNOS_BOARD_PCI_LAST + 1u == 0xfec00000u);
    lib_test_assert(end == (1ull << 32));
    lib_test_assert(end - APP_RUNOS_BOARD_RESET_ALIAS == APP_RUNOS_BOARD_BIOS_BYTES);
    lib_test_assert(APP_RUNOS_BOARD_BIOS_BASE + APP_RUNOS_BOARD_BIOS_SHADOW - 16u == 0xffff0u);
    lib_test_assert(APP_RUNOS_BOARD_MEMORY_BYTES == 0x80000000u && APP_RUNOS_BOARD_PCI_FIRST == 0x80000000u);
}

static void app_runos_test_board_check_ports(void)
{
    static lib_u8 occupied[65536];
    lib_u32 roles = 0u;
    for (lib_size i = 0; i < IBMPC_HARDWARE_BOARD_AT_PORT_LEAF_COUNT; ++i) {
        const ibmpc_hardware_board_at_port_leaf leaf = ibmpc_hardware_board_at_port_leaves[i];
        const lib_u32 bit = 1u << leaf.device;
        if (!(APP_RUNOS_BOARD_AT_DEVICES & bit)) continue;
        lib_test_assert(!occupied[leaf.port]);
        occupied[leaf.port] = 1u;
        roles |= bit;
    }
    lib_test_assert(roles == APP_RUNOS_BOARD_AT_DEVICES);
    lib_test_assert(!(roles & ((1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_FDC) |
        (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_HDC))));
    lib_test_assert(!occupied[0x3f2] && !occupied[0x1f0] && !occupied[0x80]);
    lib_test_assert(occupied[0x92] && occupied[0x61] && occupied[0x64]);
    for (lib_size i = 0; i < APP_RUNOS_TEST_BOARD_COUNT(app_runos_board_reserved_ports); ++i) {
        const app_runos_board_range r = app_runos_board_reserved_ports[i];
        lib_test_assert(r.first <= r.last && r.last < APP_RUNOS_TEST_BOARD_COUNT(occupied));
        for (lib_u32 port = r.first; port <= r.last; ++port) {
            lib_test_assert(!occupied[port]);
            occupied[port] = 1u;
        }
    }
}

static void app_runos_test_board_check_routes(void)
{
    lib_test_assert(APP_RUNOS_BOARD_PIC_CASCADE == 2u && APP_RUNOS_BOARD_ATA_IRQ == 14u);
    lib_u32 used = (1u << APP_RUNOS_BOARD_PIC_CASCADE) | (1u << APP_RUNOS_BOARD_ATA_IRQ);
    const lib_u8 expected[] = {0u, 1u, 12u, 8u};
    for (lib_size i = 0; i < APP_RUNOS_TEST_BOARD_COUNT(expected); ++i) {
        const ibmpc_hardware_board_at_route *route = ibmpc_hardware_board_at_route_find(
            ibmpc_hardware_board_at_routes_with_aux, APP_RUNOS_TEST_BOARD_COUNT(ibmpc_hardware_board_at_routes_with_aux),
            (ibmpc_hardware_board_at_route_source)i);
        lib_test_assert(route && route->irq == expected[i]);
        lib_test_assert(route->dma_channel == IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL);
        lib_test_assert(!(used & (1u << route->irq)));
        used |= 1u << route->irq;
    }
    lib_test_assert(APP_RUNOS_BOARD_FDC_IRQ == 6u && !(used & (1u << APP_RUNOS_BOARD_FDC_IRQ)));
    lib_test_assert(APP_RUNOS_BOARD_FDC_DMA == 2u && APP_RUNOS_BOARD_DMA_CASCADE == 4u);
}

int main(void)
{
    app_runos_test_product_host_ports();
    app_runos_test_product_config();
    app_runos_test_board_check_usb_serial();
    app_runos_test_storage_check_optical_window();
    lib_test_assert(APP_RUNOS_BOARD_PROFILE_VERSION == 1u);
    app_runos_test_board_check_memory();
    app_runos_test_board_check_ports();
    app_runos_test_board_check_routes();
    return 0;
}
