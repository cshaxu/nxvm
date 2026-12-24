#ifndef NXVM_HARDWARE_BOARD_BASE_TRACE_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_TRACE_INTERFACE_H

#include "x86-core-base/machine/trace_interface.h"

/* Board event identities share Core's copied scalar envelope and trace owner.
 * Preserve the existing diagnostic stream values and ordering. */
typedef enum nxvm_hardware_board_base_trace_event_type {
    NXVM_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE = 9,
    NXVM_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH = 10,
    NXVM_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE = 11,
    NXVM_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE = 12,
    NXVM_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE = 13,
    NXVM_HARDWARE_BOARD_BASE_TRACE_FDC_ADVANCE = 17,
    NXVM_HARDWARE_BOARD_BASE_TRACE_HDC_ADVANCE = 18
} nxvm_hardware_board_base_trace_event_type;

#endif
