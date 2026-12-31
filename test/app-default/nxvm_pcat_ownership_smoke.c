#include "../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include <stdio.h>

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "support/rom/session_assets_interface.h"

static lib_bool app_default_test_fdc_result_is_local(x86_core_base_machine_context *machine, x86_core_base_machine_context *other)
{
    lib_u32 value;
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x1000u }
    };
    const lib_u8 loop[] = { 0x90u, 0xebu, 0xfdu };
    x86_core_base_machine_run_result result;
    if (x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x1000u, loop, sizeof(loop)) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (x86_core_base_machine_bus_write(machine, 0x03f5u, 0xffu) != LIB_STATUS_OK) return LIB_FALSE;
    for (lib_u32 event = 0u; event < 128u; ++event) {
        if (x86_core_base_machine_bus_read(machine, 0x03f4u, &value) != LIB_STATUS_OK) return LIB_FALSE;
        if ((value & 0xc0u) == 0xc0u) {
            if (other != LIB_NULL &&
                (x86_core_base_machine_bus_read(other, 0x03f4u, &value) != LIB_STATUS_OK ||
                    (value & 0x40u) != 0u)) return LIB_FALSE;
            return x86_core_base_machine_bus_read(machine, 0x03f5u, &value) == LIB_STATUS_OK &&
                value == 0x80u;
        }
        /* An immediate command phase must settle through normal Core
         * execution before a future deadline can be selected. */
        if (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET) return LIB_FALSE;
    }
    return LIB_FALSE;
}

lib_i32 main(void)
{
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    ibmpc_machine_runtime_instance *other = LIB_NULL;
    lib_i32 masked = LIB_FALSE;
    lib_i32 failed = 1;

    if (app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(session) || ibmpc_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        app_default_test_support_rom_default_pc_at_session_create(LIB_NULL, &other) != LIB_STATUS_OK ||
        other == LIB_NULL || !ibmpc_machine_test_runtime_support_session_active(other) || ibmpc_machine_test_runtime_support_session_observe(other).core == LIB_NULL)
        goto done;
    const ibmpc_machine_test_runtime_support_session_view other_view = ibmpc_machine_test_runtime_support_session_observe(other);
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    failed = x86_core_base_machine_bus_write(view.core, 0x03f2u, 0x0cu) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_write(other_view.core, 0x03f2u, 0x0cu) != LIB_STATUS_OK ||
        !app_default_test_fdc_result_is_local(view.core, other_view.core);
    failed = failed || x86_core_base_machine_bus_write(view.core, 0x0070u, 0x80u) != LIB_STATUS_OK ||
        x86_core_base_machine_get_nmi_mask(view.core, &masked) != LIB_STATUS_OK || !masked;
    failed = failed || x86_core_base_machine_bus_write(view.core, 0x0070u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_get_nmi_mask(view.core, &masked) != LIB_STATUS_OK || masked;
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    session = LIB_NULL;
    /* Destroying one composition must not revoke the other Core's routes. */
    failed = failed || !app_default_test_fdc_result_is_local(ibmpc_machine_test_runtime_support_session_observe(other).core, LIB_NULL);
done:
    failed |= ibmpc_machine_runtime_destroy(session) != LIB_STATUS_OK;
    ibmpc_machine_runtime_destroy(other);
    if (failed) return 1;
    puts("PCAT-OWNERSHIP:OK");
    return 0;
}
