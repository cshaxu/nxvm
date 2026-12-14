#include "lib/types/test.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"

/* Exercise the real VP. Force the two error returns at the executor ABI
 * while the partition still owns the Machine's mapped pages. */
static x86_core_executor *borrower;
static lib_u32 attempts;
static lib_u32 finalizations;

lib_status __real_x86_core_executor_create(const x86_core_plan *, x86_core_executor **);
lib_status __real_x86_core_executor_destroy(x86_core_executor *);

lib_status __wrap_x86_core_executor_create(const x86_core_plan *plan, x86_core_executor **out)
{
    lib_test_assert(__real_x86_core_executor_create(plan, out) == LIB_STATUS_OK);
    lib_test_assert(*out != LIB_NULL && borrower == LIB_NULL);
    borrower = *out;
    return LIB_STATUS_IO_ERROR;
}

lib_status __wrap_x86_core_executor_destroy(x86_core_executor *executor)
{
    if (executor == LIB_NULL) return __real_x86_core_executor_destroy(executor);
    lib_test_assert(executor == borrower && finalizations == 0u);
    if (++attempts == 1u) return LIB_STATUS_IO_ERROR;
    lib_status status = __real_x86_core_executor_destroy(executor);
    if (status == LIB_STATUS_OK) borrower = LIB_NULL;
    return status;
}

static void finalize(void *owner)
{
    lib_test_assert(owner == &attempts && borrower == LIB_NULL && attempts == 2u);
    ++finalizations;
}

int main(void)
{
    const x86_core_machine_executor_config config = {
        .memory_bytes = 4096u, .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u},
        .retirement_time_contract = X86_CORE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_MACHINE_CAP_HOST_SERVICE
    };
    const x86_core_machine_attachment attachment = {
        .context = &attempts, .finalize_devices = finalize
    };
    x86_core_machine *machine;
    x86_core_machine_run_result result;
    lib_test_assert(x86_core_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_machine_run(machine,
        (x86_core_machine_run_budget){.ticks = 1u}, &result) == LIB_STATUS_IO_ERROR);
    lib_test_assert(borrower != LIB_NULL && result.reason == X86_CORE_MACHINE_STOP_FAULT);
    x86_core_cpu_state state;
    lib_u32 value = 42u;
    lib_test_assert(x86_core_machine_get_cpu_state(machine, &state) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_machine_debug_read_register(machine, X86_CORE_CPU_DEBUG_EIP,
        &value) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_machine_debug_get_code_base(machine, &value) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(value == 42u);
    lib_test_assert(x86_core_machine_reset(machine) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_machine_destroy(machine) == LIB_STATUS_IO_ERROR);
    lib_test_assert(borrower != LIB_NULL && attempts == 1u && finalizations == 0u);
    lib_test_assert(x86_core_machine_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(attempts == 2u && finalizations == 1u);
    return 0;
}
