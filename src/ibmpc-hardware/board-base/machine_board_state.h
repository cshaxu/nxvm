#ifndef IBMPC_HARDWARE_BOARD_BASE_STATE_H
#define IBMPC_HARDWARE_BOARD_BASE_STATE_H

#include "x86-core-base/machine/clock_interface.h"
#include "ibmpc-hardware/board-base/plan_topology_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "ibmpc-hardware/board-base/pit_bus_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"
#include "ibmpc-hardware/board-base/fdc_interface.h"
#include "ibmpc-hardware/board-base/hdc_interface.h"
#include "ibmpc-hardware/board-at/kbc_interface.h"
#include "ibmpc-hardware/board-at/parity_interface.h"
#include "ibmpc-hardware/board-base/vadp_interface.h"

typedef struct ibmpc_hardware_board_base_fdc_topology {
    const ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_fdc_drive_bindings drives;
    ibmpc_hardware_board_base_dma_request_binding dma_request;
    ibmpc_hardware_board_base_fdc_config config;
    ibmpc_hardware_board_base_fdc_terminal_observation_provider observation_provider;
} ibmpc_hardware_board_base_fdc_topology;

typedef struct ibmpc_hardware_board_base_hdc_topology {
    const ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_media_id media_id;
    ibmpc_hardware_board_base_media_id slave_media_id;
    ibmpc_hardware_board_base_hdc_config config;
} ibmpc_hardware_board_base_hdc_topology;

struct ibmpc_hardware_board_base_plan {
    ibmpc_hardware_board_base_config configuration;
    ibmpc_hardware_board_base_plan_topology topology;
    ibmpc_hardware_board_base_timing_declaration declarations[
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT];
    lib_size declaration_count;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing;
    ibmpc_hardware_board_base_profile_factory profile_factory;
    void *profile_factory_context;
    const ibmpc_hardware_board_base_media_registry *media_registry;
    ibmpc_hardware_board_base_display_provider_slot *display_provider;
    ibmpc_hardware_board_base_fdc_terminal_observation_provider fdc_observation_provider;
};

typedef struct ibmpc_hardware_board_base_absent_memory {
    ibmpc_hardware_board_base_absent_memory_config config;
    lib_bool configured;
} ibmpc_hardware_board_base_absent_memory;

/* One board-owned lifetime. Fields move here by their actual owner; Core
 * retains only the opaque attachment pointer and bounded callbacks. */
struct ibmpc_hardware_chips_xtkeyboard_device;
struct ibmpc_hardware_board_xt_ppi_keyboard;

struct ibmpc_hardware_board_base_keyboard_binding {
    lib_bool (*valid)(const void *);
    lib_status (*create)(ibmpc_hardware_board_base_state *, const ibmpc_hardware_board_base_config *);
    lib_status (*wire)(ibmpc_hardware_board_base_state *, const ibmpc_hardware_board_base_config *);
    void (*reset)(ibmpc_hardware_board_base_state *);
    void (*destroy)(ibmpc_hardware_board_base_state *);
    lib_status (*receive)(struct ibmpc_hardware_chips_xtkeyboard_device *, const lib_u8 *, lib_size);
    void (*advance)(struct ibmpc_hardware_chips_xtkeyboard_device *, lib_u64);
    lib_status (*deadline)(const struct ibmpc_hardware_chips_xtkeyboard_device *, lib_u64 *);
    void (*refresh_nmi)(struct ibmpc_hardware_board_xt_ppi_keyboard *);
};

