/* Copyright 2012-2014 Neko. */

/* Adapt machine lifecycle to the Common owner. */
#include "lib/types/scalar_interface.h"


#include "nxvm-machine/runtime/machine_private.h"
#include "nxvm-machine/runtime/control.h"

#include "nxvm-machine/runtime/machine_devices.h"

#include "nxvm-machine/runtime/machine_interface.h"


#include "lib/base/sync_interface.h"

#include "nxvm-machine/runtime/debug_adapter.h"

#include "nxvm-machine/runtime/debug.h"

#include "x86-core-base/machine/machine_interface.h"


#include "nxvm-machine/runtime/display.h"
#include "nxvm-machine/runtime/waiting.h"


#include "nxvm-machine/runtime/lifecycle.h"

static void nxvm_machine_runtime_execution_provider_reset(void *context)
{
    nxvm_machine_runtime_devices_reset((nxvm_machine_runtime_instance *)context);
}

static const x86_core_base_machine_execution_provider nxvm_machine_runtime_execution_provider = {
    nxvm_machine_runtime_execution_provider_reset,
    LIB_NULL
};

lib_status nxvm_machine_runtime_bind_execution_provider(nxvm_machine_runtime_instance *machine)
{
    lib_status status;
    const x86_core_base_machine_firmware_provider *firmware_provider;
    void *firmware_context;

    if (machine == LIB_NULL || machine->x86_core_base_machine_context == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    firmware_provider = machine->construction.firmware_provider;
    firmware_context = machine->construction.firmware_context;
    if (firmware_provider == LIB_NULL || firmware_context == LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    status = x86_core_base_machine_bind_firmware_provider(machine->x86_core_base_machine_context,
        firmware_provider, firmware_context);
    if (status != LIB_STATUS_OK) return status;
    if (machine->construction.profile.after_firmware != LIB_NULL) {
        status = machine->construction.profile.after_firmware(
            machine->construction.profile.context, machine->x86_core_base_machine_context);
        if (status != LIB_STATUS_OK) return status;
    }
    status = x86_core_base_machine_bind_execution_provider(machine->x86_core_base_machine_context,
        &nxvm_machine_runtime_execution_provider, machine);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_freeze_execution_providers(machine->x86_core_base_machine_context);
}

/* Common owns the sole host worker and lifecycle queue.  NXVM only adapts its
 * bounded Core executor at the explicit callbacks below; it does not retain a
 * second task, request FIFO, or generation counter. */
static lib_bool nxvm_machine_runtime_driver_reset(void *context)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;
    lib_status status;

    if (machine == LIB_NULL) return LIB_FALSE;
    if (machine->construction.profile.before_reset != LIB_NULL &&
        machine->construction.profile.before_reset(machine->construction.profile.context,
            machine->board) != LIB_STATUS_OK)
        return LIB_FALSE;
    status = nxvm_machine_runtime_control_reset(&machine->control);
    return nxvm_machine_runtime_finish_reset(machine, status) == LIB_STATUS_OK;
}

static lib_bool nxvm_machine_runtime_driver_run(void *context)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;

    if (machine == LIB_NULL) return LIB_FALSE;
    machine->runner_failed = LIB_FALSE;
    nxvm_machine_runtime_control_start(&machine->control);
    return !machine->runner_failed;
}

static void nxvm_machine_runtime_driver_request_stop(void *context)
{
    nxvm_machine_runtime_instance *machine = context;
    nxvm_machine_runtime_control_stop(&machine->control);
    if (machine->construction.profile.output_interrupt != LIB_NULL)
        machine->construction.profile.output_interrupt(machine->construction.profile.context);
}

static void nxvm_machine_runtime_driver_request_wake(void *context)
{
    nxvm_machine_runtime_instance *machine = context;
    if (machine->construction.profile.output_interrupt != LIB_NULL)
        machine->construction.profile.output_interrupt(machine->construction.profile.context);
}

static void nxvm_machine_runtime_driver_set_heartbeat(void *context, lib_bool enabled)
{
    nxvm_machine_runtime_instance *machine = context;
    if (machine->construction.profile.output_active != LIB_NULL &&
        machine->construction.profile.output_active(machine->construction.profile.context,
            enabled) != LIB_STATUS_OK)
        machine->runner_failed = LIB_TRUE;
}

static void nxvm_machine_runtime_driver_set_executor_callback(void *context,
    emulator_machine_executor_callback callback, void *callback_context)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;

    if (machine == LIB_NULL) return;
    machine->executor_callback = callback;
    machine->executor_callback_context = callback_context;
}

static void nxvm_machine_runtime_driver_deliver_input(void *context,
    const kvm_types_input_event *event)
{ (void)nxvm_machine_runtime_deliver_emulator_input((nxvm_machine_runtime_instance *)context, event); }

static lib_status nxvm_machine_runtime_driver_copy_frame(void *context,
    kvm_types_window_frame_storage *frame, lib_bool *produced)
{
    if (context == LIB_NULL || frame == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    /* The publisher clears readiness before this call. A Core display that
     * has not yet published is an ordinary no-frame result, not a machine
     * failure. */
    return nxvm_machine_runtime_copy_emulator_frame((nxvm_machine_runtime_instance *)context,
        frame, produced);
}

static lib_bool nxvm_machine_runtime_driver_set_removable_media(void *context,
    const char *path, lib_storage_medium_mode mode)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;

    if (machine == LIB_NULL) return LIB_FALSE;
    return nxvm_machine_runtime_set_emulator_media(machine, path, mode) == LIB_STATUS_OK;
}

