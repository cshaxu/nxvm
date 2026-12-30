#ifndef IBMPC_HARDWARE_BOARD_BASE_PROFILE_INTERFACE_H
#define IBMPC_HARDWARE_BOARD_BASE_PROFILE_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/chips/pit825x/pit825x_interface.h"
#include "ibmpc-hardware/board-at/kbc_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

/* Existing serialized board reset boundaries, in execution order. */
typedef enum ibmpc_hardware_board_base_reset_phase {
    IBMPC_HARDWARE_BOARD_BASE_RESET_BEFORE_DEVICES,
    IBMPC_HARDWARE_BOARD_BASE_RESET_PORT_LATCHES,
    IBMPC_HARDWARE_BOARD_BASE_RESET_AFTER_PIT,
    IBMPC_HARDWARE_BOARD_BASE_RESET_FINAL_REFRESH
} ibmpc_hardware_board_base_reset_phase;

/* One frozen board-specific attachment, never a device registry. Composition
 * transfers its lifetime only after successful construction. Core remains
 * the sole clock/route owner; callbacks neither run a worker nor advance time.
 * finalize runs before borrowed board devices are destroyed. */
typedef struct ibmpc_hardware_board_base_profile_binding {
    void *context;
    void (*reset)(void *context, ibmpc_hardware_board_base_reset_phase phase);
    void (*refresh_nmi)(void *context);
    lib_bool (*refresh_request)(void *context, lib_u8 *out_address);
    void (*refresh_complete)(void *context);
    /* An asserted profile hold withholds CPU retirement while the existing
     * scheduler continues clock and DMA ownership. */
    lib_bool (*cpu_hold_asserted)(void *context);
    ibmpc_hardware_board_at_kbc_command_extension kbc_command_extension;
    /* Optional next observable due tick on the existing Core time axis. */
    lib_bool (*next_deadline)(void *context, lib_u64 now, lib_u64 *out_tick);
    void (*finalize)(void *context);
    lib_bool owns_refresh_output;
    lib_bool shutdown_resets;
    /* Forward the existing physical CPU output; the profile owns its decode. */
    void (*system_management_active)(void *context, lib_bool active);
    /* Guest-time device work after current arbitration and before PIC refresh;
     * next_deadline supplies the next observable due tick on this same axis. */
    void (*advance)(void *context, lib_u64 source_ticks, lib_u64 due_tick);
    /* Optional pair for the Core's SMIADS space. The profile owns its
     * memory decode and must honor the observational flag. */
    lib_status (*read_smm_memory)(void *context, lib_u32 address, void *destination,
        lib_u8 bytes, lib_bool observe_only);
    lib_status (*write_smm_memory)(void *context, lib_u32 address, const void *source,
        lib_u8 bytes);
    /* Optional board-owned byte selected in place of an RTC data access.
     * Return null for the ordinary RTC. The borrow lasts only for this access. */
    lib_u8 *(*rtc_cmos_override)(void *context, lib_u8 index);
    /* Same lifetime and plain-memory restrictions as the Machine attachment. */
    lib_status (*smm_window)(void *context, lib_u32 base, lib_u8 **data, lib_size *bytes);
} ibmpc_hardware_board_base_profile_binding;

/* Scoped construction inputs, not a runtime board getter. Handles are
 * borrowed; a successfully bound Profile must release its routes and sinks
 * before the common board destroys these devices. */
typedef struct ibmpc_hardware_board_base_profile_services {
    x86_core_base_machine_context *core;
    ibmpc_hardware_chips_pit825x_device *pit;
    ibmpc_hardware_chips_pit825x_device *auxiliary_pit;
    void (*speaker)(void *context, lib_u8 lines);
    void *speaker_context;
    /* Borrowed PIC endpoints; IRQ sources remain owned by the board. */
    ibmpc_hardware_board_base_pic_bus *pic_master;
    ibmpc_hardware_board_base_pic_bus *pic_slave;
    ibmpc_hardware_board_base_dma_bus *dma;
    /* Update only Port A's fast A20 latch; the board combines it with KBC A20. */
    lib_status (*set_fast_a20)(void *context, lib_bool enabled);
    void *fast_a20_context;
} ibmpc_hardware_board_base_profile_services;

/* On failure leave out_binding empty and release the unpublished candidate.
 * The context is used only for construction, never retained by the board. */
typedef lib_status (*ibmpc_hardware_board_base_profile_factory)(
    const ibmpc_hardware_board_base_profile_services *services, void *context,
    ibmpc_hardware_board_base_profile_binding *out_binding);

#endif
