#include "boot_interface.h"

/* Real-mode instruction bytes. OUT uses an immediate 8-bit port. */
#define DLL_RUNOS_BOARD_OUT_BYTE(port, value) 0xb0, (value), 0xe6, (port)
#define DLL_RUNOS_BOARD_ADDR16(address) ((address) & 0xffu), ((address) >> 8)

/* Wait for an empty input buffer before a command or data write. */
#define DLL_RUNOS_BOARD_KBC_WRITE(port, value) 0xe4, 0x64, 0xa8, 0x02, 0x75, 0xfa, DLL_RUNOS_BOARD_OUT_BYTE(port, value)
#define DLL_RUNOS_BOARD_KBC_REPLY 0xe4, 0x64, 0xa8, 0x01, 0x74, 0xfa, 0xe4, 0x60
/* Read one PS/2 byte, shift the history and count this interrupt. */
#define DLL_RUNOS_BOARD_INPUT_BYTE(history, count) \
    0xe4, 0x60, 0x66, 0xc1, 0x26, DLL_RUNOS_BOARD_ADDR16(history), 0x08, \
    0xa2, DLL_RUNOS_BOARD_ADDR16(history), 0x66, 0xff, 0x06, DLL_RUNOS_BOARD_ADDR16(count)

const lib_u8 dll_runos_board_boot[4096] = {
    0xfa,                             /* cli */
    0x66, 0x31, 0xc0,                 /* xor eax,eax */
    0x8e, 0xd8, 0x8e, 0xd0,           /* DS = SS = 0 */
    0xbc, 0x00, 0x7c,                 /* mov sp,7c00h */
    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ0),
    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ8),

    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ1),
    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ12),
    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_KEYS),
    0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_MOUSE),

    /* INT 20h, 28h, 21h and 2Ch point into this ROM. */
    0x66, 0xc7, 0x06, 0x80, 0x00, 0x10, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0xa0, 0x00, 0x20, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0x84, 0x00, 0x40, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0xb0, 0x00, 0x60, 0x01, 0x00, 0xff,

    /* Cascaded 8259s, edge triggered, 8086 mode. */
    DLL_RUNOS_BOARD_OUT_BYTE(0x20, 0x11), DLL_RUNOS_BOARD_OUT_BYTE(0xa0, 0x11),
    DLL_RUNOS_BOARD_OUT_BYTE(0x21, 0x20), DLL_RUNOS_BOARD_OUT_BYTE(0xa1, 0x28),
    DLL_RUNOS_BOARD_OUT_BYTE(0x21, 0x04), DLL_RUNOS_BOARD_OUT_BYTE(0xa1, 0x02),
    DLL_RUNOS_BOARD_OUT_BYTE(0x21, 0x01), DLL_RUNOS_BOARD_OUT_BYTE(0xa1, 0x01),

    /* Read the extended memory count from CMOS in 64 KiB units. */
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x34), 0xe4, 0x71, 0xa2, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_CMOS),
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x35), 0xe4, 0x71, 0xa2, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_CMOS + 1u),

    /* RTC at 2 Hz, periodic interrupts enabled, clear old status. */
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x0a), DLL_RUNOS_BOARD_OUT_BYTE(0x71, 0x2f),
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x0c), 0xe4, 0x71,
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x0b), DLL_RUNOS_BOARD_OUT_BYTE(0x71, 0x42),

    0x9a, 0x00, 0x03, 0x00, 0xff, /* call far FF00:0300 for the DMA test */

    /* PIT channel 0, mode 2, divisor 11932 for approximately 100 Hz. */
    DLL_RUNOS_BOARD_OUT_BYTE(0x43, 0x34), DLL_RUNOS_BOARD_OUT_BYTE(0x40, 0x9c), DLL_RUNOS_BOARD_OUT_BYTE(0x40, 0x2e),
    0xea, 0x00, 0x02, 0x00, 0xff, /* Continue at FF00:0200. */

    /* STI, HLT, jump back to HLT. Halted CS:EIP = FF00:00000102. */
    [0x100] = 0xfb, 0xf4, 0xeb, 0xfd,

    /* IRQ0. Increment the counter, acknowledge the master and IRET. */
    [0x110] = 0x50, 0x66, 0xff, 0x06, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ0),
    DLL_RUNOS_BOARD_OUT_BYTE(0x20, 0x20), 0x58, 0xcf,

    /* IRQ8. Read register C before slave and master EOIs. */
    [0x120] = 0x50, 0x66, 0xff, 0x06, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_IRQ8),
    DLL_RUNOS_BOARD_OUT_BYTE(0x70, 0x0c), 0xe4, 0x71,
    DLL_RUNOS_BOARD_OUT_BYTE(0xa0, 0x20), 0xe6, 0x20, 0x58, 0xcf,

    [0x140] = 0x50, DLL_RUNOS_BOARD_INPUT_BYTE(DLL_RUNOS_BOARD_BOOT_KEYS, DLL_RUNOS_BOARD_BOOT_IRQ1),
    DLL_RUNOS_BOARD_OUT_BYTE(0x20, 0x20), 0x58, 0xcf,

    [0x160] = 0x50, DLL_RUNOS_BOARD_INPUT_BYTE(DLL_RUNOS_BOARD_BOOT_MOUSE, DLL_RUNOS_BOARD_BOOT_IRQ12),
    DLL_RUNOS_BOARD_OUT_BYTE(0xa0, 0x20), 0xe6, 0x20, 0x58, 0xcf,

    /* Disable the 8042 A20 source, then exercise the fast gate at 92h.
     * DS:0600 and FFFF:0610 alias only with A20 suppressed. */
    [0x200] = DLL_RUNOS_BOARD_KBC_WRITE(0x64, 0xd1), DLL_RUNOS_BOARD_KBC_WRITE(0x60, 0x01),
    0xb8, 0xff, 0xff, 0x8e, 0xc0, /* ES = ffff */
    0xe4, 0x92, 0x24, 0xfc, 0x0c, 0x02, 0xe6, 0x92,
    0xc6, 0x06, 0x00, 0x06, 0x5a,
    0x26, 0xc6, 0x06, 0x10, 0x06, 0xa5,
    0xe4, 0x92, 0x24, 0xfc, 0xe6, 0x92,
    0x26, 0xa0, 0x10, 0x06, 0xa2, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_A20),
    0xe4, 0x92, 0x24, 0xfc, 0x0c, 0x02, 0xe6, 0x92,
    0x26, 0xa0, 0x10, 0x06, 0xa2, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_A20 + 1u),

    /* Enable both ports and translation. Consume F4 replies before
     * allowing keyboard and auxiliary IRQs to update the histories. */
    DLL_RUNOS_BOARD_KBC_WRITE(0x64, 0x60), DLL_RUNOS_BOARD_KBC_WRITE(0x60, 0x44),
    DLL_RUNOS_BOARD_KBC_WRITE(0x60, 0xf4), DLL_RUNOS_BOARD_KBC_REPLY,
    DLL_RUNOS_BOARD_KBC_WRITE(0x64, 0xd4), DLL_RUNOS_BOARD_KBC_WRITE(0x60, 0xf4), DLL_RUNOS_BOARD_KBC_REPLY,
    DLL_RUNOS_BOARD_KBC_WRITE(0x64, 0x60), DLL_RUNOS_BOARD_KBC_WRITE(0x60, 0x47),
    DLL_RUNOS_BOARD_OUT_BYTE(0xa1, 0xee), DLL_RUNOS_BOARD_OUT_BYTE(0x21, 0xf8), /* IRQ8/12, IRQ0/1/2 */
    0xea, 0x00, 0x01, 0x00, 0xff,

    /* 8237 memory-to-memory transfer. Clear destination and TC marker
     * before each request. Only DMA copies the word from 0000:0530. */
    [0x300] = 0x66, 0x31, 0xc0, 0x66, 0xa3, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_DMA),
    0xc7, 0x06, 0x30, 0x05, 0x55, 0x66,
    DLL_RUNOS_BOARD_OUT_BYTE(0x0c, 0x00), /* Low byte first on address and count writes. */
    DLL_RUNOS_BOARD_OUT_BYTE(0x87, 0), DLL_RUNOS_BOARD_OUT_BYTE(0x00, 0x30), DLL_RUNOS_BOARD_OUT_BYTE(0x00, 0x05),
    DLL_RUNOS_BOARD_OUT_BYTE(0x01, 1), DLL_RUNOS_BOARD_OUT_BYTE(0x01, 0), DLL_RUNOS_BOARD_OUT_BYTE(0x0b, 0x80),
    DLL_RUNOS_BOARD_OUT_BYTE(0x83, 0), DLL_RUNOS_BOARD_OUT_BYTE(0x02, DLL_RUNOS_BOARD_BOOT_DMA & 0xffu),
    DLL_RUNOS_BOARD_OUT_BYTE(0x02, DLL_RUNOS_BOARD_BOOT_DMA >> 8),
    DLL_RUNOS_BOARD_OUT_BYTE(0x03, 1), DLL_RUNOS_BOARD_OUT_BYTE(0x03, 0), DLL_RUNOS_BOARD_OUT_BYTE(0x0b, 0x81),
    DLL_RUNOS_BOARD_OUT_BYTE(0x08, 1), DLL_RUNOS_BOARD_OUT_BYTE(0x0a, 0), DLL_RUNOS_BOARD_OUT_BYTE(0x0a, 1),
    DLL_RUNOS_BOARD_OUT_BYTE(0xd6, 0xc0), DLL_RUNOS_BOARD_OUT_BYTE(0xd4, 0), /* cascade */
    DLL_RUNOS_BOARD_OUT_BYTE(0x09, 0x04), /* software request on channel 0 */

    /* IN AL,08h clears TC. Keep the completing or last sample after
     * at most 256 reads. LOOPZ continues only while TC1 is clear. */
    0xb9, 0x00, 0x01, 0xe4, 0x08, 0xa8, 0x02, 0xe1, 0xfa,
    0xa2, DLL_RUNOS_BOARD_ADDR16(DLL_RUNOS_BOARD_BOOT_DMA_STATUS),
    DLL_RUNOS_BOARD_OUT_BYTE(0x08, 0x00), 0xcb, /* leave memory-to-memory mode and RETF */

    /* Reset alias FFFFFFF0h jumps to FF00:0000. */
    [0xff0] = 0xea, 0x00, 0x00, 0x00, 0xff
};