static lib_bool nxvm_machine_runtime_driver_take_debug_stop(void *context)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;
    nxvm_machine_runtime_debug_stop_reason reason;

    return machine != LIB_NULL && nxvm_machine_runtime_debug_completion_pending(
        &machine->debug, &reason) ? LIB_TRUE : LIB_FALSE;
}

static void nxvm_machine_runtime_driver_cancel_debug(void *context)
{
    nxvm_machine_runtime_instance *machine = (nxvm_machine_runtime_instance *)context;
    if (machine != LIB_NULL) nxvm_machine_runtime_debug_reset(&machine->debug);
}

lib_status nxvm_machine_runtime_finish_reset(nxvm_machine_runtime_instance *machine, lib_status status)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (status != LIB_STATUS_OK) return status;
    nxvm_machine_runtime_pacing_reset(machine);
    machine->runner_failed = LIB_FALSE;
    machine->display_snapshot_generation_valid = LIB_FALSE;
    if (machine->construction.profile.notify != LIB_NULL)
        machine->construction.profile.notify(machine->construction.profile.context,
            NXVM_MACHINE_RUNTIME_PROFILE_RESET_COMPLETED);
    if (!nxvm_machine_runtime_control_is_running(&machine->control)) {
        return nxvm_machine_runtime_publish_display(machine, LIB_TRUE);
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_machine_runtime_reset(nxvm_machine_runtime_instance *machine) {
    lib_status status;

    /* Construction and repository-only owner tests reset an inactive machine
     * before it is composed into Common.  There is no worker or Common run to
     * rendezvous with in that state, so reset the VM-owned Core directly.
     * Once a Common run exists, lifecycle remains exclusively Common-owned. */
    if (machine != LIB_NULL && (machine->executor == LIB_NULL ||
        emulator_machine_state_get(machine->executor) == EMULATOR_MACHINE_STOPPED)) {
        status = nxvm_machine_runtime_control_reset(&machine->control);
        return nxvm_machine_runtime_finish_reset(machine, status);
    }
    return machine != LIB_NULL && emulator_machine_reset(machine->executor) ?
        LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

void nxvm_machine_runtime_stop(nxvm_machine_runtime_instance *machine) {
    if (machine == LIB_NULL) return;
    if (machine->executor != LIB_NULL) {
        (void)emulator_machine_stop(machine->executor);
        return;
    }
    /* An uncomposed machine has no Common lifecycle owner yet. This is the
     * matching construction/test state already handled by nxvm_machine_runtime_reset;
     * stopping it must still wake a direct bounded runner. */
    nxvm_machine_runtime_control_stop(&machine->control);
}

lib_status nxvm_machine_runtime_request_pause(nxvm_machine_runtime_instance *machine)
{
    return machine != LIB_NULL && machine->executor != LIB_NULL &&
        emulator_machine_pause(machine->executor) ?
        LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status nxvm_machine_runtime_describe_emulator_driver(nxvm_machine_runtime_instance *machine,
    emulator_machine_driver *out_driver)
{
    if (machine == LIB_NULL || out_driver == LIB_NULL || !machine->active)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_driver = (emulator_machine_driver) {
        .context = machine,
        .reset = nxvm_machine_runtime_driver_reset,
        .run = nxvm_machine_runtime_driver_run,
        .request_stop = nxvm_machine_runtime_driver_request_stop,
        .request_wake = nxvm_machine_runtime_driver_request_wake,
        .set_heartbeat = nxvm_machine_runtime_driver_set_heartbeat,
        .set_executor_callback = nxvm_machine_runtime_driver_set_executor_callback,
        .deliver_input = nxvm_machine_runtime_driver_deliver_input,
        .copy_frame = nxvm_machine_runtime_driver_copy_frame,
        .set_removable_media = nxvm_machine_runtime_driver_set_removable_media,
        .execute_debug = nxvm_machine_runtime_debug_execute,
        .take_debug_stop = nxvm_machine_runtime_driver_take_debug_stop,
        .cancel_debug = nxvm_machine_runtime_driver_cancel_debug
    };
    return LIB_STATUS_OK;
}

lib_status nxvm_machine_runtime_bind_emulator_machine(nxvm_machine_runtime_instance *machine,
    emulator_machine *emulator_machine)
{
    if (machine == LIB_NULL || !machine->active ||
        (machine->executor != LIB_NULL && emulator_machine != LIB_NULL))
        return LIB_STATUS_INVALID_STATE;
    machine->executor = emulator_machine;
    return LIB_STATUS_OK;
}

lib_status nxvm_machine_runtime_resume(nxvm_machine_runtime_instance *machine) {
    return machine != LIB_NULL && machine->executor != LIB_NULL &&
        (emulator_machine_state_get(machine->executor) == EMULATOR_MACHINE_STOPPED ?
            emulator_machine_start(machine->executor) : emulator_machine_resume(machine->executor)) ?
        LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status nxvm_machine_runtime_initialize(nxvm_machine_runtime_instance *machine) {
    lib_status status;
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->active) return LIB_STATUS_INVALID_STATE;
    status = nxvm_machine_runtime_storage_initialize(machine);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_machine_runtime_control_initialize(&machine->control, machine);
    if (status != LIB_STATUS_OK) {
        nxvm_machine_runtime_finalize(machine);
        return status;
    }
    machine->active = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status nxvm_machine_runtime_finalize(nxvm_machine_runtime_instance *machine) {
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    /* A retry may only release the retained Core, never signal it again. */
    if (machine->active) {
        nxvm_machine_runtime_stop(machine);
        machine->executor = LIB_NULL;
        machine->active = LIB_FALSE;
    }
    lib_status status = nxvm_machine_runtime_storage_finalize(machine);
    if (status != LIB_STATUS_OK) return status;
    nxvm_machine_runtime_control_finalize(&machine->control, machine);
    return LIB_STATUS_OK;
}
