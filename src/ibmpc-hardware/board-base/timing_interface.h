#ifndef IBMPC_HARDWARE_BOARD_BASE_TIMING_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_TIMING_INTERFACE_H

#include "lib/types/scalar_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ibmpc_hardware_board_base_state ibmpc_hardware_board_base_state;

#define IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT 30u

typedef enum ibmpc_hardware_board_base_timing_capability {
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_PREFETCH,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_RETIRE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_FPU,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_CLOCK,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_LIFECYCLE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_MEMORY,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_PORT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_ARBITRATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEM_RAM_A20_PARITY,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEM_ROM_FIRMWARE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MACHINE_CONFIG,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_KBC_NMI,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_FDC,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_HDC,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEDIA_BACKING,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_VADP,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_INPUT_HOST,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TRACE_DEBUG,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_MAILBOX,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_RESOURCE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_WAIT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_SESSION_COMMAND,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG
} ibmpc_hardware_board_base_timing_capability;

typedef enum ibmpc_hardware_board_base_timing_disposition {
    IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED
} ibmpc_hardware_board_base_timing_disposition;

typedef enum ibmpc_hardware_board_base_timing_seam {
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_RETIREMENT,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CLOCK,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_CONFIGURATION,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    IBMPC_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION
} ibmpc_hardware_board_base_timing_seam;

typedef struct ibmpc_hardware_board_base_timing_declaration {
    ibmpc_hardware_board_base_timing_capability capability;
    ibmpc_hardware_board_base_timing_disposition disposition;
    ibmpc_hardware_board_base_timing_seam seam;
} ibmpc_hardware_board_base_timing_declaration;

lib_status ibmpc_hardware_board_base_get_timing_disposition(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_timing_capability capability,
    ibmpc_hardware_board_base_timing_disposition *out_disposition);
lib_status ibmpc_hardware_board_base_get_timing_declaration(const ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_board_base_timing_capability capability,
    ibmpc_hardware_board_base_timing_declaration *out_declaration);

/* Validate a complete copied table; source provenance and seam policy remain
 * the board composition's responsibility. */
lib_status ibmpc_hardware_board_base_validate_timing_declarations(
    const ibmpc_hardware_board_base_timing_declaration *declarations, lib_size count);
/* Construction-only, once-only publication. Failure changes no live entry;
 * the caller's array is not retained. Reset preserves the frozen table. */
lib_status ibmpc_hardware_board_base_install_timing_declarations(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_timing_declaration *declarations, lib_size count);

#ifdef __cplusplus
}
#endif

#endif
