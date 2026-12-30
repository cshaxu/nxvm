#ifndef IBMPC_HARDWARE_BOARD_BASE_FDC_CONFIG_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_FDC_CONFIG_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/chips/fdc8272/fdc8272_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

#define IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT 4u

typedef struct ibmpc_hardware_board_base_fdc_config {
    lib_u16 dor_port;
    lib_u16 status_port;
    lib_u16 data_port;
    /* Zero omits an optional direction or control endpoint. */
    lib_u16 direction_port;
    lib_u16 control_port;
    lib_u8 irq;
    lib_u8 dma_channel;
    /* Frozen board READY inputs, one bit per controller drive select.  They
     * are electrical wiring facts, never inferred from inserted media. */
    lib_u8 ready_mask;
    /* Frozen conversion into the Core virtual axis.  This is an L2 macro
     * ratio unless a selected board source qualifies it; Core uses it only to
     * convert the 8272A's own microsecond formulas into its elapsed axis. */
    lib_u32 clock_ticks_per_second;
    /* Optional board-owned FDC diagnostic endpoint. It is not an 8272A
     * register: a selected board may expose a read-only capability code. */
    lib_u16 diagnostic_port;
    lib_u8 diagnostic_read_value;
    /* The ordinary controller reset rate remains 250 kb/s.  A board whose
     * reset wiring selects another CCR value must opt in explicitly. */
    lib_bool initial_ccr_configured;
    lib_u8 initial_ccr;
    /* Some integrated controllers expose the board-owned DOR latch on reads.
     * False retains the legacy write-only endpoint. */
    lib_bool dor_readable;
    ibmpc_hardware_chips_fdc8272_model model;
} ibmpc_hardware_board_base_fdc_config;

/* Flat-media recording is a drive/board contract, not an 8272A identity rule.
 * The borrowed immutable context outlives the controller. A synchronous sample
 * must not re-enter it. False means no readable/formattable track at this
 * rate/position; only the controller chooses command status and completion. */
typedef lib_bool (*ibmpc_hardware_board_base_fdc_channel_sample)(const void *context,
    lib_u8 drive, const ibmpc_hardware_board_base_media_geometry *geometry,
    lib_u16 physical_cylinder, lib_u32 rate_bps, lib_bool mfm,
    lib_u16 *out_cylinder);

typedef struct ibmpc_hardware_board_base_fdc_channel_provider {
    ibmpc_hardware_board_base_fdc_channel_sample sample;
    const void *context;
} ibmpc_hardware_board_base_fdc_channel_provider;

typedef struct ibmpc_hardware_board_base_fdc_drive_bindings {
    ibmpc_hardware_board_base_media_id media_id[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    /* Physical units are not inferred from inserted media.  The 8272A status
     * input can observe an installed but empty drive. */
    lib_u8 installed_mask;
    /* ST3 TS is a physical drive property, not a property of removable media. */
    lib_u8 double_sided_mask;
    /* A profile may declare the mechanical cylinder count independently of
     * a mounted medium.  Zero retains the controller's unbounded fallback. */
    lib_u16 cylinder_count[IBMPC_HARDWARE_BOARD_BASE_FDC_DRIVE_COUNT];
    /* Board wiring may invert a drive's raw Track 0 input before it reaches
     * the controller.  Unset preserves the 8272A's ordinary active-high ST3
     * representation. */
    lib_u8 track_zero_active_low_mask;
    ibmpc_hardware_board_base_fdc_channel_provider channel;
} ibmpc_hardware_board_base_fdc_drive_bindings;

#endif
