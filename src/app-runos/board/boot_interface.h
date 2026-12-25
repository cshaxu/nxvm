#ifndef APP_RUNOS_BOARD_BOOT_INTERFACE_H
#define APP_RUNOS_BOARD_BOOT_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Guest physical addresses for the built-in diskless monitor. */
#define APP_RUNOS_BOARD_BOOT_IRQ0 0x500u  /* dword, PIT deliveries */
#define APP_RUNOS_BOARD_BOOT_CMOS 0x504u  /* word, CMOS 34h and 35h */
#define APP_RUNOS_BOARD_BOOT_IRQ8 0x508u  /* dword, periodic RTC deliveries */
#define APP_RUNOS_BOARD_BOOT_A20 0x50cu   /* word, disabled then enabled reads */
#define APP_RUNOS_BOARD_BOOT_IRQ1 0x510u  /* dword, keyboard deliveries */
#define APP_RUNOS_BOARD_BOOT_IRQ12 0x514u /* dword, auxiliary deliveries */
#define APP_RUNOS_BOARD_BOOT_KEYS 0x518u  /* last four translated bytes, newest low */
#define APP_RUNOS_BOARD_BOOT_MOUSE 0x51cu /* last four auxiliary bytes, newest low */

#define APP_RUNOS_BOARD_BOOT_DMA 0x520u   /* word, channel 1 destination */
#define APP_RUNOS_BOARD_BOOT_DMA_STATUS 0x522u /* byte, primary terminal counts */

extern const lib_u8 app_runos_board_boot[4096];

#endif
