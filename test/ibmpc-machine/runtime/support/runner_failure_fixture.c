#include "lib/types/atomic_interface.h"
#include "runner_failure_fixture.h"
#include "ibmpc-machine/runtime/machine_private.h"

static lib_atomic_uptr ibmpc_machine_test_runtime_support_rejected_run;
static lib_atomic_uptr ibmpc_machine_test_runtime_support_rejected_reset;

static lib_bool ibmpc_machine_test_runtime_support_runner_take_rejection(lib_atomic_uptr *target,
    const x86_core_base_machine_context *machine)
{
    lib_uptr expected = (lib_uptr)machine;

    return expected != 0u && lib_atomic_uptr_compare_exchange_strong_explicit(
        target, &expected, 0u, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE);
}

static lib_status ibmpc_machine_test_runtime_support_runner_test_run(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_budget budget, x86_core_base_machine_run_result *result)
{
    if (ibmpc_machine_test_runtime_support_runner_take_rejection(&ibmpc_machine_test_runtime_support_rejected_run, machine)) {
        /* A rejected request must ignore stale output. */
        *result = (x86_core_base_machine_run_result){.reason = X86_CORE_BASE_MACHINE_STOP_FAULT};
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_core_base_machine_run(machine, budget, result);
}

static lib_status ibmpc_machine_test_runtime_support_runner_test_reset(x86_core_base_machine_context *machine)
{
    return ibmpc_machine_test_runtime_support_runner_take_rejection(&ibmpc_machine_test_runtime_support_rejected_reset, machine) ?
        LIB_STATUS_UNSUPPORTED : x86_core_base_machine_reset(machine);
}

/* Same-owner fault injection exercises the real adapter control/runner path;
 * it neither changes Core's lifecycle nor replaces its frozen firmware. */
#define x86_core_base_machine_reset ibmpc_machine_test_runtime_support_runner_test_reset
#include "ibmpc-machine/runtime/control.c"
#undef x86_core_base_machine_reset
#define x86_core_base_machine_run ibmpc_machine_test_runtime_support_runner_test_run
#include "ibmpc-machine/runtime/runner.c"
#undef x86_core_base_machine_run

static lib_status ibmpc_machine_test_runtime_support_runner_set_rejection(lib_atomic_uptr *target,
    const ibmpc_machine_runtime_instance *machine)
{
    lib_uptr expected = lib_atomic_uptr_load_explicit(target, LIB_MEMORY_ORDER_ACQUIRE);
    const lib_uptr desired = machine == LIB_NULL ? 0u :
        (lib_uptr)machine->x86_core_base_machine_context;

    return lib_atomic_uptr_compare_exchange_strong_explicit(target, &expected,
        desired, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE) ?
        LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status ibmpc_machine_test_runtime_support_runner_reject_run(const ibmpc_machine_runtime_instance *machine)
{
    return ibmpc_machine_test_runtime_support_runner_set_rejection(&ibmpc_machine_test_runtime_support_rejected_run, machine);
}

lib_status ibmpc_machine_test_runtime_support_runner_reject_reset(const ibmpc_machine_runtime_instance *machine)
{
    return ibmpc_machine_test_runtime_support_runner_set_rejection(&ibmpc_machine_test_runtime_support_rejected_reset, machine);
}

lib_bool ibmpc_machine_test_runtime_support_runner_failure_pending(void)
{
    return lib_atomic_uptr_load_explicit(&ibmpc_machine_test_runtime_support_rejected_run, LIB_MEMORY_ORDER_ACQUIRE) != 0u ||
        lib_atomic_uptr_load_explicit(&ibmpc_machine_test_runtime_support_rejected_reset, LIB_MEMORY_ORDER_ACQUIRE) != 0u;
}
