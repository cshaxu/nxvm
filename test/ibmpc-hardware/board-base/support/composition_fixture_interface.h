#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_COMPOSITION_FIXTURE_INTERFACE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_COMPOSITION_FIXTURE_INTERFACE_H
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/hdc_config_interface.h"
#include "ibmpc-hardware/board-base/fdc_config_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"

typedef struct ibmpc_hardware_test_board_base_support_composition_observation {
    ibmpc_hardware_board_base_fdc_config fdc;
    ibmpc_hardware_board_base_hdc_config hdc;
    lib_u8 rtc_irq;
    ibmpc_hardware_board_base_rtc_timing_provenance rtc_provenance;
    lib_u16 drive_cylinders;
    lib_bool dma_configured;
    ibmpc_hardware_board_base_dma_wiring dma_wiring;
    x86_core_base_machine_clock_ratio dma_clock;
    x86_core_base_machine_clock_ratio pit_clock;
    x86_core_base_machine_clock_ratio auxiliary_pit_clock;
    x86_core_base_machine_clock_ratio rtc_clock;
    x86_core_base_machine_clock_ratio vadp_clock;
    lib_u32 rtc_ticks_per_second;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing;
    ibmpc_hardware_board_base_fdc_drive_bindings drives;
    lib_bool auxiliary_pit_configured;
    lib_bool fdc_configured;
    lib_bool hdc_configured;
    lib_bool rtc_cmos_configured;
} ibmpc_hardware_test_board_base_support_composition_observation;

typedef struct ibmpc_hardware_test_board_base_support_plan_observation {
    lib_size memory_bytes;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    x86_core_base_machine_retirement_time_contract retirement_time_contract;
    x86_core_base_machine_l1_compatibility_policy l1_compatibility_policy;
    lib_u8 cpu_80386_cr_mov_ignores_mod;
    lib_u32 kbc_typematic_initial_ticks;
    lib_u32 kbc_typematic_repeat_ticks;
    lib_u32 kbc_command_response_ticks;
    x86_core_base_machine_time_axis_kind time_axis_kind;
    ibmpc_hardware_board_base_controller_timing_rules controller_timing;
} ibmpc_hardware_test_board_base_support_plan_observation;

ibmpc_hardware_test_board_base_support_plan_observation ibmpc_hardware_test_board_base_support_capture_plan(const ibmpc_hardware_board_base_plan *plan);
lib_bool ibmpc_hardware_test_board_base_support_plan_timing_matches(const ibmpc_hardware_board_base_plan *plan,
    const ibmpc_hardware_board_base_config *expected,
    const ibmpc_hardware_board_base_controller_timing_rules *controller_timing);
lib_bool ibmpc_hardware_test_board_base_support_instances_are_distinct(const ibmpc_hardware_board_base_state *first,
    const ibmpc_hardware_board_base_state *second);

typedef enum ibmpc_hardware_test_board_base_support_pic_source {
    IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_PIT_IRQ0,
    IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_KEYBOARD_IRQ1,
    IBMPC_HARDWARE_TEST_BOARD_BASE_SUPPORT_KEYBOARD_IRQ12
} ibmpc_hardware_test_board_base_support_pic_source;

ibmpc_hardware_test_board_base_support_composition_observation ibmpc_hardware_test_board_base_support_capture_composition(
    const ibmpc_hardware_board_base_state *board);
lib_bool ibmpc_hardware_test_board_base_support_pic_source_matches(ibmpc_hardware_board_base_state *board,
    ibmpc_hardware_test_board_base_support_pic_source source, lib_u8 irq);
lib_bool ibmpc_hardware_test_board_base_support_kbc_command_matches(ibmpc_hardware_board_base_state *board,
    x86_core_base_machine_context *machine, lib_u8 command, lib_u8 mask, lib_u8 expected);
lib_i32 ibmpc_hardware_test_board_base_support_pic_unmask_delay_matches(ibmpc_hardware_board_base_state *board,
    lib_u64 expected_ticks);
lib_status ibmpc_hardware_test_board_base_support_dma_duplicate_bind(ibmpc_hardware_board_base_state *board, lib_u8 channel,
    const ibmpc_hardware_board_base_dma_channel_provider *provider, ibmpc_hardware_board_base_dma_request_binding *request);
lib_status ibmpc_hardware_test_board_base_support_dma_bind_channel(ibmpc_hardware_board_base_state *board, lib_u8 channel,
    const ibmpc_hardware_board_base_dma_channel_provider *provider, void *context,
    ibmpc_hardware_board_base_dma_request_binding *request);
lib_bool ibmpc_hardware_test_board_base_support_dma_has_pending_request(const ibmpc_hardware_board_base_state *board);
void ibmpc_hardware_test_board_base_support_dma_request_assert(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_dma_request_binding *request);
void ibmpc_hardware_test_board_base_support_pit_advance(ibmpc_hardware_board_base_state *board, lib_u64 ticks);
lib_i32 ibmpc_hardware_test_board_base_support_kbc_read_reply(ibmpc_hardware_board_base_state *board, x86_core_base_machine_context *machine);
lib_status ibmpc_hardware_test_board_base_support_kbc_submit_native_byte(ibmpc_hardware_board_base_state *board, lib_u8 byte);
lib_status ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(const ibmpc_hardware_board_base_state *board,
    lib_u64 *ticks);
void ibmpc_hardware_test_board_base_support_kbc_advance(ibmpc_hardware_board_base_state *board, lib_u64 ticks);
#endif
