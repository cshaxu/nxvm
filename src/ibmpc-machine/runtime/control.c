/* Copyright 2012-2014 Neko. */

/*
 * Adapt Core execution/reset to Common's sole worker and control queue.
 */
#include "lib/types/atomic_interface.h"
#include "ibmpc-machine/runtime/debug.h"
#include "ibmpc-machine/runtime/machine_devices.h"
#include "ibmpc-machine/runtime/fault.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "ibmpc-machine/runtime/runner.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/display.h"

lib_status ibmpc_machine_runtime_control_reset_at_boundary(ibmpc_machine_runtime_instance *machine)
{
    ibmpc_machine_runtime_debug_reset(&machine->debug);
    lib_status status = x86_core_base_machine_reset(machine->x86_core_base_machine_context);
    if (status != LIB_STATUS_OK) ibmpc_machine_runtime_control_stop(machine);
    else ibmpc_machine_runtime_fault_clear(machine);
    return status;
}

void ibmpc_machine_runtime_control_refresh_debug(ibmpc_machine_runtime_instance *machine)
{
    x86_core_base_cpu_debug_instruction_observation observation;

    if (x86_core_base_machine_debug_capture_instruction_observation(
            machine->x86_core_base_machine_context, &observation) == LIB_STATUS_OK)
        ibmpc_machine_runtime_debug_refresh(&machine->debug, &observation);
}

void ibmpc_machine_runtime_control_start(ibmpc_machine_runtime_instance *machine)
{
    if (machine->x86_core_base_machine_context == LIB_NULL) return;
    ibmpc_machine_runtime_executor_state_start(&machine->control);
    ibmpc_machine_runtime_runner_run(machine);
}

/* Request reset at the bounded executor boundary. */
lib_status ibmpc_machine_runtime_control_reset(ibmpc_machine_runtime_instance *machine)
{
    if (ibmpc_machine_runtime_executor_state_is_active(&machine->control)) {
        ibmpc_machine_runtime_executor_state_request_reset(&machine->control);
        return LIB_STATUS_OK;
    }
    lib_status status = ibmpc_machine_runtime_control_reset_at_boundary(machine);
    (void)ibmpc_machine_runtime_executor_state_take_reset(&machine->control);
    return status;
}

/* Cancel bounded execution and any pending reset. */
void ibmpc_machine_runtime_control_stop(ibmpc_machine_runtime_instance *machine)
{
    if (machine->x86_core_base_machine_context != LIB_NULL)
        x86_core_base_machine_request_stop(machine->x86_core_base_machine_context);
    ibmpc_machine_runtime_executor_state_stop(&machine->control);
}

lib_status ibmpc_machine_runtime_control_initialize(ibmpc_machine_runtime_instance *machine)
{
    lib_atomic_i32_initialize(&machine->control.active, LIB_FALSE);
    lib_atomic_i32_initialize(&machine->control.reset_requested, LIB_FALSE);
    ibmpc_machine_runtime_debug_initialize(&machine->debug);
    lib_status status = ibmpc_machine_runtime_devices_initialize_media(machine);
    if (status == LIB_STATUS_OK) status = ibmpc_machine_runtime_devices_bind_media(machine);
    if (status == LIB_STATUS_OK) status = ibmpc_machine_runtime_bind_execution_provider(machine);
    if (status != LIB_STATUS_OK) ibmpc_machine_runtime_control_stop(machine);
    return status;
}

void ibmpc_machine_runtime_control_finalize(ibmpc_machine_runtime_instance *machine)
{
    ibmpc_machine_runtime_devices_finalize(machine);
    ibmpc_machine_runtime_debug_finalize(&machine->debug);
}
