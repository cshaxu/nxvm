#include "boot_interface.h"

/* Real-mode instruction bytes. OUT uses an immediate 8-bit port. */
#define APP_RUNOS_BOARD_OUT_BYTE(port, value) 0xb0, (value), 0xe6, (port)
#define APP_RUNOS_BOARD_ADDR16(address) ((address) & 0xffu), ((address) >> 8)

/* Wait for an empty input buffer before a command or data write. */
#define APP_RUNOS_BOARD_KBC_WRITE(port, value) 0xe4, 0x64, 0xa8, 0x02, 0x75, 0xfa, APP_RUNOS_BOARD_OUT_BYTE(port, value)
#define APP_RUNOS_BOARD_KBC_REPLY 0xe4, 0x64, 0xa8, 0x01, 0x74, 0xfa, 0xe4, 0x60
/* Read one PS/2 byte, shift the history and count this interrupt. */
#define APP_RUNOS_BOARD_INPUT_BYTE(history, count) \
    0xe4, 0x60, 0x66, 0xc1, 0x26, APP_RUNOS_BOARD_ADDR16(history), 0x08, \
    0xa2, APP_RUNOS_BOARD_ADDR16(history), 0x66, 0xff, 0x06, APP_RUNOS_BOARD_ADDR16(count)

