#include "lib/types/file_interface.h"
#include "support/protected_16_bootstrap_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR 0x30u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER 0x0300u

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
    lib_u8 vector, lib_u8 type, lib_u8 dpl, lib_u16 offset)
{
    static const lib_u8 hlt[] = {0xf4u};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, vector, offset, 0x0008u,
        type, dpl, LIB_TRUE) && ibmpc_hardware_test_board_base_composition_support_protected_16_write(state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + offset, hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_outer_software(x86_core_base_cpu_profile profile,
    lib_u8 type)
{
    static const lib_u8 interrupt[] = {0xcdu,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    lib_u16 frame[5u] = {0};
    lib_status run_status = LIB_STATUS_OK;
    lib_i32 failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile) ||
        !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_ENTER_USER(&state, profile);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_handler(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR, type, 3u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER) || !ibmpc_hardware_test_board_base_composition_s47_patch_eflags(&state,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + 0x0100u,
                interrupt, sizeof(interrupt)) || (run_status = x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){32u,0u}, &result)) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || diagnostic.first_fault.valid ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.cs.dpl != 0u ||
            snapshot.ss.selector != 0x0010u || snapshot.ss.dpl != 0u ||
            snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER + 1u || snapshot.esp !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - sizeof(frame) ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF) == 0u ||
            (snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF) != 0u ||
            ((snapshot.eflags & X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) != 0u) !=
                (type == IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_read(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP -
                sizeof(frame), frame, sizeof(frame)) || frame[0] != 0x0102u ||
            frame[1] != 0x001bu || frame[2] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF) || frame[3] != 0x7000u ||
            frame[4] != 0x0023u;
    }
    if (failed) {
        lib_c_printf("outer profile=%u status=%u reason=%u first=%u/%08x cs=%04x ss=%04x ip=%08x sp=%08x frame=%04x/%04x/%04x/%04x/%04x\n",
        profile, run_status, result.reason, diagnostic.first_fault.valid,
        diagnostic.first_fault.exception_mask, snapshot.cs.selector,
        snapshot.ss.selector, snapshot.eip, snapshot.esp, frame[0], frame[1],
        frame[2], frame[3], frame[4]);
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_outer_dpl_rejection(x86_core_base_cpu_profile profile)
{
    static const lib_u8 interrupt[] = {0xcdu,IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile) ||
        !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_ENTER_USER(&state, profile);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_handler(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16, 0u, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER) ||
            !ibmpc_hardware_test_board_base_composition_s47_install_handler(&state, 0x0du,
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16, 0u, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER + 0x0010u) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + 0x0100u,
                interrupt, sizeof(interrupt)) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){32u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.eip !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER + 0x0010u;
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

/* The board is the only producer of this NMI.  The CPU test never reaches
 * into a CPU or PIC object to synthesize a delivery condition. */
static lib_i32 ibmpc_hardware_test_board_base_composition_s47_outer_nmi(x86_core_base_cpu_profile profile, lib_u8 type)
{
    static const lib_u8 nop[] = {0x90u};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    ibmpc_hardware_board_at_planar_parity_observation parity = {0};
    lib_u16 frame[5u] = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_support_protected_16_prepare_with_planar_parity(&state,
        profile, LIB_TRUE, LIB_FALSE) ||
        !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_ENTER_USER(&state, profile);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_handler(&state, 0x02u, type, 0u,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER) || !ibmpc_hardware_test_board_base_composition_s47_patch_eflags(&state,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + 0x0100u,
                nop, sizeof(nop));
    }
    if (!failed) {
        failed = ibmpc_hardware_board_base_report_planar_parity_fault(state.board) !=
            LIB_STATUS_OK || ibmpc_hardware_board_base_get_planar_parity_observation(
            state.board, &parity) != LIB_STATUS_OK || !parity.nmi_signaled;
    }
    if (!failed) {
        failed = x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){32u,0u},
            &result) != LIB_STATUS_OK || result.reason !=
            X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.ss.selector != 0x0010u ||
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
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_software(X86_CORE_BASE_CPU_PROFILE_80286,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 1;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_software(X86_CORE_BASE_CPU_PROFILE_80286,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 2;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_software(X86_CORE_BASE_CPU_PROFILE_80386,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 3;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_software(X86_CORE_BASE_CPU_PROFILE_80386,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 4;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_dpl_rejection(X86_CORE_BASE_CPU_PROFILE_80286)) return 5;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_dpl_rejection(X86_CORE_BASE_CPU_PROFILE_80386)) return 6;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_nmi(X86_CORE_BASE_CPU_PROFILE_80286,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 7;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_nmi(X86_CORE_BASE_CPU_PROFILE_80286,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 8;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_nmi(X86_CORE_BASE_CPU_PROFILE_80386,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 9;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_nmi(X86_CORE_BASE_CPU_PROFILE_80386,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 10;
    lib_c_printf("PROTECTED-16-EXTERNAL:OK\n");
    return 0;
}
