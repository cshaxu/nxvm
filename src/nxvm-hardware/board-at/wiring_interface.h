#ifndef NXVM_BOARD_AT_WIRING_INTERFACE_H
#define NXVM_BOARD_AT_WIRING_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum nxvm_board_at_device_role {
    NXVM_BOARD_AT_DEVICE_PIC,
    NXVM_BOARD_AT_DEVICE_PIT,
    NXVM_BOARD_AT_DEVICE_DMA,
    NXVM_BOARD_AT_DEVICE_KBC,
    NXVM_BOARD_AT_DEVICE_VADP,
    NXVM_BOARD_AT_DEVICE_VADP_SEQUENCER,
    NXVM_BOARD_AT_DEVICE_VADP_GRAPHICS,
    NXVM_BOARD_AT_DEVICE_VADP_ATTRIBUTE,
    NXVM_BOARD_AT_DEVICE_CMOS,
    NXVM_BOARD_AT_DEVICE_FDC,
    NXVM_BOARD_AT_DEVICE_HDC,
    NXVM_BOARD_AT_DEVICE_MEMORY_CONTROL,
    NXVM_BOARD_AT_DEVICE_BOARD
} nxvm_board_at_device_role;

#define NXVM_BOARD_AT_NO_DMA_CHANNEL 0xffu
#define NXVM_BOARD_AT_DEVICE_MASK_ALL ((1u << (NXVM_BOARD_AT_DEVICE_BOARD + 1u)) - 1u)

typedef struct nxvm_board_at_port_leaf {
    nxvm_board_at_device_role device;
    lib_u16 port;
    lib_u8 read;
    lib_u8 write;
} nxvm_board_at_port_leaf;

typedef enum nxvm_board_at_route_source {
    NXVM_BOARD_AT_ROUTE_PIT_IRQ0,
    NXVM_BOARD_AT_ROUTE_KBC_KEYBOARD_IRQ1,
    NXVM_BOARD_AT_ROUTE_KBC_AUX_IRQ12,
    NXVM_BOARD_AT_ROUTE_CMOS_IRQ8,
    NXVM_BOARD_AT_ROUTE_FDC_IRQ6_DMA2
} nxvm_board_at_route_source;

typedef struct nxvm_board_at_route {
    nxvm_board_at_route_source source;
    lib_u8 irq;
    lib_u8 dma_channel;
} nxvm_board_at_route;

/* Immutable AT endpoint grammar; compositions select enabled device bits.
 * These are declarations, never live chip/register state or a model selector. */
#define NXVM_BOARD_AT_PORT_LEAF_COUNT 78u
extern const nxvm_board_at_port_leaf nxvm_board_at_port_leaves[NXVM_BOARD_AT_PORT_LEAF_COUNT];
extern const nxvm_board_at_route nxvm_board_at_routes_with_aux[5u];
extern const nxvm_board_at_route nxvm_board_at_routes_without_aux[4u];

/* Borrowed immutable results. Enabled roles are explicit composition input. */
const nxvm_board_at_port_leaf *nxvm_board_at_port_leaf_find(const nxvm_board_at_port_leaf *leaves,
    lib_size count, lib_u32 enabled, nxvm_board_at_device_role device, lib_u16 port);
const nxvm_board_at_port_leaf *nxvm_board_at_port_leaf_at(const nxvm_board_at_port_leaf *leaves,
    lib_size count, lib_u32 enabled, nxvm_board_at_device_role device, lib_size ordinal);
const nxvm_board_at_route *nxvm_board_at_route_find(const nxvm_board_at_route *routes,
    lib_size count, nxvm_board_at_route_source source);

#endif
