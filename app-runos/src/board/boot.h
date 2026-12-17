#ifndef RUNOS_BOARD_BOOT_H
#define RUNOS_BOARD_BOOT_H

#include "lib/types/types_interface.h"

/* Guest physical addresses for the built-in diskless monitor. */
#define RUNOS_BOOT_IRQ0 0x500u  /* dword, PIT deliveries */
#define RUNOS_BOOT_CMOS 0x504u  /* word, CMOS 34h and 35h */
#define RUNOS_BOOT_IRQ8 0x508u  /* dword, periodic RTC deliveries */

extern const lib_u8 runos_boot[4096];

#endif
