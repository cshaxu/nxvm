#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"

typedef struct ibmpc_hardware_test_board_base_readiness_trace_probe {
    x86_core_base_machine_trace_event events[40];
    lib_u32 count;
} ibmpc_hardware_test_board_base_readiness_trace_probe;

static void ibmpc_hardware_test_board_base_readiness_trace(void *opaque,
    const x86_core_base_machine_trace_event *event)
{
    ibmpc_hardware_test_board_base_readiness_trace_probe *probe = (ibmpc_hardware_test_board_base_readiness_trace_probe *)opaque;

    if (probe != LIB_NULL && probe->count <
        sizeof(probe->events) / sizeof(probe->events[0])) {
        probe->events[probe->count++] = *event;
    }
}

static lib_i32 ibmpc_hardware_test_board_base_readiness_expect_rtc(const ibmpc_hardware_test_board_base_readiness_trace_probe *probe)
{
    lib_u32 index;
    lib_u8 found = LIB_FALSE;

    for (index = 0u; index < probe->count; ++index) {
        const x86_core_base_machine_trace_event *event = &probe->events[index];

        if (event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_FDC_ADVANCE ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_HDC_ADVANCE) return 1;
        if (event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE) {
            if (event->elapsed_ticks != 3u) return 1;
            found = LIB_TRUE;
        }
    }
    return !found;
}

static lib_i32 ibmpc_hardware_test_board_base_readiness_has_event(const ibmpc_hardware_test_board_base_readiness_trace_probe *probe,
    lib_u32 type)
{
    lib_u32 index;

    for (index = 0u; index < probe->count; ++index) {
        if (probe->events[index].type == type) return 1;
    }
    return 0;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_config config = { 0 };
    ibmpc_hardware_board_base_rtc_cmos_config rtc_config = { 0 };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    lib_u64 observation;
    ibmpc_hardware_test_board_base_readiness_trace_probe probe = { { { 0 } }, 0u };
    x86_core_base_machine_trace_provider trace = { ibmpc_hardware_test_board_base_readiness_trace, &probe };
    const lib_u8 nop = 0x90u;
    lib_i32 failed = 0;

    config.ticks_per_instruction = 2u;
    config.cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286;
    config.clock_plan.rtc.numerator = 1u;
    config.clock_plan.rtc.denominator = 1u;
    rtc_config.index_port = 0x0070u;
    rtc_config.data_port = 0x0071u;
    rtc_config.irq = 8u;
    rtc_config.nmi_mask_bit = 0x80u;
    rtc_config.ticks_per_second = 1u;

    failed |= ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_board_base_configure_rtc_cmos(board, &rtc_config) !=
        LIB_STATUS_OK;
    failed |= !failed && ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine,
        0x00fffff0u, 0x000ffff0u, 16u) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_freeze_execution_providers(machine) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_memory_write(machine, 0x00fffff0u, &nop,
        sizeof(nop)) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0070u,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_bus_write(machine, 0x0071u,
        IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H | IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_set_trace_provider(machine, &trace) !=
        LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK;
    failed |= !failed && (result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        result.elapsed_ticks != 3u ||
        ibmpc_hardware_chips_rtc146818_read_register(board->shared_rtc, IBMPC_HARDWARE_CHIPS_RTC146818_SECOND) != 3u);
    failed |= !failed && x86_core_base_machine_get_elapsed_ticks(machine,
        &observation) != LIB_STATUS_OK;
    failed |= !failed && (observation != 3u);
    failed |= !failed && (probe.count < 5u ||
        !ibmpc_hardware_test_board_base_readiness_has_event(&probe, X86_CORE_BASE_MACHINE_TRACE_CPU_RETIRE) ||
        ibmpc_hardware_test_board_base_readiness_expect_rtc(&probe) ||
        probe.events[probe.count - 1u].type != X86_CORE_BASE_MACHINE_TRACE_RUN_BOUNDARY);
    failed |= !failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= !failed && x86_core_base_machine_get_elapsed_ticks(machine,
        &observation) != LIB_STATUS_OK;
    failed |= !failed && (observation != 0u);

    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("RTC-STORAGE-READINESS:OK\n");
    return 0;
}
