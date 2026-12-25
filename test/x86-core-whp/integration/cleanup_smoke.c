#include "lib/types/test_interface.h"
#include "x86-core-base/executor_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"

/* Exercise the real VP. Force the two error returns at the executor ABI
 * while the partition still owns the Machine's mapped pages. */
static enum { X86_CORE_WHP_TEST_INTEGRATION_HOST_ABSENT, X86_CORE_WHP_TEST_INTEGRATION_CAPTURE_FAILURE, X86_CORE_WHP_TEST_INTEGRATION_RELEASE_FAILURE } x86_core_whp_test_integration_scenario;
static x86_core_base_executor *x86_core_whp_test_integration_borrower;
static lib_u32 x86_core_whp_test_integration_attempts;
static lib_u32 x86_core_whp_test_integration_finalizations;

lib_status __real_x86_core_base_executor_create(const x86_core_base_plan *, x86_core_base_executor **);
lib_status __real_x86_core_base_executor_destroy(x86_core_base_executor *);
lib_status __real_x86_core_base_executor_capture_state(const x86_core_base_executor *, x86_core_base_cpu_state *);

lib_status __wrap_x86_core_base_executor_capture_state(const x86_core_base_executor *executor,
    x86_core_base_cpu_state *out)
{
    lib_test_assert(x86_core_whp_test_integration_scenario == X86_CORE_WHP_TEST_INTEGRATION_CAPTURE_FAILURE);
    lib_test_assert(__real_x86_core_base_executor_capture_state(executor, out) == LIB_STATUS_OK);
    lib_test_assert(out->halted);
    return LIB_STATUS_IO_ERROR;
}

lib_status __wrap_x86_core_base_executor_create(const x86_core_base_plan *plan, x86_core_base_executor **out)
{
    if (x86_core_whp_test_integration_scenario == X86_CORE_WHP_TEST_INTEGRATION_HOST_ABSENT) {
        *out = LIB_NULL;
        return LIB_STATUS_UNSUPPORTED;
    }
    lib_test_assert(__real_x86_core_base_executor_create(plan, out) == LIB_STATUS_OK);
    if (x86_core_whp_test_integration_scenario == X86_CORE_WHP_TEST_INTEGRATION_CAPTURE_FAILURE) return LIB_STATUS_OK;
    lib_test_assert(*out != LIB_NULL && x86_core_whp_test_integration_borrower == LIB_NULL);
    x86_core_whp_test_integration_borrower = *out;
    return LIB_STATUS_IO_ERROR;
}

lib_status __wrap_x86_core_base_executor_destroy(x86_core_base_executor *executor)
{
    if (executor == LIB_NULL || x86_core_whp_test_integration_scenario == X86_CORE_WHP_TEST_INTEGRATION_CAPTURE_FAILURE)
        return __real_x86_core_base_executor_destroy(executor);
    lib_test_assert(executor == x86_core_whp_test_integration_borrower && x86_core_whp_test_integration_finalizations == 0u);
    if (++x86_core_whp_test_integration_attempts == 1u) return LIB_STATUS_IO_ERROR;
    lib_status status = __real_x86_core_base_executor_destroy(executor);
    if (status == LIB_STATUS_OK) x86_core_whp_test_integration_borrower = LIB_NULL;
    return status;
}

static void x86_core_whp_test_integration_finalize(void *owner)
{
    lib_test_assert(owner == &x86_core_whp_test_integration_attempts && x86_core_whp_test_integration_borrower == LIB_NULL && x86_core_whp_test_integration_attempts == 2u);
    ++x86_core_whp_test_integration_finalizations;
}

int main(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 4096u, .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 25000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE
    };
    const x86_core_base_machine_attachment attachment = {
        .context = &x86_core_whp_test_integration_attempts, .finalize_devices = x86_core_whp_test_integration_finalize
    };
    x86_core_base_machine_context *machine;
    x86_core_base_machine_run_result result;
    /* No VP when support is absent. Then capture fails after a real HLT.
     * Neither failure can publish cached registers as a valid snapshot. */
    lib_u8 image[4096] = {0};
    image[0xff0u] = 0xf4u;
    for (x86_core_whp_test_integration_scenario = X86_CORE_WHP_TEST_INTEGRATION_HOST_ABSENT; x86_core_whp_test_integration_scenario != X86_CORE_WHP_TEST_INTEGRATION_RELEASE_FAILURE; ++x86_core_whp_test_integration_scenario) {
        x86_core_base_cpu_state snapshot;
        lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
            0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
            machine, 0xf0000u, 0xfffff000u, sizeof(image)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){.ticks = 25000000u}, &result) ==
            (x86_core_whp_test_integration_scenario == X86_CORE_WHP_TEST_INTEGRATION_HOST_ABSENT ? LIB_STATUS_UNSUPPORTED : LIB_STATUS_IO_ERROR));
        lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT &&
            (x86_core_whp_test_integration_scenario != X86_CORE_WHP_TEST_INTEGRATION_HOST_ABSENT || result.ticks == 0u));
        lib_test_assert(x86_core_base_machine_get_cpu_state(machine, &snapshot) ==
            LIB_STATUS_INVALID_STATE);
        lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    }
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 1u}, &result) == LIB_STATUS_IO_ERROR);
    lib_test_assert(x86_core_whp_test_integration_borrower != LIB_NULL && result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT);
    x86_core_base_cpu_state state;
    lib_u32 value = 42u;
    lib_test_assert(x86_core_base_machine_get_cpu_state(machine, &state) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP,
        &value) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_base_machine_debug_get_code_base(machine, &value) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(value == 42u);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_IO_ERROR);
    lib_test_assert(x86_core_whp_test_integration_borrower != LIB_NULL && x86_core_whp_test_integration_attempts == 1u && x86_core_whp_test_integration_finalizations == 0u);
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_attempts == 2u && x86_core_whp_test_integration_finalizations == 1u);
    return 0;
}