struct ibmpc_hardware_board_base_state {
    /* Execution is Core-owned; this handle is borrowed until finalization. */
    x86_core_base_machine_context *core;
    ibmpc_hardware_board_base_timing_declaration timing_declarations[
        IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_COUNT];
    lib_bool timing_declarations_copied;
    ibmpc_hardware_board_base_pic_bus *shared_pic_master;
    ibmpc_hardware_board_base_pic_bus *shared_pic_slave;
    ibmpc_hardware_board_base_pic_irq_source *shared_pit_irq0_source;
    ibmpc_hardware_board_base_pic_irq_source *rtc_irq_source;
    ibmpc_hardware_chips_pit825x_device *shared_pit;
    ibmpc_hardware_chips_pit825x_device *auxiliary_pit;
    ibmpc_hardware_board_base_dma_bus *shared_dma;
    ibmpc_hardware_chips_rtc146818_device *shared_rtc;
    lib_u8 rtc_selected_register;
    ibmpc_hardware_board_base_fdc *fdc;
    ibmpc_hardware_board_base_hdc *hdc;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing;
    ibmpc_hardware_board_at_kbc *shared_kbc;
    ibmpc_hardware_board_base_pic_irq_source *keyboard_irq1_source;
    ibmpc_hardware_board_base_pic_irq_source *keyboard_irq12_source;
    const ibmpc_hardware_board_base_keyboard_binding *keyboard_binding;
    struct ibmpc_hardware_board_xt_ppi_keyboard *xt_ppi_keyboard;
    struct ibmpc_hardware_chips_xtkeyboard_device *xt_keyboard;
    ibmpc_hardware_board_at_parity *planar_parity;
    lib_bool requires_smm_window;
    ibmpc_hardware_board_base_profile_binding profile_binding;
    lib_u8 speaker_output;
    lib_u8 speaker_lines;
    ibmpc_hardware_board_base_absent_memory absent_memory[IBMPC_HARDWARE_BOARD_BASE_ABSENT_MEMORY_WINDOW_COUNT];
    ibmpc_hardware_board_base_vadp *shared_vadp;
    x86_core_base_machine_clock_domain dma_clock;
    lib_bool dma_clock_explicit;
    x86_core_base_machine_clock_domain pit_clock;
    x86_core_base_machine_clock_domain auxiliary_pit_clock;
    x86_core_base_machine_clock_domain rtc_clock;
    x86_core_base_machine_clock_domain vadp_clock;
    x86_core_base_machine_clock_domain kbc_clock;
    lib_bool kbc_input_port_configured;
    lib_u8 kbc_input_port;
    lib_bool kbc_reset_system_flag_configured;
    lib_u8 kbc_reset_system_flag;
    ibmpc_hardware_board_base_keyboard_topology keyboard_topology;
    ibmpc_hardware_board_base_display_topology display_topology;
    ibmpc_hardware_board_base_system_facade system_facade;
    lib_u32 reset_rom_alias;
    lib_u8 system_control;
    lib_bool keyboard_a20_enabled;
    lib_bool display_configured;
    ibmpc_hardware_board_base_dma_wiring dma_wiring;
    ibmpc_hardware_board_base_dma_request_binding fdc_dma_request;
    ibmpc_hardware_board_base_dma_request_binding hdc_dma_request;
    ibmpc_hardware_board_base_dma_request_binding refresh_dma_request;
    lib_bool refresh_hold_pending;
    lib_u8 refresh_row;
    lib_bool dma_configured;
    ibmpc_hardware_board_base_rtc_cmos_config rtc_cmos_config;
    lib_bool rtc_cmos_configured;
    ibmpc_hardware_board_base_fdc_topology fdc_topology;
    lib_bool fdc_configured;
    ibmpc_hardware_board_base_hdc_topology hdc_topology;
    lib_bool hdc_configured;
    /* Guest-time projections of the primary and auxiliary PIT deadlines. */
    lib_u64 pit_projected_due[2];
    lib_u64 pit_advanced_through_tick;
};

lib_status ibmpc_hardware_board_base_configure_fdc(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_fdc_topology *topology);
lib_status ibmpc_hardware_board_base_configure_hdc(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_hdc_topology *topology);
void ibmpc_hardware_board_base_reset_devices(void *owner);
/* Board owns projection/preflight; no candidate exists before it succeeds. */
lib_status ibmpc_hardware_board_base_prepare_executor(
    const ibmpc_hardware_board_base_config *config, x86_core_base_machine_executor_config *out_executor);
lib_i32 ibmpc_hardware_board_base_clock_plan_is_valid(const ibmpc_hardware_board_base_clock_plan *plan);
lib_i32 ibmpc_hardware_board_base_config_is_valid(const ibmpc_hardware_board_base_config *config);
lib_status ibmpc_hardware_board_base_attach_machine(x86_core_base_machine_context *machine,
    const ibmpc_hardware_board_base_config *config, ibmpc_hardware_board_base_state **out_board);
void ibmpc_hardware_board_base_finalize_devices(void *owner);
lib_bool ibmpc_hardware_board_base_shutdown_resets(void *owner);
lib_status ibmpc_hardware_board_base_initialize_clocks(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_clock_plan *plan);
void ibmpc_hardware_board_base_reset_clocks(void *owner);
void ibmpc_hardware_board_base_deadline_observe(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation);
lib_bool ibmpc_hardware_board_base_refresh_request(void *owner, lib_u8 *out_address);
void ibmpc_hardware_board_base_refresh_complete(void *owner);
lib_bool ibmpc_hardware_board_base_cpu_hold_asserted(void *owner);
lib_u64 ibmpc_hardware_board_base_dma_ticks(void *owner, lib_u64 source_ticks);
lib_bool ibmpc_hardware_board_base_dma_request(void *owner);
void ibmpc_hardware_board_base_dma_advance(void *owner, lib_u64 dma_ticks);
void ibmpc_hardware_board_base_before_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick);
lib_bool ibmpc_hardware_board_base_pic_pending(void *owner);
lib_u8 ibmpc_hardware_board_base_pic_acknowledge(void *owner);
void ibmpc_hardware_board_base_after_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick);
lib_status ibmpc_hardware_board_base_register_system_control_port(ibmpc_hardware_board_base_state *board);
void ibmpc_hardware_board_base_after_pit_reset(ibmpc_hardware_board_base_state *board);
void ibmpc_hardware_board_base_refresh_nmi(void *owner);
void ibmpc_hardware_board_base_speaker_timer_output(void *owner, lib_u8 asserted);
void ibmpc_hardware_board_base_speaker_set_gate(ibmpc_hardware_board_base_state *board, lib_u8 value);
lib_status ibmpc_hardware_board_base_plan_validate(const ibmpc_hardware_board_base_plan *plan);
lib_status ibmpc_hardware_board_base_plan_apply_topology(x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_plan *plan);

#endif
