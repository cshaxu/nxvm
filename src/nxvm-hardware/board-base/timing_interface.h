#ifndef NXVM_HARDWARE_BOARD_BASE_TIMING_INTERFACE_H
#define NXVM_HARDWARE_BOARD_BASE_TIMING_INTERFACE_H

#include "lib/types/scalar_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nxvm_hardware_board_base_state nxvm_hardware_board_base_state;

#define NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT 30u

typedef enum nxvm_hardware_board_base_timing_capability {
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXEC,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_EXCEPT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_PREFETCH,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_RETIRE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CPU_FPU,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_CLOCK,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TIME_LIFECYCLE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_MEMORY,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_PORT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TXN_ARBITRATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEM_RAM_A20_PARITY,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEM_ROM_FIRMWARE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MACHINE_CONFIG,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_KBC_NMI,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_FDC,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_HDC,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_MEDIA_BACKING,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_VADP,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_DISPLAY_PRESENT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_INPUT_HOST,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_TRACE_DEBUG,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_MAILBOX,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_RESOURCE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PLATFORM_WAIT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_SESSION_COMMAND,
    NXVM_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_PRODUCT_DEBUG
} nxvm_hardware_board_base_timing_capability;

typedef enum nxvm_hardware_board_base_timing_disposition {
    NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK,
    NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_NON_GUEST_TIME,
    NXVM_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED
} nxvm_hardware_board_base_timing_disposition;

typedef enum nxvm_hardware_board_base_timing_seam {
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CPU_PROGRAM,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_RETIREMENT,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CLOCK,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_LIFECYCLE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_TRANSACTION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_MEMORY,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_CONFIGURATION,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_DEVICE,
    NXVM_HARDWARE_BOARD_BASE_TIMING_SEAM_OBSERVATION
} nxvm_hardware_board_base_timing_seam;

typedef struct nxvm_hardware_board_base_timing_declaration {
    nxvm_hardware_board_base_timing_capability capability;
    nxvm_hardware_board_base_timing_disposition disposition;
    nxvm_hardware_board_base_timing_seam seam;
} nxvm_hardware_board_base_timing_declaration;

lib_status nxvm_hardware_board_base_get_timing_disposition(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_timing_capability capability,
    nxvm_hardware_board_base_timing_disposition *out_disposition);
lib_status nxvm_hardware_board_base_get_timing_declaration(const nxvm_hardware_board_base_state *board,
    nxvm_hardware_board_base_timing_capability capability,
    nxvm_hardware_board_base_timing_declaration *out_declaration);

/* Validate a complete copied table; source provenance and seam policy remain
 * the board composition's responsibility. */
lib_status nxvm_hardware_board_base_validate_timing_declarations(
    const nxvm_hardware_board_base_timing_declaration *declarations, lib_size count);
/* Construction-only, once-only publication. Failure changes no live entry;
 * the caller's array is not retained. Reset preserves the frozen table. */
lib_status nxvm_hardware_board_base_install_timing_declarations(nxvm_hardware_board_base_state *board,
    const nxvm_hardware_board_base_timing_declaration *declarations, lib_size count);

#ifdef __cplusplus
}
#endif

#endif
