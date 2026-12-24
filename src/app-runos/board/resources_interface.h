#ifndef RUNOS_BOARD_RESOURCES_H
#define RUNOS_BOARD_RESOURCES_H

#include "nxvm-hardware/board-at/wiring_interface.h"

#define RUNOS_PROFILE_VERSION 1u
#define RUNOS_MEMORY_BYTES (1024u * 1024u * 1024u)
#define RUNOS_CMOS_ABOVE_16M ((RUNOS_MEMORY_BYTES - 0x1000000u) >> 16)
#define RUNOS_PCI_IO_FIRST 0xc000u
#define RUNOS_PCI_IO_LAST 0xcfffu
#define RUNOS_PCI_FIRST 0x80000000u
#define RUNOS_PCI_LAST 0xfebfffffu
#define RUNOS_BIOS_BASE 0xe0000u
#define RUNOS_BIOS_SHADOW 0x20000u
#define RUNOS_BIOS_BYTES 0x40000u
#define RUNOS_RESET_ALIAS 0xfffc0000u

/* Inclusive reservations, not guest-visible device registrations. */
typedef struct runos_range {
    lib_u32 first;
    lib_u32 last;
} runos_range;

static const runos_range runos_memory_map[] = {
    {0u, 0x9ffffu},                              /* conventional */
    {0xa0000u, 0xbffffu},                       /* VGA */
    {0xc0000u, 0xdffffu},                       /* option ROM shadow */
    {RUNOS_BIOS_BASE, RUNOS_BIOS_BASE + RUNOS_BIOS_SHADOW - 1u},
    {0x100000u, RUNOS_MEMORY_BYTES - 1u},
    {RUNOS_PCI_FIRST, RUNOS_PCI_LAST},          /* PCI memory up to IOAPIC */
    {0xfec00000u, 0xfec00fffu},                 /* IOAPIC */
    {0xfee00000u, 0xfee00fffu},                 /* local APIC */
    {RUNOS_RESET_ALIAS, 0xffffffffu}
};

#define RUNOS_AT_DEVICES ((1u << NXVM_HARDWARE_BOARD_AT_DEVICE_PIC) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_PIT) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_DMA) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_CMOS) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_KBC) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_MEMORY_CONTROL) | \
                          (1u << NXVM_HARDWARE_BOARD_AT_DEVICE_BOARD))

#define RUNOS_COM1 0x3f8u
#define RUNOS_COM1_IRQ 4u
#define RUNOS_LPT1 0x378u

static const runos_range runos_reserved_ports[] = {
    {0x80u, 0x80u},       /* POST */
    {0x170u, 0x177u},    /* secondary ATA */
    {0x376u, 0x376u},
    {0x1f0u, 0x1f7u},     /* M1 primary ATA */
    {0x3f2u, 0x3f2u},     /* legacy controller, no floppy units */
    {0x3f4u, 0x3f5u},
    {0x3f7u, 0x3f7u},
    {0x3f6u, 0x3f6u}, /* primary control */
    {0x3b0u, 0x3dfu},     /* VGA */
    {RUNOS_COM1, RUNOS_COM1 + 7u},
    {RUNOS_LPT1, RUNOS_LPT1 + 2u},
    {0x402u, 0x402u},     /* firmware debug */
    {0x510u, 0x511u},     /* fw_cfg PIO */
    {0x600u, 0x63fu},     /* SeaBIOS PM */
    {0xcf8u, 0xcffu}      /* PCI configuration */
};

#define RUNOS_PIC_CASCADE 2u
#define RUNOS_DMA_CASCADE 4u
#define RUNOS_FDC_DMA 2u
#define RUNOS_FDC_IRQ 6u
#define RUNOS_TICKS_PER_SECOND 1000000000u
#define RUNOS_ATA_IRQ 14u

#endif
