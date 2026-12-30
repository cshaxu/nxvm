#include "emulator_machine_fixture_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "lib/base/clock_interface.h"

void ibmpc_machine_test_runtime_support_emulator_machine_state_changed(void *context,
    emulator_machine_state state, lib_u32 run_generation)
{
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter = context;

    (void)state;
    (void)run_generation;
    if (waiter != LIB_NULL) (void)lib_base_sync_event_signal(waiter->event);
}

lib_status ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(
    ibmpc_machine_runtime_instance *machine, ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter)
{
    if (machine == LIB_NULL || machine->executor == LIB_NULL || waiter == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *waiter = (ibmpc_machine_test_runtime_support_emulator_machine_state_waiter){0};
    if (lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &waiter->event) !=
            LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    emulator_machine_set_state_sink(machine->executor,
        ibmpc_machine_test_runtime_support_emulator_machine_state_changed, waiter);
    return LIB_STATUS_OK;
}

void ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter)
{
    if (waiter == LIB_NULL) return;
    lib_base_sync_event_destroy(waiter->event);
    waiter->event = LIB_NULL;
}

lib_bool ibmpc_machine_test_runtime_support_emulator_machine_wait_state(const ibmpc_machine_runtime_instance *machine,
    const ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter,
    emulator_machine_state expected, lib_u32 timeout_milliseconds)
{
    lib_u64 now;
    lib_u64 deadline;

    if (machine == LIB_NULL || machine->executor == LIB_NULL ||
        waiter == LIB_NULL || waiter->event == LIB_NULL ||
        lib_base_clock_milliseconds(&now) != LIB_STATUS_OK) return LIB_FALSE;
    deadline = now + timeout_milliseconds;
    if (deadline < now) return LIB_FALSE;
    for (;;) {
        lib_u64 remaining;
        lib_base_sync_wait_result result;

        if (emulator_machine_state_get(machine->executor) == expected)
            return LIB_TRUE;
        if (lib_base_clock_milliseconds(&now) != LIB_STATUS_OK || now >= deadline)
            return LIB_FALSE;
        remaining = deadline - now;
        result = lib_base_sync_event_wait(waiter->event,
            remaining > LIB_UINT32_MAX ? LIB_UINT32_MAX : (lib_u32)remaining);
        if (result != LIB_BASE_SYNC_WAIT_SIGNALED && result != LIB_BASE_SYNC_WAIT_TIMED_OUT)
            return LIB_FALSE;
    }
}

kvm_base_publisher ibmpc_machine_test_runtime_support_publisher;

lib_status ibmpc_machine_test_runtime_support_emulator_machine_create(const emulator_machine_driver *driver,
    kvm_base_publisher *publisher,
    emulator_machine **out_machine)
{
    lib_status status = kvm_base_publisher_initialize(publisher);
    if (status != LIB_STATUS_OK) return status;
    status = emulator_machine_create(driver, kvm_base_publisher_output(publisher), out_machine);
    if (status != LIB_STATUS_OK) kvm_base_publisher_dispose(publisher);
    return status;
}

lib_status ibmpc_machine_test_runtime_support_emulator_machine_bind(ibmpc_machine_runtime_instance *machine, kvm_base_publisher *publisher)
{
    emulator_machine_driver driver;
    emulator_machine *emulator_machine = LIB_NULL;

    if (ibmpc_machine_runtime_describe_emulator_driver(machine, &driver) != LIB_STATUS_OK ||
        ibmpc_machine_test_runtime_support_emulator_machine_create(&driver, publisher, &emulator_machine) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_bind_emulator_machine(machine, emulator_machine) != LIB_STATUS_OK) {
        if (emulator_machine && emulator_machine_destroy(emulator_machine) == LIB_STATUS_OK)
            kvm_base_publisher_dispose(publisher);
        return LIB_STATUS_INVALID_STATE;
    }
    return LIB_STATUS_OK;
}

void ibmpc_machine_test_runtime_support_emulator_machine_unbind(ibmpc_machine_runtime_instance *machine, kvm_base_publisher *publisher)
{
    if (machine != LIB_NULL)
        ibmpc_machine_test_runtime_support_require_release(ibmpc_machine_test_runtime_support_emulator_machine_release(machine, machine->executor, publisher));
}
