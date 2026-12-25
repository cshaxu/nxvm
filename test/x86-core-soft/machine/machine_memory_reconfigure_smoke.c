#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "executor_fixture.h"

typedef struct x86_core_soft_test_machine_reset_probe {
    lib_u32 reset_count;
} x86_core_soft_test_machine_reset_probe;

static void x86_core_soft_test_machine_reset_probe_reset(void *opaque)
{
    x86_core_soft_test_machine_reset_probe *probe = (x86_core_soft_test_machine_reset_probe *)opaque;
    if (probe != LIB_NULL) ++probe->reset_count;
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_reset_probe_provider = {
    x86_core_soft_test_machine_reset_probe_reset,
    LIB_NULL
};

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_soft_test_machine_reset_probe probe = { 0u };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run_result;
    lib_u8 value = 0xa5u;
    lib_u8 observed = 0xffu;
    lib_size memory_bytes = 0u;
    lib_i32 failed = 0;

    failed |= x86_core_soft_test_machine_create_executor(2u * 1024u * 1024u, &machine) !=
        LIB_STATUS_OK;
    if (failed) return 1;
    failed |= x86_core_base_machine_bind_execution_provider(machine, &x86_core_soft_test_machine_reset_probe_provider,
        &probe) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= probe.reset_count != 1u;
    failed |= x86_core_base_machine_memory_write(machine, 0u, &value, sizeof(value)) !=
        LIB_STATUS_OK;
    failed |= x86_core_base_machine_reconfigure_memory(machine, 4u * 1024u * 1024u) !=
        LIB_STATUS_OK;
    failed |= probe.reset_count != 2u;
    failed |= x86_core_base_machine_get_memory_bytes(machine, &memory_bytes) != LIB_STATUS_OK ||
        memory_bytes != 4u * 1024u * 1024u;
    failed |= x86_core_base_machine_memory_read(machine, 0u, &observed, sizeof(observed)) !=
        LIB_STATUS_OK || observed != 0u;
    failed |= x86_core_base_machine_run(machine, budget, &run_result) != LIB_STATUS_OK;
    failed |= run_result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
    failed |= x86_core_base_machine_reconfigure_memory(machine, 8u * 1024u * 1024u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_run(machine, budget, &run_result) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_reconfigure_memory(machine, 1u * 1024u * 1024u) !=
        LIB_STATUS_OK;
    failed |= x86_core_base_machine_get_memory_bytes(machine, &memory_bytes) != LIB_STATUS_OK ||
        memory_bytes != 1u * 1024u * 1024u;
    failed |= x86_core_base_machine_report_fault(machine, 0x172u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_reconfigure_memory(machine, 8u * 1024u * 1024u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("MEMORY-RECONFIGURE:OK\n");
    return 0;
}
