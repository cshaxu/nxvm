#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_EMULATOR_MACHINE_FIXTURE_INTERFACE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_EMULATOR_MACHINE_FIXTURE_INTERFACE_H

#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/process_interface.h"
#include "lib/types/file_interface.h"
#include "lib/base/sync_interface.h"
#include "kvm/base/publisher_interface.h"

typedef struct ibmpc_machine_test_runtime_support_emulator_machine_state_waiter {
    lib_base_sync_event *event;
} ibmpc_machine_test_runtime_support_emulator_machine_state_waiter;

void ibmpc_machine_test_runtime_support_emulator_machine_state_changed(void *context,
    emulator_machine_state state, lib_u32 run_generation);
lib_status ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_initialize(
    ibmpc_machine_runtime_instance *machine, ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter);
void ibmpc_machine_test_runtime_support_emulator_machine_state_waiter_finalize(
    ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter);
lib_bool ibmpc_machine_test_runtime_support_emulator_machine_wait_state(const ibmpc_machine_runtime_instance *machine,
    const ibmpc_machine_test_runtime_support_emulator_machine_state_waiter *waiter,
    emulator_machine_state expected, lib_u32 timeout_milliseconds);
/* The shared capture reader observes only its own presentation fixture. */
extern kvm_base_publisher ibmpc_machine_test_runtime_support_publisher;
lib_status ibmpc_machine_test_runtime_support_emulator_machine_create(const emulator_machine_driver *driver,
    kvm_base_publisher *publisher,
    emulator_machine **out_machine);
lib_status ibmpc_machine_test_runtime_support_emulator_machine_bind(ibmpc_machine_runtime_instance *machine, kvm_base_publisher *publisher);
void ibmpc_machine_test_runtime_support_emulator_machine_unbind(ibmpc_machine_runtime_instance *machine, kvm_base_publisher *publisher);

/* Stop all worker access before clearing the borrowed binding. */
static inline lib_status ibmpc_machine_test_runtime_support_emulator_machine_release(ibmpc_machine_runtime_instance *machine,
    emulator_machine *executor, kvm_base_publisher *publisher)
{
    if (executor == LIB_NULL) return LIB_STATUS_OK;
    lib_status status = emulator_machine_shutdown(executor);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_machine_runtime_bind_emulator_machine(machine, LIB_NULL);
    if (status != LIB_STATUS_OK) return status;
    status = emulator_machine_destroy(executor);
    if (status == LIB_STATUS_OK) kvm_base_publisher_dispose(publisher);
    return status;
}

static inline void ibmpc_machine_test_runtime_support_require_release(lib_status status)
{
    if (status == LIB_STATUS_OK) return;
    /* A test must not continue with a worker borrowing its stack. */
    lib_c_fprintf(lib_c_stderr, "NXVM:SESSION:CLOSE-FAILED:%d\n", (lib_i32)status);
    lib_c_fflush(lib_c_stderr);
    lib_process_exit_immediate(1);
}

#endif
