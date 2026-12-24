#ifndef X86_NXVM_MACHINE_CONSTRUCTION_INTERFACE_H
#define X86_NXVM_MACHINE_CONSTRUCTION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "lib/storage/medium_interface.h"
#include "kvm/types/event_interface.h"
#include "x86-nxvm/board-base/plan_topology_interface.h"
#include "x86-nxvm/board-base/floppy_interface.h"
#include "x86-core-base/machine/firmware_interface.h"

#define X86_NXVM_MACHINE_FLOPPY_SLOT_COUNT 2u
#define X86_NXVM_MACHINE_FIXED_DISK_SLOT_COUNT 2u
#define X86_NXVM_MACHINE_CMOS_SEED_BYTES 64u
#define X86_NXVM_MACHINE_EXTENDED_CMOS_SEED_BYTES 128u
#define X86_NXVM_MACHINE_RTC_SEED_BYTES 14u

typedef enum x86_nxvm_machine_profile_event {
    X86_NXVM_MACHINE_PROFILE_RESET_COMPLETED,
    X86_NXVM_MACHINE_PROFILE_BOARD_DETACHED
} x86_nxvm_machine_profile_event;

/* Frozen integration operations, not per-field configuration callbacks.
 * configure runs once before Core publication. after_firmware runs once after
 * immutable firmware mapping but before execution providers freeze. notify
 * runs only after a successful full reset or after Core teardown. release
 * runs last, after Core routes, registries and media have ceased using the
 * context. */
typedef struct x86_nxvm_machine_profile_binding {
    void *context;
    lib_status (*configure)(void *context, x86_nxvm_board_plan *plan);
    lib_status (*after_firmware)(void *context, x86_core_machine *core);
    /* Runs on the owning worker before a cold reset. */
    lib_status (*before_reset)(void *context, x86_nxvm_board_state *board);
    void (*notify)(void *context, x86_nxvm_machine_profile_event event);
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
} x86_nxvm_machine_profile_binding;

/* Prepared values are copied into the sole Machine owner. Firmware/context
 * pointers refer to the transferred Profile lifetime; there is no model ID.
 * CMOS supplies only configuration bytes beginning at 0Eh; Core owns live RTC
 * registers.  Classic boards accept 64 bytes, while an explicitly extended
 * board may accept the full 128-byte address space. */
typedef struct x86_nxvm_machine_construction {
    x86_nxvm_board_config core_config;
    x86_nxvm_board_controller_timing_rules timing_rules;
    x86_nxvm_board_plan_topology topology;
    x86_nxvm_board_floppy_kind floppy_kind;
    x86_nxvm_board_floppy_kind media_kind;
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
    lib_u8 cmos_seed[X86_NXVM_MACHINE_EXTENDED_CMOS_SEED_BYTES];
    lib_size cmos_seed_bytes;
    lib_bool cmos_seed_present;
    /* Optional RTC register image; distinct from configuration-only CMOS. */
    lib_u8 rtc_seed[X86_NXVM_MACHINE_RTC_SEED_BYTES];
    lib_bool rtc_seed_present;
    x86_video_text_glyph_config text_glyphs;
    /* A non-VADP board supplies its one display snapshot source here.  The
     * Machine binds and freezes it in the existing board display slot. */
    x86_nxvm_board_display_snapshot_provider display_snapshot_provider;
    void *display_snapshot_context;
    const x86_core_machine_firmware_provider *firmware_provider;
    void *firmware_context;
    x86_nxvm_machine_profile_binding profile;
    /* Retain the reviewed source identity separately from execution. */
    x86_core_cpu_profile configured_cpu;
    x86_fpu_profile configured_fpu;
} x86_nxvm_machine_construction;

/* Resolve a reviewed host execution request before transferring ownership. */
lib_status x86_nxvm_machine_require_service(x86_nxvm_machine_construction *construction,
    lib_u32 service_rate, lib_u32 required_capabilities, lib_bool strict_data_reload,
    lib_u32 service_poll_ticks);

#endif
