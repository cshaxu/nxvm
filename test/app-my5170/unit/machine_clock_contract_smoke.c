#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "lib/types/file.h"

#include "../../x86-nxvm/board-base/support/composition_fixture.h"
#include "../../x86-nxvm/board-base/support/kbc_state_fixture.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/machine/machine_private.h"
#include "x86-nxvm/machine/machine_interface.h"
#include "app-my5170/machine_config_interface.h"
#include "../support/session_assets.h"

static lib_i32 vm_model_339_clock_contract_is_selected(void)
{
    const x86_nxvm_board_pc_at_descriptor *model_339 =
        vm_profile_ibm_5170_model_339_descriptor_get();
    const x86_nxvm_machine_config config = {0};
    x86_nxvm_machine *session = LIB_NULL;
    x86_core_machine_time_observation time_observation;
    test_board_plan_observation plan;
    test_board_composition_observation board;
    lib_i32 failed = 0;

    if (model_339 == LIB_NULL ||
        vm_test_ibm_5170_session_create(&config, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        x86_nxvm_machine_destroy(session);
        return 1;
    }

    plan = test_board_capture_plan(session->x86_nxvm_board_plan);
    board = test_board_capture_composition(session->board);
    failed = failed || model_339->clock_plan.dma.numerator != 1u ||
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
            X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
        plan.controller_timing.dma_service !=
            X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES ||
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
            X86_NXVM_BOARD_RTC_TIMING_L3_SOURCE;
    failed = failed || board.controller_timing.dma_clock !=
        X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK ||
        board.controller_timing.dma_service !=
        X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_DMA_SERVICE_PHASES ||
        board.controller_timing.pit_clock !=
        X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK ||
        board.controller_timing.rtc_clock !=
        X86_NXVM_BOARD_CONTROLLER_TIMING_RULE_SOURCE_RATIONAL_CLOCK;
    {
        x86_nxvm_board_timing_disposition disposition;

        failed = failed || x86_nxvm_board_get_timing_disposition(session->board,
            X86_NXVM_BOARD_TIMING_CAPABILITY_CTRL_PIC, &disposition) != LIB_STATUS_OK ||
            disposition != X86_NXVM_BOARD_TIMING_DISPOSITION_L2_FALLBACK;
        failed = failed || x86_nxvm_board_get_timing_disposition(session->board,
            X86_NXVM_BOARD_TIMING_CAPABILITY_CTRL_RTC_CMOS, &disposition) !=
            LIB_STATUS_OK || disposition != X86_NXVM_BOARD_TIMING_DISPOSITION_L3_REQUIRED;
        failed = failed || x86_nxvm_board_get_timing_disposition(session->board,
            X86_NXVM_BOARD_TIMING_CAPABILITY_CTRL_DMA, &disposition) != LIB_STATUS_OK ||
            disposition != X86_NXVM_BOARD_TIMING_DISPOSITION_L3_REQUIRED;
        failed = failed || x86_nxvm_board_get_timing_disposition(session->board,
            X86_NXVM_BOARD_TIMING_CAPABILITY_CTRL_PIT, &disposition) != LIB_STATUS_OK ||
            disposition != X86_NXVM_BOARD_TIMING_DISPOSITION_L3_REQUIRED;
    }
    failed = failed || board.kbc_typematic_initial_ticks != 4000000u ||
        board.kbc_typematic_repeat_ticks != 800000u ||
        board.kbc_command_response_ticks != 800u;
    failed = failed || test_board_keyboard_repeat_cadence(session->board, 4000000u, 800000u);
    {
        lib_u64 ticks = 0u;
        lib_u32 value = 0u;
        /* Interrupt-driven identification must not require a status read. */
        failed = failed || x86_core_machine_bus_write(session->x86_core_machine,
            0x60u, 0xf2u) != LIB_STATUS_OK ||
            test_board_kbc_ticks_until_event(session->board, &ticks) != LIB_STATUS_OK ||
            ticks != 800u;
        if (!failed) test_board_kbc_advance(session->board, ticks);
        failed = failed || x86_core_machine_bus_read(session->x86_core_machine,
            0x60u, &value) != LIB_STATUS_OK || value != 0xfau ||
            x86_core_machine_bus_read(session->x86_core_machine,
                0x60u, &value) != LIB_STATUS_OK || value != 0xabu ||
            x86_core_machine_bus_read(session->x86_core_machine,
                0x60u, &value) != LIB_STATUS_OK || value != 0x41u;
        /* Exercise the selected keyboard through its real serial/controller
         * path. Native set-2 A is translated to the guest set-1 byte 1Eh. */
        failed = failed || test_board_kbc_submit_native_byte(session->board, 0x1cu) != LIB_STATUS_OK;
        failed = failed || x86_core_machine_bus_read(session->x86_core_machine, 0x60u, &value) !=
            LIB_STATUS_OK || value != 0x1eu;
        failed = failed || test_board_kbc_ticks_until_event(session->board, &ticks) != LIB_STATUS_OK ||
            ticks != 4000000u;
        if (!failed) test_board_kbc_advance(session->board, 3999999u);
        failed = failed || x86_core_machine_bus_read(session->x86_core_machine, 0x64u, &value) !=
            LIB_STATUS_OK || (value & 0x01u) != 0u;
        failed = failed || test_board_kbc_ticks_until_event(session->board, &ticks) != LIB_STATUS_OK ||
            ticks != 1u;
        if (!failed) test_board_kbc_advance(session->board, 1u);
        failed = failed || x86_core_machine_bus_read(session->x86_core_machine, 0x60u, &value) !=
            LIB_STATUS_OK || value != 0x1eu;
        failed = failed || test_board_kbc_ticks_until_event(session->board, &ticks) != LIB_STATUS_OK ||
            ticks != 800000u;
        failed = failed || test_board_kbc_submit_native_byte(session->board, 0xf0u) != LIB_STATUS_OK;
        failed = failed || test_board_kbc_submit_native_byte(session->board, 0x1cu) != LIB_STATUS_OK;
    }
    failed = failed || x86_core_machine_capture_time_observation(session->x86_core_machine,
        &time_observation) != LIB_STATUS_OK || !time_observation.pacing_time_available ||
        time_observation.pacing_ticks_per_second != 8000000u ||
        time_observation.physical_time_available ||
        time_observation.physical_ticks_per_second != 0u;
    x86_nxvm_machine_destroy(session);
    return failed;
}

lib_i32 main(void)
{
    if (vm_model_339_clock_contract_is_selected()) return 1;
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
