#include "../nxvm-machine/runtime/support/session_checks_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "lib/types/scalar_interface.h"
#include "../nxvm-hardware/board-base/composition/composition_fixture_interface.h"
#include <stdio.h>

#include "app-nxvm/machine_config_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "support/rom/session_assets_interface.h"

static lib_i32 app_nxvm_test_pcat_composition_reset_state_matches(nxvm_machine_runtime_instance *session)
{
    lib_u64 timeline;
    nxvm_machine_runtime_reset_vector vector;
    lib_i32 nmi_masked = LIB_TRUE;

    return session == LIB_NULL || nxvm_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        !nxvm_machine_test_runtime_support_session_active(session) ||
        nxvm_machine_runtime_get_reset_vector(session, &vector) != LIB_STATUS_OK ||
        vector.cs != 0xf000u || vector.ip != 0xfff0u ||
        x86_core_base_machine_get_elapsed_ticks(nxvm_machine_test_runtime_support_session_observe(session).core,
            &timeline) != LIB_STATUS_OK ||
        timeline != 0u ||
        x86_core_base_machine_get_nmi_mask(nxvm_machine_test_runtime_support_session_observe(session).core, &nmi_masked) !=
            LIB_STATUS_OK || nmi_masked;
}

static lib_i32 app_nxvm_test_pcat_composition_reset_rearms_selected_machine(
    nxvm_machine_runtime_instance *session)
{
    static const lib_u8 nop = 0x90u;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x1000u }
    };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    lib_u64 timeline;
    lib_i32 nmi_masked = LIB_FALSE;

    if (session == LIB_NULL || nxvm_machine_test_runtime_support_session_observe(session).core == LIB_NULL ||
        x86_core_base_machine_debug_patch_registers(nxvm_machine_test_runtime_support_session_observe(session).core, &entry) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(nxvm_machine_test_runtime_support_session_observe(session).core, 0x1000u, &nop,
            sizeof(nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(nxvm_machine_test_runtime_support_session_observe(session).core, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.elapsed_ticks == 0u ||
        x86_core_base_machine_get_elapsed_ticks(nxvm_machine_test_runtime_support_session_observe(session).core,
            &timeline) != LIB_STATUS_OK || timeline == 0u) {
        return 1;
    }
    const nxvm_machine_test_runtime_support_session_view view = nxvm_machine_test_runtime_support_session_observe(session);
    nxvm_hardware_test_board_base_composition_write_port_after_run(view.core, 0x0070u, 0x80u);
    if (x86_core_base_machine_get_nmi_mask(view.core, &nmi_masked) !=
            LIB_STATUS_OK || !nmi_masked) return 1;
    (void)nxvm_machine_test_runtime_support_session_reset(session);
    return app_nxvm_test_pcat_composition_reset_state_matches(session);
}

lib_i32 main(void)
{
    const nxvm_hardware_board_base_pc_at_descriptor *profile =
        app_nxvm_default_pc_at_descriptor_get();
    nxvm_machine_runtime_instance *session = LIB_NULL;
    lib_i32 failed;

    if (profile == LIB_NULL ||
        !nxvm_hardware_board_base_pc_at_descriptor_is_valid(profile) ||
        app_nxvm_test_support_rom_default_pc_at_session_create(LIB_NULL, &session) != LIB_STATUS_OK ||
        session == LIB_NULL) {
        nxvm_machine_runtime_destroy(session);
        return 1;
    }
    failed = app_nxvm_test_pcat_composition_reset_state_matches(session) != 0 ||
        app_nxvm_test_pcat_composition_reset_rearms_selected_machine(session) != 0;
    failed |= nxvm_machine_runtime_destroy(session) != LIB_STATUS_OK;
    if (failed) return 1;
    printf("PCAT-COMPOSITION:OK\n");
    return 0;
}
