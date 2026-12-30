#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "board_board_fixture_interface.h"

_Static_assert(X86_CORE_BASE_MACHINE_TRACE_DMA_ADVANCE == 8 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE == 9 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH == 10 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE == 11 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE == 12 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE == 13 &&
    X86_CORE_BASE_MACHINE_TRACE_RUN_BOUNDARY == 14 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_FDC_ADVANCE == 17 &&
    IBMPC_HARDWARE_BOARD_BASE_TRACE_HDC_ADVANCE == 18 &&
    X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN == 19 &&
    X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_OVERLAP_DECLARE == 28,
    "split trace owners must preserve diagnostic event identities");

typedef struct ibmpc_hardware_test_board_base_arbitration_trace_probe {
    x86_core_base_machine_trace_event events[64];
    lib_u32 count;
} ibmpc_hardware_test_board_base_arbitration_trace_probe;

static void ibmpc_hardware_test_board_base_arbitration_trace(void *opaque,
    const x86_core_base_machine_trace_event *event)
{
    ibmpc_hardware_test_board_base_arbitration_trace_probe *probe = (ibmpc_hardware_test_board_base_arbitration_trace_probe *)opaque;

    if (probe != LIB_NULL && probe->count < 64u) {
        probe->events[probe->count++] = *event;
    }
}

static lib_i32 ibmpc_hardware_test_board_base_arbitration_expect_chain(const ibmpc_hardware_test_board_base_arbitration_trace_probe *probe)
{
    static const lib_u32 expected[] = {
        X86_CORE_BASE_MACHINE_TRACE_DMA_ADVANCE,
        IBMPC_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE,
        IBMPC_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH,
        IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE,
        IBMPC_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE,
        IBMPC_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE
    };
    lib_u32 index;
    lib_u32 selected_tick = 3u;
    lib_u32 phase = 0u;
    lib_u32 groups = 0u;

    for (index = 0u; index < probe->count; ++index) {
        const x86_core_base_machine_trace_event *event = &probe->events[index];

        if (event->type == X86_CORE_BASE_MACHINE_TRACE_DMA_ADVANCE ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_PIT_ADVANCE ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_PIC_REFRESH ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_RTC_ADVANCE ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_KBC_ADVANCE ||
            event->type == IBMPC_HARDWARE_BOARD_BASE_TRACE_VADP_ADVANCE) {
            if (event->type != expected[phase] || event->elapsed_ticks != selected_tick) {
                return 1;
            }
            ++phase;
            if (phase == sizeof(expected) / sizeof(expected[0])) {
                phase = 0u;
                ++groups;
            }
        }
    }
    return groups != 1u || phase != 0u;
}

static lib_i32 ibmpc_hardware_test_board_base_arbitration_has_cpu_retire(const ibmpc_hardware_test_board_base_arbitration_trace_probe *probe)
{
    lib_u32 index;

    for (index = 0u; index < probe->count; ++index) {
        if (probe->events[index].type == X86_CORE_BASE_MACHINE_TRACE_CPU_RETIRE) return 1;
    }
    return 0;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_config config = { 0 };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    lib_u64 observation;
    ibmpc_hardware_test_board_base_arbitration_trace_probe probe = { { { 0 } }, 0u };
    x86_core_base_machine_trace_provider trace = { ibmpc_hardware_test_board_base_arbitration_trace, &probe };
    const lib_u8 nop = 0x90u;
    lib_i32 failed = 0;

    config.ticks_per_instruction = 3u;
    failed = ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK;
    failed = failed || ibmpc_hardware_test_board_base_machine_fixture_register_reset_mapping(machine, 0xfffffff0u,
        0x000ffff0u, 16u) != LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_memory_write(machine, 0xfffffff0u, &nop, 1u) !=
        LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_set_trace_provider(machine, &trace) != LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK;
    failed = failed || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        result.elapsed_ticks != 3u;
    failed = failed || x86_core_base_machine_get_elapsed_ticks(machine, &observation) !=
        LIB_STATUS_OK;
    failed = failed || observation != 3u;
    failed = failed || probe.count < 5u || !ibmpc_hardware_test_board_base_arbitration_has_cpu_retire(&probe) ||
        ibmpc_hardware_test_board_base_arbitration_expect_chain(&probe) ||
        probe.events[probe.count - 1u].type != X86_CORE_BASE_MACHINE_TRACE_RUN_BOUNDARY;
    failed = failed || x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed = failed || x86_core_base_machine_get_elapsed_ticks(machine, &observation) !=
        LIB_STATUS_OK;
    failed = failed || observation != 0u;

    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("ARBITRATION:OK\n");
    return 0;
}
