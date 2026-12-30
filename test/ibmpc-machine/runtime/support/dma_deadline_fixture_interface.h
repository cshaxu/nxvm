#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_DMA_DEADLINE_FIXTURE_INTERFACE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_DMA_DEADLINE_FIXTURE_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/board-base/dma_bus_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../../../ibmpc-hardware/board-base/support/composition_fixture_interface.h"

typedef lib_i32 ibmpc_machine_test_runtime_support_dma_deadline_configure(ibmpc_hardware_board_base_config *out_configuration);

static inline lib_i32 ibmpc_machine_test_runtime_support_dma_deadline_assert(const char *name,
    ibmpc_machine_test_runtime_support_dma_deadline_configure *configure)
{
    ibmpc_hardware_board_base_config configuration = {0};
    ibmpc_hardware_board_base_dma_wiring wiring = {0};
    ibmpc_hardware_board_base_dma_request_binding request = {0};
    x86_core_base_machine_time_observation observation;
    ibmpc_hardware_board_base_plan *plan = LIB_NULL;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_status status;
    lib_i32 failed = 0;

    if (name == LIB_NULL || configure == LIB_NULL || configure(&configuration) ||
        configuration.clock_plan.dma.numerator == 0u ||
        configuration.clock_plan.dma.denominator == 0u) return 1;
    wiring.fdc_channel = 2u;
    wiring.controller_count = configuration.dma_controller_count;
    wiring.cascade_channel = configuration.dma_controller_count == 1u ? 0u :
        IBMPC_HARDWARE_BOARD_BASE_DMA_CASCADE_CHANNEL;
    status = ibmpc_hardware_board_base_plan_create(&configuration, &plan);
    if (status != LIB_STATUS_OK || plan == LIB_NULL) {
        lib_c_printf("%s: plan create status %d\n", name, status);
        failed = 1;
        goto done;
    }
    status = ibmpc_hardware_board_base_create_from_plan(plan, &machine, &board);
    if (status != LIB_STATUS_OK || machine == LIB_NULL || board == LIB_NULL) {
        lib_c_printf("%s: core create status %d\n", name, status);
        failed = 1;
    }
    if (!failed) {
        status = ibmpc_hardware_board_base_configure_dma(board, &wiring, &request);
        if (status != LIB_STATUS_OK || request.core_token == 0u) {
            lib_c_printf("%s: DMA configuration status %d\n", name, status);
            failed = 1;
        }
    }
    if (!failed) {
        status = x86_core_base_machine_freeze_execution_providers(machine);
        if (status != LIB_STATUS_OK) {
            lib_c_printf("%s: provider freeze status %d\n", name, status);
            failed = 1;
        }
    }
    if (!failed) {
        status = x86_core_base_machine_reset(machine);
        if (status != LIB_STATUS_OK) {
            lib_c_printf("%s: machine reset status %d\n", name, status);
            failed = 1;
        }
    }
    if (!failed)
        failed = x86_core_base_machine_bus_write(machine, 0x000au, 0x02u) != LIB_STATUS_OK;
    if (!failed && wiring.controller_count == 2u)
        failed = x86_core_base_machine_bus_write(machine, 0x00d4u, 0x00u) != LIB_STATUS_OK;
    if (!failed) {
        ibmpc_hardware_test_board_base_support_dma_request_assert(board, &request);
        status = x86_core_base_machine_capture_time_observation(machine, &observation);
        if (status != LIB_STATUS_OK || !observation.next_deadline_valid ||
            observation.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_DEADLINE) {
            lib_c_printf("%s: observation status %d\n", name, status);
            if (status == LIB_STATUS_OK)
                lib_c_printf("deadline %u disposition %d\n", observation.next_deadline_valid,
                    observation.progress_disposition);
            failed = 1;
        }
    }
done:
    failed |= x86_core_base_machine_destroy(machine) != LIB_STATUS_OK;
    ibmpc_hardware_board_base_plan_destroy(plan);
    return failed;
}

#endif
