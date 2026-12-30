#ifndef IBMPC_HARDWARE_BOARD_AT_WIRING_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_AT_WIRING_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum ibmpc_hardware_board_at_device_role {
    IBMPC_HARDWARE_BOARD_AT_DEVICE_PIC,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_PIT,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_DMA,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_KBC,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_SEQUENCER,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_GRAPHICS,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_VADP_ATTRIBUTE,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_CMOS,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_FDC,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_HDC,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_MEMORY_CONTROL,
    IBMPC_HARDWARE_BOARD_AT_DEVICE_BOARD
} ibmpc_hardware_board_at_device_role;

#define IBMPC_HARDWARE_BOARD_AT_NO_DMA_CHANNEL 0xffu
#define IBMPC_HARDWARE_BOARD_AT_DEVICE_MASK_ALL ((1u << (IBMPC_HARDWARE_BOARD_AT_DEVICE_BOARD + 1u)) - 1u)

typedef struct ibmpc_hardware_board_at_port_leaf {
    ibmpc_hardware_board_at_device_role device;
    lib_u16 port;
    lib_u8 read;
    lib_u8 write;
} ibmpc_hardware_board_at_port_leaf;

typedef enum ibmpc_hardware_board_at_route_source {
    IBMPC_HARDWARE_BOARD_AT_ROUTE_PIT_IRQ0,
    IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_KEYBOARD_IRQ1,
    IBMPC_HARDWARE_BOARD_AT_ROUTE_KBC_AUX_IRQ12,
    IBMPC_HARDWARE_BOARD_AT_ROUTE_CMOS_IRQ8,
    IBMPC_HARDWARE_BOARD_AT_ROUTE_FDC_IRQ6_DMA2
} ibmpc_hardware_board_at_route_source;

typedef struct ibmpc_hardware_board_at_route {
    ibmpc_hardware_board_at_route_source source;
    lib_u8 irq;
    lib_u8 dma_channel;
} ibmpc_hardware_board_at_route;

/* Immutable AT endpoint grammar; compositions select enabled device bits.
 * These are declarations, never live chip/register state or a model selector. */
#define IBMPC_HARDWARE_BOARD_AT_PORT_LEAF_COUNT 78u
extern const ibmpc_hardware_board_at_port_leaf ibmpc_hardware_board_at_port_leaves[IBMPC_HARDWARE_BOARD_AT_PORT_LEAF_COUNT];
extern const ibmpc_hardware_board_at_route ibmpc_hardware_board_at_routes_with_aux[5u];
extern const ibmpc_hardware_board_at_route ibmpc_hardware_board_at_routes_without_aux[4u];

/* Borrowed immutable results. Enabled roles are explicit composition input. */
const ibmpc_hardware_board_at_port_leaf *ibmpc_hardware_board_at_port_leaf_find(const ibmpc_hardware_board_at_port_leaf *leaves,
    lib_size count, lib_u32 enabled, ibmpc_hardware_board_at_device_role device, lib_u16 port);
const ibmpc_hardware_board_at_port_leaf *ibmpc_hardware_board_at_port_leaf_at(const ibmpc_hardware_board_at_port_leaf *leaves,
    lib_size count, lib_u32 enabled, ibmpc_hardware_board_at_device_role device, lib_size ordinal);
const ibmpc_hardware_board_at_route *ibmpc_hardware_board_at_route_find(const ibmpc_hardware_board_at_route *routes,
    lib_size count, ibmpc_hardware_board_at_route_source source);

#endif
