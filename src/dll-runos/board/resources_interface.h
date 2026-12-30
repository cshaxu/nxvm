#ifndef DLL_RUNOS_BOARD_RESOURCES_INTERFACE_H
#define DLL_RUNOS_BOARD_RESOURCES_INTERFACE_H

#include "ibmpc-hardware/board-at/wiring_interface.h"

#define DLL_RUNOS_BOARD_PROFILE_VERSION 1u
#define DLL_RUNOS_BOARD_MEMORY_BYTES (2048u * 1024u * 1024u)
#define DLL_RUNOS_BOARD_PCI_IO_FIRST 0xc000u
#define DLL_RUNOS_BOARD_PCI_IO_LAST 0xcfffu
#define DLL_RUNOS_BOARD_PCI_FIRST 0x80000000u
/* The x86 client cannot use remapped RAM above 4 GiB. Reserve the
 * top 512 MiB for PCI, APIC and firmware on the 4 GiB profile. */
#define DLL_RUNOS_BOARD_HIGH_PCI_FIRST 0xe0000000u
#define DLL_RUNOS_BOARD_PCI_LAST 0xfebfffffu
#define DLL_RUNOS_BOARD_BIOS_BASE 0xe0000u
#define DLL_RUNOS_BOARD_BIOS_SHADOW 0x20000u
#define DLL_RUNOS_BOARD_BIOS_BYTES 0x40000u
#define DLL_RUNOS_BOARD_RESET_ALIAS 0xfffc0000u

/* Inclusive reservations, not guest-visible device registrations. */
typedef struct dll_runos_board_range {
    lib_u32 first;
    lib_u32 last;
} dll_runos_board_range;

static const dll_runos_board_range dll_runos_board_memory_map[] = {
    {0u, 0x9ffffu},                              /* conventional */
    {0xa0000u, 0xbffffu},                       /* VGA */
    {0xc0000u, 0xdffffu},                       /* option ROM shadow */
    {DLL_RUNOS_BOARD_BIOS_BASE, DLL_RUNOS_BOARD_BIOS_BASE + DLL_RUNOS_BOARD_BIOS_SHADOW - 1u},
    {0x100000u, DLL_RUNOS_BOARD_PCI_FIRST - 1u},
    {DLL_RUNOS_BOARD_PCI_FIRST, DLL_RUNOS_BOARD_PCI_LAST},          /* PCI memory up to IOAPIC */
    {0xfec00000u, 0xfec00fffu},                 /* IOAPIC */
    {0xfee00000u, 0xfee00fffu},                 /* local APIC */
    {DLL_RUNOS_BOARD_RESET_ALIAS, 0xffffffffu}
};

#define DLL_RUNOS_BOARD_AT_DEVICES ((1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_PIC) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_PIT) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_DMA) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_CMOS) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_KBC) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_MEMORY_CONTROL) | \
                          (1u << IBMPC_HARDWARE_BOARD_AT_DEVICE_BOARD))

#define DLL_RUNOS_BOARD_COM1 0x3f8u
#define DLL_RUNOS_BOARD_COM1_IRQ 4u
#define DLL_RUNOS_BOARD_LPT1 0x378u

static const dll_runos_board_range dll_runos_board_reserved_ports[] = {
    {0x80u, 0x80u},       /* POST */
    {0x170u, 0x177u},    /* secondary ATA */
    {0x376u, 0x376u},
    {0x1f0u, 0x1f7u},     /* M1 primary ATA */
    {0x3f2u, 0x3f2u},     /* legacy controller, no floppy units */
    {0x3f4u, 0x3f5u},
    {0x3f7u, 0x3f7u},
    {0x3f6u, 0x3f6u}, /* primary control */
    {0x3b0u, 0x3dfu},     /* VGA */
    {DLL_RUNOS_BOARD_COM1, DLL_RUNOS_BOARD_COM1 + 7u},
    {DLL_RUNOS_BOARD_LPT1, DLL_RUNOS_BOARD_LPT1 + 2u},
    {0x402u, 0x402u},     /* firmware debug */
    {0x510u, 0x511u},     /* fw_cfg PIO */
    {0x600u, 0x63fu},     /* SeaBIOS PM */
    {0xcf8u, 0xcffu}      /* PCI configuration */
};

#define DLL_RUNOS_BOARD_PIC_CASCADE 2u
#define DLL_RUNOS_BOARD_DMA_CASCADE 4u
#define DLL_RUNOS_BOARD_FDC_DMA 2u
#define DLL_RUNOS_BOARD_FDC_IRQ 6u
#define DLL_RUNOS_BOARD_TICKS_PER_SECOND 1000000000u
#define DLL_RUNOS_BOARD_ATA_IRQ 14u

#endif
