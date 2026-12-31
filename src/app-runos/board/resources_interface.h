#ifndef APP_RUNOS_BOARD_RESOURCES_INTERFACE_H
#define APP_RUNOS_BOARD_RESOURCES_INTERFACE_H

#include "ibmpc-hardware/board-at/wiring_interface.h"

#define APP_RUNOS_BOARD_PROFILE_VERSION 1u
#define APP_RUNOS_BOARD_MEMORY_BYTES (2048u * 1024u * 1024u)
#define APP_RUNOS_BOARD_PCI_IO_FIRST 0xc000u
#define APP_RUNOS_BOARD_PCI_IO_LAST 0xcfffu
#define APP_RUNOS_BOARD_PCI_FIRST 0x80000000u
/* The x86 client cannot use remapped RAM above 4 GiB. Reserve the
 * top 512 MiB for PCI, APIC and firmware on the 4 GiB profile. */
#define APP_RUNOS_BOARD_HIGH_PCI_FIRST 0xe0000000u
#define APP_RUNOS_BOARD_PCI_LAST 0xfebfffffu
#define APP_RUNOS_BOARD_BIOS_BASE 0xe0000u
#define APP_RUNOS_BOARD_BIOS_SHADOW 0x20000u
#define APP_RUNOS_BOARD_BIOS_BYTES 0x40000u
#define APP_RUNOS_BOARD_RESET_ALIAS 0xfffc0000u

/* Inclusive reservations, not guest-visible device registrations. */
typedef struct app_runos_board_range {
    lib_u32 first;
    lib_u32 last;
} app_runos_board_range;

static const app_runos_board_range app_runos_board_memory_map[] = {
    {0u, 0x9ffffu},                              /* conventional */
    {0xa0000u, 0xbffffu},                       /* VGA */
    {0xc0000u, 0xdffffu},                       /* option ROM shadow */
    {APP_RUNOS_BOARD_BIOS_BASE, APP_RUNOS_BOARD_BIOS_BASE + APP_RUNOS_BOARD_BIOS_SHADOW - 1u},
    {0x100000u, APP_RUNOS_BOARD_PCI_FIRST - 1u},
    {APP_RUNOS_BOARD_PCI_FIRST, APP_RUNOS_BOARD_PCI_LAST},          /* PCI memory up to IOAPIC */
    {0xfec00000u, 0xfec00fffu},                 /* IOAPIC */
    {0xfee00000u, 0xfee00fffu},                 /* local APIC */
    {APP_RUNOS_BOARD_RESET_ALIAS, 0xffffffffu}
};

#define APP_RUNOS_BOARD_AT_DEVICES ((1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_PIC) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_PIT) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_DMA) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_CMOS) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_KBC) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_MEMORY_CONTROL) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_BOARD))

#define APP_RUNOS_BOARD_COM1 0x3f8u
#define APP_RUNOS_BOARD_COM1_IRQ 4u
#define APP_RUNOS_BOARD_LPT1 0x378u

static const app_runos_board_range app_runos_board_reserved_ports[] = {
    {0x80u, 0x80u},       /* POST */
    {0x170u, 0x177u},    /* secondary ATA */
    {0x376u, 0x376u},
    {0x1f0u, 0x1f7u},     /* M1 primary ATA */
    {0x3f2u, 0x3f2u},     /* legacy controller, no floppy units */
    {0x3f4u, 0x3f5u},
    {0x3f7u, 0x3f7u},
    {0x3f6u, 0x3f6u}, /* primary control */
    {0x3b0u, 0x3dfu},     /* VGA */
    {APP_RUNOS_BOARD_COM1, APP_RUNOS_BOARD_COM1 + 7u},
    {APP_RUNOS_BOARD_LPT1, APP_RUNOS_BOARD_LPT1 + 2u},
    {0x402u, 0x402u},     /* firmware debug */
    {0x510u, 0x511u},     /* fw_cfg PIO */
    {0x600u, 0x63fu},     /* SeaBIOS PM */
    {0xcf8u, 0xcffu}      /* PCI configuration */
};

#define APP_RUNOS_BOARD_PIC_CASCADE 2u
#define APP_RUNOS_BOARD_DMA_CASCADE 4u
#define APP_RUNOS_BOARD_FDC_DMA 2u
#define APP_RUNOS_BOARD_FDC_IRQ 6u
#define APP_RUNOS_BOARD_TICKS_PER_SECOND 1000000000u
#define APP_RUNOS_BOARD_ATA_IRQ 14u

#endif