const lib_u8 app_runos_board_boot[4096] = {
    0xfa,                             /* cli */
    0x66, 0x31, 0xc0,                 /* xor eax,eax */
    0x8e, 0xd8, 0x8e, 0xd0,           /* DS = SS = 0 */
    0xbc, 0x00, 0x7c,                 /* mov sp,7c00h */
    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ0),
    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ8),

    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ1),
    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ12),
    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_KEYS),
    0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_MOUSE),

    /* INT 20h, 28h, 21h and 2Ch point into this ROM. */
    0x66, 0xc7, 0x06, 0x80, 0x00, 0x10, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0xa0, 0x00, 0x20, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0x84, 0x00, 0x40, 0x01, 0x00, 0xff,
    0x66, 0xc7, 0x06, 0xb0, 0x00, 0x60, 0x01, 0x00, 0xff,

    /* Cascaded 8259s, edge triggered, 8086 mode. */
    APP_RUNOS_BOARD_OUT_BYTE(0x20, 0x11), APP_RUNOS_BOARD_OUT_BYTE(0xa0, 0x11),
    APP_RUNOS_BOARD_OUT_BYTE(0x21, 0x20), APP_RUNOS_BOARD_OUT_BYTE(0xa1, 0x28),
    APP_RUNOS_BOARD_OUT_BYTE(0x21, 0x04), APP_RUNOS_BOARD_OUT_BYTE(0xa1, 0x02),
    APP_RUNOS_BOARD_OUT_BYTE(0x21, 0x01), APP_RUNOS_BOARD_OUT_BYTE(0xa1, 0x01),

    /* Read the extended memory count from CMOS in 64 KiB units. */
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x34), 0xe4, 0x71, 0xa2, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_CMOS),
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x35), 0xe4, 0x71, 0xa2, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_CMOS + 1u),

    /* RTC at 2 Hz, periodic interrupts enabled, clear old status. */
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x0a), APP_RUNOS_BOARD_OUT_BYTE(0x71, 0x2f),
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x0c), 0xe4, 0x71,
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x0b), APP_RUNOS_BOARD_OUT_BYTE(0x71, 0x42),

    0x9a, 0x00, 0x03, 0x00, 0xff, /* call far FF00:0300 for the DMA test */

    /* PIT channel 0, mode 2, divisor 11932 for approximately 100 Hz. */
    APP_RUNOS_BOARD_OUT_BYTE(0x43, 0x34), APP_RUNOS_BOARD_OUT_BYTE(0x40, 0x9c), APP_RUNOS_BOARD_OUT_BYTE(0x40, 0x2e),
    0xea, 0x00, 0x02, 0x00, 0xff, /* Continue at FF00:0200. */

    /* STI, HLT, jump back to HLT. Halted CS:EIP = FF00:00000102. */
    [0x100] = 0xfb, 0xf4, 0xeb, 0xfd,

    /* IRQ0. Increment the counter, acknowledge the master and IRET. */
    [0x110] = 0x50, 0x66, 0xff, 0x06, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ0),
    APP_RUNOS_BOARD_OUT_BYTE(0x20, 0x20), 0x58, 0xcf,

    /* IRQ8. Read register C before slave and master EOIs. */
    [0x120] = 0x50, 0x66, 0xff, 0x06, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_IRQ8),
    APP_RUNOS_BOARD_OUT_BYTE(0x70, 0x0c), 0xe4, 0x71,
    APP_RUNOS_BOARD_OUT_BYTE(0xa0, 0x20), 0xe6, 0x20, 0x58, 0xcf,

    [0x140] = 0x50, APP_RUNOS_BOARD_INPUT_BYTE(APP_RUNOS_BOARD_BOOT_KEYS, APP_RUNOS_BOARD_BOOT_IRQ1),
    APP_RUNOS_BOARD_OUT_BYTE(0x20, 0x20), 0x58, 0xcf,

    [0x160] = 0x50, APP_RUNOS_BOARD_INPUT_BYTE(APP_RUNOS_BOARD_BOOT_MOUSE, APP_RUNOS_BOARD_BOOT_IRQ12),
    APP_RUNOS_BOARD_OUT_BYTE(0xa0, 0x20), 0xe6, 0x20, 0x58, 0xcf,

    /* Disable the 8042 A20 source, then exercise the fast gate at 92h.
     * DS:0600 and FFFF:0610 alias only with A20 suppressed. */
    [0x200] = APP_RUNOS_BOARD_KBC_WRITE(0x64, 0xd1), APP_RUNOS_BOARD_KBC_WRITE(0x60, 0x01),
    0xb8, 0xff, 0xff, 0x8e, 0xc0, /* ES = ffff */
    0xe4, 0x92, 0x24, 0xfc, 0x0c, 0x02, 0xe6, 0x92,
    0xc6, 0x06, 0x00, 0x06, 0x5a,
    0x26, 0xc6, 0x06, 0x10, 0x06, 0xa5,
    0xe4, 0x92, 0x24, 0xfc, 0xe6, 0x92,
    0x26, 0xa0, 0x10, 0x06, 0xa2, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_A20),
    0xe4, 0x92, 0x24, 0xfc, 0x0c, 0x02, 0xe6, 0x92,
    0x26, 0xa0, 0x10, 0x06, 0xa2, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_A20 + 1u),

    /* Enable both ports and translation. Consume F4 replies before
     * allowing keyboard and auxiliary IRQs to update the histories. */
    APP_RUNOS_BOARD_KBC_WRITE(0x64, 0x60), APP_RUNOS_BOARD_KBC_WRITE(0x60, 0x44),
    APP_RUNOS_BOARD_KBC_WRITE(0x60, 0xf4), APP_RUNOS_BOARD_KBC_REPLY,
    APP_RUNOS_BOARD_KBC_WRITE(0x64, 0xd4), APP_RUNOS_BOARD_KBC_WRITE(0x60, 0xf4), APP_RUNOS_BOARD_KBC_REPLY,
    APP_RUNOS_BOARD_KBC_WRITE(0x64, 0x60), APP_RUNOS_BOARD_KBC_WRITE(0x60, 0x47),
    APP_RUNOS_BOARD_OUT_BYTE(0xa1, 0xee), APP_RUNOS_BOARD_OUT_BYTE(0x21, 0xf8), /* IRQ8/12, IRQ0/1/2 */
    0xea, 0x00, 0x01, 0x00, 0xff,

    /* 8237 memory-to-memory transfer. Clear destination and TC marker
     * before each request. Only DMA copies the word from 0000:0530. */
    [0x300] = 0x66, 0x31, 0xc0, 0x66, 0xa3, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_DMA),
    0xc7, 0x06, 0x30, 0x05, 0x55, 0x66,
    APP_RUNOS_BOARD_OUT_BYTE(0x0c, 0x00), /* Low byte first on address and count writes. */
    APP_RUNOS_BOARD_OUT_BYTE(0x87, 0), APP_RUNOS_BOARD_OUT_BYTE(0x00, 0x30), APP_RUNOS_BOARD_OUT_BYTE(0x00, 0x05),
    APP_RUNOS_BOARD_OUT_BYTE(0x01, 1), APP_RUNOS_BOARD_OUT_BYTE(0x01, 0), APP_RUNOS_BOARD_OUT_BYTE(0x0b, 0x80),
    APP_RUNOS_BOARD_OUT_BYTE(0x83, 0), APP_RUNOS_BOARD_OUT_BYTE(0x02, APP_RUNOS_BOARD_BOOT_DMA & 0xffu),
    APP_RUNOS_BOARD_OUT_BYTE(0x02, APP_RUNOS_BOARD_BOOT_DMA >> 8),
    APP_RUNOS_BOARD_OUT_BYTE(0x03, 1), APP_RUNOS_BOARD_OUT_BYTE(0x03, 0), APP_RUNOS_BOARD_OUT_BYTE(0x0b, 0x81),
    APP_RUNOS_BOARD_OUT_BYTE(0x08, 1), APP_RUNOS_BOARD_OUT_BYTE(0x0a, 0), APP_RUNOS_BOARD_OUT_BYTE(0x0a, 1),
    APP_RUNOS_BOARD_OUT_BYTE(0xd6, 0xc0), APP_RUNOS_BOARD_OUT_BYTE(0xd4, 0), /* cascade */
    APP_RUNOS_BOARD_OUT_BYTE(0x09, 0x04), /* software request on channel 0 */

    /* IN AL,08h clears TC. Keep the completing or last sample after
     * at most 256 reads. LOOPZ continues only while TC1 is clear. */
    0xb9, 0x00, 0x01, 0xe4, 0x08, 0xa8, 0x02, 0xe1, 0xfa,
    0xa2, APP_RUNOS_BOARD_ADDR16(APP_RUNOS_BOARD_BOOT_DMA_STATUS),
    APP_RUNOS_BOARD_OUT_BYTE(0x08, 0x00), 0xcb, /* leave memory-to-memory mode and RETF */

    /* Reset alias FFFFFFF0h jumps to FF00:0000. */
    [0xff0] = 0xea, 0x00, 0x00, 0x00, 0xff
};
