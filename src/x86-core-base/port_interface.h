#ifndef X86_CORE_BASE_PORT_INTERFACE_H
#define X86_CORE_BASE_PORT_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* One transfer at the original width (1, 2 or 4 bytes). The device owns
 * rejection and any partial side effects. Never replay an accepted access.
 * After success, complete once after operand writeback, even on a terminal
 * host error. Completion releases the bus, it does not retire the CPU. */
typedef struct x86_core_base_port_bus {
    lib_status (*transfer)(void *owner, lib_u16 port, lib_u8 bytes,
        lib_bool write, lib_u32 *value);
    void (*complete)(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write);
} x86_core_base_port_bus;

#endif
