#include "lib/types/file_interface.h"
#include "support/protected_16_bootstrap_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER 0x0320u

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_patch_eflags(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u32 eflags)
{
    x86_core_base_cpu_debug_register_patch patch = {0};

    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
    patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = eflags;
    return x86_core_base_machine_debug_patch_registers(state->machine, &patch) ==
        LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_install_handler(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 vector, lib_u8 type)
{
    static const lib_u8 hlt[] = {0xf4u};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, vector, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER,
        0x0008u, type, 0u, LIB_TRUE) && ibmpc_hardware_test_board_base_composition_support_protected_16_write(state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER, hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_outer_nmi(x86_core_base_cpu_profile profile,
    lib_i32 tss32, lib_u8 type)
{
    static const lib_u8 nop[] = {0x90u};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    ibmpc_hardware_board_at_planar_parity_observation parity = {0};
    lib_u16 frame[5u] = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_prepare_with_planar_parity(&state,
        profile, LIB_TRUE, LIB_FALSE) || !ibmpc_hardware_test_board_base_composition_support_protected_16_enter_user_with_tss(&state,
        profile, tss32);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_handler(&state, 0x02u, type) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE +
                0x0100u, nop, sizeof(nop)) || !ibmpc_hardware_test_board_base_composition_s47_patch_eflags(&state,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) ||
            ibmpc_hardware_board_base_report_planar_parity_fault(state.board) !=
                LIB_STATUS_OK || ibmpc_hardware_board_base_get_planar_parity_observation(
                state.board, &parity) != LIB_STATUS_OK || !parity.nmi_signaled ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){32u,0u},
                &result) != LIB_STATUS_OK || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.cs.dpl != 0u ||
            snapshot.ss.selector != 0x0010u || snapshot.ss.dpl != 0u ||
            snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER + 1u || snapshot.esp !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - sizeof(frame) ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) == 0u ||
            ((snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) != 0u) !=
                (type == IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_read(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP -
                sizeof(frame), frame, sizeof(frame)) || frame[0] != 0x0101u ||
            frame[1] != 0x001bu || frame[2] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) || frame[3] != 0x7000u || frame[4] != 0x0023u;
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 types[] = {
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16
    };
    lib_size profile;
    lib_size type;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (type = 0u; type < sizeof(types) / sizeof(types[0]); ++type) {
            if (!ibmpc_hardware_test_board_base_composition_s47_outer_nmi(profiles[profile], LIB_FALSE, types[type]))
                return 1;
            if (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80386 &&
                !ibmpc_hardware_test_board_base_composition_s47_outer_nmi(profiles[profile], LIB_TRUE, types[type]))
                return 2;
        }
    }
    lib_c_printf("PROTECTED-16-OUTER:OK\n");
    return 0;
}
