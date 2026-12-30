#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/fault.h"
#include "ibmpc-machine/runtime/lifecycle.h"
#include "session_cases_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"

static lib_i32 ibmpc_machine_test_runtime_support_fault_outcome_prepare(ibmpc_machine_runtime_instance *session)
{
    /* REAL_UD_TERMINAL_GUEST_LIDT: LIDT [0100h] makes vector 6
       unavailable before the invalid opcode, without private CPU mutation. */
    const lib_u8 program[] = { 0x0fu, 0x01u, 0x1eu, 0x00u, 0x01u, 0xd6u };
    const lib_u8 idtr[] = { 0x17u, 0u, 0u, 0u, 0u, 0u };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };

    if (session == LIB_NULL || session->x86_core_base_machine_context == LIB_NULL) return 0;
    return x86_core_base_machine_debug_patch_registers(session->x86_core_base_machine_context, &entry) ==
        LIB_STATUS_OK && x86_core_base_machine_memory_write(session->x86_core_base_machine_context, 0u,
        program, sizeof(program)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(session->x86_core_base_machine_context, 0x0100u, idtr,
            sizeof(idtr)) == LIB_STATUS_OK;
}

lib_i32 ibmpc_machine_test_runtime_support_check_fault_outcome_runner(ibmpc_machine_test_runtime_support_session_factory *create)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_runtime_fault_outcome outcome;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result run;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_lifecycle lifecycle;

    if (create(LIB_NULL, &session) != LIB_STATUS_OK ||
        !ibmpc_machine_test_runtime_support_fault_outcome_prepare(session)) goto fail;
    ibmpc_machine_runtime_control_start(session);
    if (ibmpc_machine_runtime_executor_state_is_active(&session->control) ||
        ibmpc_machine_runtime_fault_get(session, &outcome) != 0 || outcome.valid ||
        x86_core_base_machine_get_lifecycle(session->x86_core_base_machine_context, &lifecycle) !=
        LIB_STATUS_OK || lifecycle != X86_CORE_BASE_MACHINE_PAUSED ||
        x86_core_base_machine_run(session->x86_core_base_machine_context, budget, &run) != LIB_STATUS_OK ||
        run.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        run.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) goto fail;
    if (ibmpc_machine_runtime_reset(session) != LIB_STATUS_OK ||
        ibmpc_machine_runtime_fault_get(session, &outcome) != 0 || outcome.valid ||
        x86_core_base_machine_get_lifecycle(session->x86_core_base_machine_context, &lifecycle) !=
        LIB_STATUS_OK || lifecycle != X86_CORE_BASE_MACHINE_STOPPED ||
        x86_core_base_machine_get_cpu_diagnostic(session->x86_core_base_machine_context, &diagnostic) !=
        LIB_STATUS_OK || diagnostic.first_fault.valid) goto fail;
    if (ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK) return 1;
    lib_c_printf("FAULT-OUTCOME:OK\n");
    return 0;

fail:
    ibmpc_machine_runtime_destroy(session);
    return 1;
}
