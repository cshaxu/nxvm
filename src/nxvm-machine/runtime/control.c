/* Copyright 2012-2014 Neko. */

/*
 * Adapt Core execution/reset to Common's sole worker and control queue.
 */
#include "lib/types/atomic_interface.h"
#include "lib/types/memory_interface.h"


#include "nxvm-machine/runtime/debug.h"

#include "nxvm-machine/runtime/machine_devices.h"

#include "nxvm-machine/runtime/fault.h"

#include "x86-core-base/machine/machine_interface.h"

#include "nxvm-machine/runtime/control.h"

#include "nxvm-machine/runtime/lifecycle.h"
#include "nxvm-machine/runtime/runner.h"

#include "nxvm-machine/runtime/machine_private.h"

#include "nxvm-machine/runtime/display.h"

static lib_status nxvm_machine_runtime_control_reset_machine(nxvm_machine_runtime_instance *machine)
{
    lib_status status;

    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    nxvm_machine_runtime_debug_reset(&machine->debug);
    status = x86_core_base_machine_reset(machine->x86_core_base_machine_context);
    if (status != LIB_STATUS_OK) {
        nxvm_machine_runtime_control_stop(&machine->control);
    } else {
        nxvm_machine_runtime_fault_clear(machine);
    }
    return status;
}

static void nxvm_machine_runtime_control_refresh_machine_debug(
    nxvm_machine_runtime_instance *machine)
{
    x86_core_base_cpu_debug_instruction_observation observation;

    if (machine == LIB_NULL || x86_core_base_machine_debug_capture_instruction_observation(
            machine->x86_core_base_machine_context, &observation) != LIB_STATUS_OK) return;
    nxvm_machine_runtime_debug_refresh(&machine->debug, &observation);
}

void nxvm_machine_runtime_control_start(nxvm_machine_runtime_control_state *control) {
    nxvm_machine_runtime_instance *machine;

    if (control == LIB_NULL) return;
    machine = control->machine;
    if (machine == LIB_NULL || machine->x86_core_base_machine_context == LIB_NULL) return;
    nxvm_machine_runtime_executor_state_start(&control->state);
    nxvm_machine_runtime_runner_run(machine);
}

/* Request reset at the bounded executor boundary. */
lib_status nxvm_machine_runtime_control_reset(nxvm_machine_runtime_control_state *control) {
    if (control == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (nxvm_machine_runtime_executor_state_is_active(&control->state)) {
        nxvm_machine_runtime_executor_state_request_reset(&control->state);
        return LIB_STATUS_OK;
    } else {
        lib_status status = nxvm_machine_runtime_control_reset_machine(control->machine);

        (void)nxvm_machine_runtime_executor_state_take_reset(&control->state);
        return status;
    }
}

/* Cancel bounded execution and any pending reset. */
void nxvm_machine_runtime_control_stop(nxvm_machine_runtime_control_state *control)  {
    nxvm_machine_runtime_instance *machine;

    if (control == LIB_NULL) return;
    machine = control->machine;
    if (machine != LIB_NULL && machine->x86_core_base_machine_context != LIB_NULL) {
        x86_core_base_machine_request_stop(machine->x86_core_base_machine_context);
    }
    nxvm_machine_runtime_executor_state_stop(&control->state);
}

void nxvm_machine_runtime_control_end_run(nxvm_machine_runtime_control_state *control)
{
    if (control == LIB_NULL) return;
    nxvm_machine_runtime_executor_state_stop(&control->state);
}

lib_status nxvm_machine_runtime_control_reset_at_boundary(nxvm_machine_runtime_control_state *control)
{
    return control == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        nxvm_machine_runtime_control_reset_machine(control->machine);
}

void nxvm_machine_runtime_control_refresh_debug(nxvm_machine_runtime_control_state *control)
{
    if (control != LIB_NULL) nxvm_machine_runtime_control_refresh_machine_debug(control->machine);
}

/* Initializes devices */
lib_status nxvm_machine_runtime_control_initialize(nxvm_machine_runtime_control_state *control,
    nxvm_machine_runtime_instance *machine) {
    lib_status status;

    if (control == LIB_NULL || machine == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_set((void *)(control), 0u, sizeof(*control));
    lib_atomic_i32_initialize(&control->state.active, LIB_FALSE);
    lib_atomic_i32_initialize(&control->state.reset_requested, LIB_FALSE);
    control->machine = machine;
    nxvm_machine_runtime_debug_initialize(&machine->debug);
    status = nxvm_machine_runtime_devices_initialize_media(machine);
    if (status == LIB_STATUS_OK) status = nxvm_machine_runtime_devices_bind_media(machine);
    if (status == LIB_STATUS_OK) {
        status = nxvm_machine_runtime_bind_execution_provider(machine);
    }
    if (status != LIB_STATUS_OK) {
        nxvm_machine_runtime_control_stop(control);
    }
    return status;
}

/* Finalizes devices */
void nxvm_machine_runtime_control_finalize(nxvm_machine_runtime_control_state *control,
    nxvm_machine_runtime_instance *machine) {
    if (control == LIB_NULL || machine == LIB_NULL) return;
    nxvm_machine_runtime_devices_finalize(machine);
    nxvm_machine_runtime_debug_finalize(&machine->debug);
}

lib_bool nxvm_machine_runtime_control_is_running(const nxvm_machine_runtime_control_state *control)
{
    return control != LIB_NULL && nxvm_machine_runtime_executor_state_is_active(&control->state);
}
