#ifndef NXVM_BOARD_STATE_H
#define NXVM_BOARD_STATE_H

#include "x86-core-base/machine/clock_interface.h"
#include "nxvm-hardware/board-base/plan_topology_interface.h"
#include "nxvm-hardware/board-base/pic_bus_interface.h"
#include "nxvm-hardware/board-base/pit_bus_interface.h"
#include "nxvm-hardware/board-base/dma_bus_interface.h"

#include "nxvm-hardware/chips/rtc146818/rtc146818_interface.h"
#include "nxvm-hardware/board-base/fdc_interface.h"
#include "nxvm-hardware/board-base/hdc_interface.h"
#include "nxvm-hardware/board-at/kbc_interface.h"
#include "nxvm-hardware/board-at/parity_interface.h"
#include "nxvm-hardware/board-base/vadp_interface.h"

typedef struct nxvm_board_fdc_topology {
    const nxvm_board_media_registry *media_registry;
    nxvm_board_fdc_drive_bindings drives;
    nxvm_board_dma_request_binding dma_request;
    nxvm_board_fdc_config config;
    nxvm_board_fdc_terminal_observation_provider observation_provider;
} nxvm_board_fdc_topology;

typedef struct nxvm_board_hdc_topology {
    const nxvm_board_media_registry *media_registry;
    nxvm_board_media_id media_id;
    nxvm_board_media_id slave_media_id;
    nxvm_board_hdc_config config;
} nxvm_board_hdc_topology;

struct nxvm_board_plan {
    nxvm_board_config configuration;
    nxvm_board_plan_topology topology;
    nxvm_board_timing_declaration declarations[
        NXVM_BOARD_TIMING_CAPABILITY_COUNT];
    lib_size declaration_count;
    nxvm_board_controller_timing_rules controller_timing;
    nxvm_board_profile_factory profile_factory;
    void *profile_factory_context;
    const nxvm_board_media_registry *media_registry;
    nxvm_board_display_provider_slot *display_provider;
    nxvm_board_fdc_terminal_observation_provider fdc_observation_provider;
};

typedef struct nxvm_board_absent_memory {
    nxvm_board_absent_memory_config config;
    lib_bool configured;
} nxvm_board_absent_memory;

/* One board-owned lifetime. Fields move here by their actual owner; Core
 * retains only the opaque attachment pointer and bounded callbacks. */
struct x86_xt_keyboard;
struct nxvm_board_xt_ppi_keyboard;

struct nxvm_board_keyboard_binding {
    lib_bool (*valid)(const void *);
    lib_status (*create)(nxvm_board_state *, const nxvm_board_config *);
    lib_status (*wire)(nxvm_board_state *, const nxvm_board_config *);
    void (*reset)(nxvm_board_state *);
    void (*destroy)(nxvm_board_state *);
    lib_status (*receive)(struct x86_xt_keyboard *, const lib_u8 *, lib_size);
    void (*advance)(struct x86_xt_keyboard *, lib_u64);
    lib_status (*deadline)(const struct x86_xt_keyboard *, lib_u64 *);
    void (*refresh_nmi)(struct nxvm_board_xt_ppi_keyboard *);
};

