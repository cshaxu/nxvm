#ifndef IBMPC_MACHINE_RUNTIME_CONSTRUCTION_INTERFACE_H
#define IBMPC_MACHINE_RUNTIME_CONSTRUCTION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "lib/storage/medium_interface.h"
#include "kvm/types/event_interface.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"
#include "x86-core-base/machine/firmware_interface.h"

#define IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT 2u
#define IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT 2u
#define IBMPC_MACHINE_RUNTIME_CMOS_SEED_BYTES 64u
#define IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES 128u
#define IBMPC_MACHINE_RUNTIME_RTC_SEED_BYTES 14u

typedef enum ibmpc_machine_runtime_profile_event {
    IBMPC_MACHINE_RUNTIME_PROFILE_RESET_COMPLETED,
    IBMPC_MACHINE_RUNTIME_PROFILE_BOARD_DETACHED
} ibmpc_machine_runtime_profile_event;

/* Frozen integration operations, not per-field configuration callbacks.
 * configure runs once before Core publication. after_firmware runs once after
 * immutable firmware mapping but before execution providers freeze. notify
 * runs only after a successful full reset or after Core teardown. release
 * runs last, after Core routes, registries and media have ceased using the
 * context. */
typedef struct ibmpc_machine_runtime_profile_binding {
    void *context;
    lib_status (*configure)(void *context, ibmpc_hardware_board_base_plan *plan);
    lib_status (*after_firmware)(void *context, x86_core_base_machine_context *core);
    /* Runs on the owning worker before a cold reset. */
    lib_status (*before_reset)(void *context, ibmpc_hardware_board_base_state *board);
    void (*notify)(void *context, ibmpc_machine_runtime_profile_event event);
    void (*release)(void *context);
    /* Optional physical input wiring, on the owning executor after publication.
     * True consumes the borrowed event; false retains normal delivery.
     * It must report physical-operation failures through the existing Core
     * fault path, not retain the event or create another input queue. */
    lib_bool (*handle_input)(void *context, const kvm_types_input_event *event);
    /* Optional output on the existing executor. Pump returns LIMIT_EXCEEDED
     * only when a supplied wait can make space; wait may return INVALID_STATE
     * when interrupted. Other failures end the run. Active is serialized with
     * the executor; interrupt may run concurrently and must wake wait without
     * advancing guest time. The profile owns output and its lifetime. */
    lib_status (*output_pump)(void *context);
    lib_status (*output_wait)(void *context);
    lib_status (*output_active)(void *context, lib_bool enabled);
    void (*output_interrupt)(void *context);
    /* Optional per-quantum guest-time bound for a finite output buffer. */
    lib_u64 output_tick_budget;
} ibmpc_machine_runtime_profile_binding;

/* Prepared values are copied into the sole Machine owner. Firmware/context
 * pointers refer to the transferred Profile lifetime; there is no model ID.
 * CMOS supplies only configuration bytes beginning at 0Eh; Core owns live RTC
 * registers.  Classic boards accept 64 bytes, while an explicitly extended
 * board may accept the full 128-byte address space. */
typedef struct ibmpc_machine_runtime_construction {
    ibmpc_hardware_board_base_config core_config;
    ibmpc_hardware_board_base_controller_timing_rules timing_rules;
    ibmpc_hardware_board_base_plan_topology topology;
    ibmpc_hardware_board_base_floppy_kind floppy_kind;
    ibmpc_hardware_board_base_floppy_kind media_kind;
    lib_u8 floppy_slot_count;
    /* Physical fixed-disk units exposed by the selected board/HDC topology.
     * Config may name two slots, but it cannot create a slave unit that the
     * selected board does not wire. */
    lib_u8 fixed_disk_slot_count;
    lib_bool hdc_present;
    lib_bool memory_reconfigurable;
    lib_bool fixed_geometry;
    lib_u16 cylinders;
    lib_u8 heads;
    lib_u8 sectors;
    lib_u8 cmos_seed[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    lib_size cmos_seed_bytes;
    lib_bool cmos_seed_present;
    /* Optional RTC register image; distinct from configuration-only CMOS. */
    lib_u8 rtc_seed[IBMPC_MACHINE_RUNTIME_RTC_SEED_BYTES];
    lib_bool rtc_seed_present;
    ibmpc_hardware_chips_video_text_glyph_config text_glyphs;
    /* A non-VADP board supplies its one display snapshot source here.  The
     * Machine binds and freezes it in the existing board display slot. */
    ibmpc_hardware_board_base_display_snapshot_provider display_snapshot_provider;
    void *display_snapshot_context;
    const x86_core_base_machine_firmware_provider *firmware_provider;
    void *firmware_context;
    ibmpc_machine_runtime_profile_binding profile;
    /* Retain the reviewed source identity separately from execution. */
    x86_core_base_cpu_profile configured_cpu;
    x86_core_base_fpu_profile configured_fpu;
} ibmpc_machine_runtime_construction;

/* Resolve a reviewed host execution request before transferring ownership. */
lib_status ibmpc_machine_runtime_require_service(ibmpc_machine_runtime_construction *construction,
    lib_u32 service_rate, lib_u32 required_capabilities, lib_bool strict_data_reload,
    lib_u32 service_poll_ticks);

#endif
