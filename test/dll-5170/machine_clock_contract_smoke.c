#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "../ibmpc-hardware/board-base/support/composition_fixture_interface.h"
#include "../ibmpc-hardware/board-base/support/kbc_state_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "dll-5170/machine_config_interface.h"
#include "support/session_assets_interface.h"

static lib_i32 dll_5170_test_model_339_clock_contract_is_selected(void)
{
    const ibmpc_hardware_board_base_pc_at_descriptor *model_339 =
        dll_5170_model_339_descriptor_get();
    const ibmpc_machine_runtime_config config = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    x86_core_base_machine_time_observation time_observation;
    ibmpc_hardware_test_board_base_support_plan_observation plan;
    ibmpc_hardware_test_board_base_support_composition_observation board;
    lib_i32 failed = 0;

    if (model_339 == LIB_NULL ||
        dll_5170_test_support_ibm_5170_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        ibmpc_machine_runtime_destroy(session);
        return 1;
    }

    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    plan = ibmpc_machine_test_runtime_support_session_capture_plan(session);
    board = ibmpc_hardware_test_board_base_support_capture_composition(view.board);
    failed = model_339->clock_plan.dma.numerator != 1u ||
        model_339->clock_plan.dma.denominator != 2u ||
        model_339->transaction_contract.refresh_cycle_source_ticks != 8u ||
        model_339->clock_plan.pit.numerator != 596591u ||
        model_339->clock_plan.pit.denominator != 4000000u ||
        model_339->clock_plan.pit.reset_phase != 0u ||
        model_339->clock_plan.rtc.numerator != 64u ||
        model_339->clock_plan.rtc.denominator != 15625u ||
        model_339->clock_plan.rtc.reset_phase != 0u ||
        model_339->clock_plan.vadp.numerator != 315u ||
        model_339->clock_plan.vadp.denominator != 1408u ||
        model_339->clock_plan.vadp.reset_phase != 0u ||
        model_339->rtc_ticks_per_second != 32768u ||
        model_339->kbc_typematic_initial_ticks != 4000000u ||
        model_339->kbc_typematic_repeat_ticks != 800000u ||
        model_339->kbc_command_response_ticks != 800u ||
        model_339->kbc_command_response_status_polls != 0u;
    failed = failed || plan.memory_bytes != 512u * 1024u ||
        plan.time_axis_kind !=
            X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
        plan.controller_timing.dma_service !=
            IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES ||
        board.dma_clock.numerator != 1u ||
        board.dma_clock.denominator != 2u ||
        board.pit_clock.numerator != 596591u ||
        board.pit_clock.denominator != 4000000u ||
        board.pit_clock.reset_phase != 0u ||
        board.rtc_clock.numerator != 64u ||
        board.rtc_clock.denominator != 15625u ||
        board.rtc_clock.reset_phase != 0u ||
        board.vadp_clock.numerator != 315u ||
        board.vadp_clock.denominator != 1408u ||
        board.vadp_clock.reset_phase != 0u ||
        board.rtc_ticks_per_second != 32768u ||
        board.rtc_provenance !=
            IBMPC_HARDWARE_BOARD_BASE_RTC_TIMING_L3_SOURCE;
    failed = failed || board.controller_timing.dma_clock !=
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK ||
        board.controller_timing.dma_service !=
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES ||
        board.controller_timing.pit_clock !=
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK ||
        board.controller_timing.rtc_clock !=
        IBMPC_HARDWARE_BOARD_BASE_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    {
        ibmpc_hardware_board_base_timing_disposition disposition;

        failed = failed || ibmpc_hardware_board_base_get_timing_disposition(view.board,
            IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIC, &disposition) != LIB_STATUS_OK ||
            disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L2_FALLBACK;
        failed = failed || ibmpc_hardware_board_base_get_timing_disposition(view.board,
            IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_RTC_CMOS, &disposition) !=
            LIB_STATUS_OK || disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
        failed = failed || ibmpc_hardware_board_base_get_timing_disposition(view.board,
            IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_DMA, &disposition) != LIB_STATUS_OK ||
            disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
        failed = failed || ibmpc_hardware_board_base_get_timing_disposition(view.board,
            IBMPC_HARDWARE_BOARD_BASE_TIMING_CAPABILITY_CTRL_PIT, &disposition) != LIB_STATUS_OK ||
            disposition != IBMPC_HARDWARE_BOARD_BASE_TIMING_DISPOSITION_L3_REQUIRED;
    }
    failed = failed || plan.kbc_typematic_initial_ticks != 4000000u ||
        plan.kbc_typematic_repeat_ticks != 800000u ||
        plan.kbc_command_response_ticks != 800u;
    failed = failed || ibmpc_hardware_test_board_base_support_keyboard_repeat_cadence(view.board, 4000000u, 800000u);
    {
        lib_u64 ticks = 0u;
        lib_u32 value = 0u;
        /* Interrupt-driven identification must not require a status read. */
        failed = failed || x86_core_base_machine_bus_write(view.core,
            0x60u, 0xf2u) != LIB_STATUS_OK ||
            ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(view.board, &ticks) != LIB_STATUS_OK ||
            ticks != 800u;
        if (!failed) ibmpc_hardware_test_board_base_support_kbc_advance(view.board, ticks);
        failed = failed || x86_core_base_machine_bus_read(view.core,
            0x60u, &value) != LIB_STATUS_OK || value != 0xfau ||
            x86_core_base_machine_bus_read(view.core,
                0x60u, &value) != LIB_STATUS_OK || value != 0xabu ||
            x86_core_base_machine_bus_read(view.core,
                0x60u, &value) != LIB_STATUS_OK || value != 0x41u;
        /* Exercise the selected keyboard through its real serial/controller
         * path. Native set-2 A is translated to the guest set-1 byte 1Eh. */
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_submit_native_byte(view.board, 0x1cu) != LIB_STATUS_OK;
        failed = failed || x86_core_base_machine_bus_read(view.core, 0x60u, &value) !=
            LIB_STATUS_OK || value != 0x1eu;
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(view.board, &ticks) != LIB_STATUS_OK ||
            ticks != 4000000u;
        if (!failed) ibmpc_hardware_test_board_base_support_kbc_advance(view.board, 3999999u);
        failed = failed || x86_core_base_machine_bus_read(view.core, 0x64u, &value) !=
            LIB_STATUS_OK || (value & 0x01u) != 0u;
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(view.board, &ticks) != LIB_STATUS_OK ||
            ticks != 1u;
        if (!failed) ibmpc_hardware_test_board_base_support_kbc_advance(view.board, 1u);
        failed = failed || x86_core_base_machine_bus_read(view.core, 0x60u, &value) !=
            LIB_STATUS_OK || value != 0x1eu;
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_ticks_until_event(view.board, &ticks) != LIB_STATUS_OK ||
            ticks != 800000u;
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_submit_native_byte(view.board, 0xf0u) != LIB_STATUS_OK;
        failed = failed || ibmpc_hardware_test_board_base_support_kbc_submit_native_byte(view.board, 0x1cu) != LIB_STATUS_OK;
    }
    failed = failed || x86_core_base_machine_capture_time_observation(view.core,
        &time_observation) != LIB_STATUS_OK || !time_observation.pacing_time_available ||
        time_observation.pacing_ticks_per_second != 8000000u ||
        time_observation.physical_time_available ||
        time_observation.physical_ticks_per_second != 0u;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    return failed;
}

lib_i32 main(void)
{
    if (dll_5170_test_model_339_clock_contract_is_selected()) return 1;
    lib_c_printf("MODEL339-CLOCK-CONTRACT:OK\n");
    lib_c_printf("MODEL339-CGA-REFERENCE-CONTRACT:OK\n");
    lib_c_printf("MODEL339-TYPEMATIC:OK\n");
    lib_c_printf("KBC-F3-CADENCE:OK\n");
    lib_c_printf("CONTROLLER-PROFILE-SELECTION:OK\n");
    lib_c_printf("CONTROLLER-OWNER-CONSUMPTION:OK\n");
    lib_c_printf("CORE-DEADLINE-SELECTION:OK\n");
    lib_c_printf("IBM5170-ROOT-CUTOVER:OK\n");
    return 0;
}
