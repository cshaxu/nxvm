#ifndef IBMPC_HARDWARE_BOARD_BASE_TRACE_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_TRACE_INTERFACE_H

#include "x86-core-base/machine/trace_interface.h"

/* Board event identities share Core's copied scalar envelope and trace owner.
 * Preserve the existing diagnostic stream values and ordering. */
typedef enum ibmpc_hardware_board_base_trace_event_type {
    IBMPC_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE = 9,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH = 10,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE = 11,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE = 12,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE = 13,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_FDC_ADVANCE = 17,
    IBMPC_HARDWARE_BOARD_BASE_TRACE_HDC_ADVANCE = 18
} ibmpc_hardware_board_base_trace_event_type;

#endif