struct nxvm_board_state {
    /* Execution is Core-owned; this handle is borrowed until finalization. */
    x86_core_machine *core;
    nxvm_board_timing_declaration timing_declarations[
        NXVM_BOARD_TIMING_CAPABILITY_COUNT];
    lib_bool timing_declarations_copied;
    nxvm_board_pic_bus *shared_pic_master;
    nxvm_board_pic_bus *shared_pic_slave;
    nxvm_board_pic_irq_source *shared_pit_irq0_source;
    nxvm_board_pic_irq_source *rtc_irq_source;
    x86_pit *shared_pit;
    x86_pit *auxiliary_pit;
    nxvm_board_dma_bus *shared_dma;
    x86_rtc *shared_rtc;
    lib_u8 rtc_selected_register;
    nxvm_board_fdc *fdc;
    nxvm_board_hdc *hdc;
    nxvm_board_controller_timing_rules controller_timing;
    t_kbc *shared_kbc;
    nxvm_board_pic_irq_source *keyboard_irq1_source;
    nxvm_board_pic_irq_source *keyboard_irq12_source;
    const nxvm_board_keyboard_binding *keyboard_binding;
    struct nxvm_board_xt_ppi_keyboard *xt_ppi_keyboard;
    struct x86_xt_keyboard *xt_keyboard;
    nxvm_board_at_parity *planar_parity;
    lib_bool requires_smm_window;
    nxvm_board_profile_binding profile_binding;
    lib_u8 speaker_output;
    lib_u8 speaker_lines;
    nxvm_board_absent_memory absent_memory[NXVM_BOARD_ABSENT_MEMORY_WINDOW_COUNT];
    t_vadp *shared_vadp;
    x86_core_machine_clock_domain dma_clock;
    lib_bool dma_clock_explicit;
    x86_core_machine_clock_domain pit_clock;
    x86_core_machine_clock_domain auxiliary_pit_clock;
    x86_core_machine_clock_domain rtc_clock;
    x86_core_machine_clock_domain vadp_clock;
    x86_core_machine_clock_domain kbc_clock;
    lib_bool kbc_input_port_configured;
    lib_u8 kbc_input_port;
    lib_bool kbc_reset_system_flag_configured;
    lib_u8 kbc_reset_system_flag;
    nxvm_board_keyboard_topology keyboard_topology;
    nxvm_board_display_topology display_topology;
    nxvm_board_system_facade system_facade;
    lib_u32 reset_rom_alias;
    lib_u8 system_control;
    lib_bool keyboard_a20_enabled;
    nxvm_board_display_port_topology display_ports;
    lib_bool display_configured;
    nxvm_board_dma_wiring dma_wiring;
    nxvm_board_dma_request_binding fdc_dma_request;
    nxvm_board_dma_request_binding hdc_dma_request;
    nxvm_board_dma_request_binding refresh_dma_request;
    lib_bool refresh_hold_pending;
    lib_u8 refresh_row;
    lib_bool dma_configured;
    nxvm_board_rtc_cmos_config rtc_cmos_config;
    lib_bool rtc_cmos_configured;
    nxvm_board_fdc_topology fdc_topology;
    lib_bool fdc_configured;
    nxvm_board_hdc_topology hdc_topology;
    lib_bool hdc_configured;
    /* Guest-time projections of the primary and auxiliary PIT deadlines. */
    lib_u64 pit_projected_due[2];
    lib_u64 pit_advanced_through_tick;
};

lib_status nxvm_board_configure_fdc(nxvm_board_state *board,
    const nxvm_board_fdc_topology *topology);
lib_status nxvm_board_configure_hdc(nxvm_board_state *board,
    const nxvm_board_hdc_topology *topology);
void nxvm_board_reset_devices(void *owner);
/* Board owns projection/preflight; no candidate exists before it succeeds. */
lib_status nxvm_board_prepare_executor(
    const nxvm_board_config *config, x86_core_machine_executor_config *out_executor);
lib_i32 nxvm_board_clock_plan_is_valid(const nxvm_board_clock_plan *plan);
lib_i32 nxvm_board_config_is_valid(const nxvm_board_config *config);
lib_status nxvm_board_attach_machine(x86_core_machine *machine,
    const nxvm_board_config *config, nxvm_board_state **out_board);
void nxvm_board_finalize_devices(void *owner);
lib_bool nxvm_board_shutdown_resets(void *owner);
lib_status nxvm_board_initialize_clocks(nxvm_board_state *board,
    const nxvm_board_clock_plan *plan);
void nxvm_board_reset_clocks(void *owner);
void nxvm_board_deadline_observe(void *owner, lib_u64 now,
    x86_core_machine_attachment_deadline_observation *out_observation);
lib_bool nxvm_board_refresh_request(void *owner, lib_u8 *out_address);
void nxvm_board_refresh_complete(void *owner);
lib_bool nxvm_board_cpu_hold_asserted(void *owner);
lib_u64 nxvm_board_dma_ticks(void *owner, lib_u64 source_ticks);
lib_bool nxvm_board_dma_request(void *owner);
void nxvm_board_dma_advance(void *owner, lib_u64 dma_ticks);
void nxvm_board_before_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick);
lib_bool nxvm_board_pic_pending(void *owner);
lib_u8 nxvm_board_pic_acknowledge(void *owner);
void nxvm_board_after_internal_advance(void *owner,
    lib_u64 source_ticks, lib_u64 due_tick);
lib_status nxvm_board_register_system_control_port(nxvm_board_state *board);
void nxvm_board_after_pit_reset(nxvm_board_state *board);
void nxvm_board_refresh_nmi(void *owner);
void nxvm_board_speaker_timer_output(void *owner, lib_u8 asserted);
void nxvm_board_speaker_set_gate(nxvm_board_state *board, lib_u8 value);
lib_status nxvm_board_plan_validate(const nxvm_board_plan *plan);
lib_status nxvm_board_plan_apply_topology(x86_core_machine *machine,
    nxvm_board_state *board,
    const nxvm_board_plan *plan);

#endif
