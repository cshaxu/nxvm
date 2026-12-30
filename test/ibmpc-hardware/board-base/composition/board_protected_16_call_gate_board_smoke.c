#include "lib/types/file_interface.h"
#include "support/protected_16_bootstrap_fixture.h"
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GATE_SELECTOR 0x0033u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET 0x0320u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GP_HANDLER 0x0340u

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_install_interrupt_gate(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 vector, lib_u16 offset)
{
    static const lib_u8 hlt[] = {0xf4u};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, vector, offset, 0x0008u,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16, 0u, LIB_TRUE) &&
        ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + offset,
            hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_install_call_gate(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 dpl, lib_u8 parameter_count)
{
    lib_u8 descriptor[8u] = {0};
    static const lib_u8 hlt[] = {0xf4u};

    descriptor[0] = (lib_u8)IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET;
    descriptor[1] = (lib_u8)(IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET >> 8u);
    descriptor[2] = 0x08u;
    descriptor[4] = parameter_count;
    descriptor[5] = (lib_u8)(0x80u | (dpl << 5u) |
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_CALL_GATE_16);
    return ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_GDT_BASE + 48u,
        descriptor, sizeof(descriptor)) && ibmpc_hardware_test_board_base_composition_support_protected_16_write(state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET, hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_write_call(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u16 selector)
{
    const lib_u8 call[] = {0x9au,(lib_u8)IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET,
        (lib_u8)(IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET >> 8u),(lib_u8)selector,
        (lib_u8)(selector >> 8u)};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE +
        0x0100u, call, sizeof(call));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_outer_success(x86_core_base_cpu_profile profile,
    lib_i32 tss32)
{
    static const lib_u16 parameters[] = {0x1234u,0xabcdu};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u16 frame[6u] = {0};
    lib_i32 failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile) ||
        !ibmpc_hardware_test_board_base_composition_support_protected_16_enter_user_with_tss(&state, profile, tss32);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_call_gate(&state, 3u, 2u) ||
            !ibmpc_hardware_test_board_base_composition_s47_write_call(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GATE_SELECTOR) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x7000u, parameters,
                sizeof(parameters)) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){32u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.cs.dpl != 0u ||
            snapshot.ss.selector != 0x0010u || snapshot.ss.dpl != 0u ||
            snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET + 1u || snapshot.esp !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - sizeof(frame) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_read(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP -
                sizeof(frame), frame, sizeof(frame)) || frame[0] != 0x0105u ||
            frame[1] != 0x001bu || frame[2] != parameters[0] ||
            frame[3] != parameters[1] || frame[4] != 0x7000u ||
            frame[5] != 0x0023u;
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_same_cpl(void)
{
    const lib_u8 call[] = {0x9au,(lib_u8)IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET,
        (lib_u8)(IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET >> 8u),0x30u,0u};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u16 frame[2u] = {0};
    lib_i32 failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state,
        X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_call_gate(&state, 0u, 2u) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE,
                call, sizeof(call)) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){32u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.ss.selector != 0x0010u ||
            snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_TARGET + 1u || snapshot.esp !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - sizeof(frame) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_read(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP -
                sizeof(frame), frame, sizeof(frame)) || frame[0] != 5u ||
            frame[1] != 0x0008u;
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s47_dpl_rejection(void)
{
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_i32 failed = !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state,
        X86_CORE_BASE_CPU_PROFILE_80386) || !IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_ENTER_USER(&state,
        X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s47_install_call_gate(&state, 0u, 2u) ||
            !ibmpc_hardware_test_board_base_composition_s47_write_call(&state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GATE_SELECTOR) ||
            !ibmpc_hardware_test_board_base_composition_s47_install_interrupt_gate(&state, 0x0du, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GP_HANDLER) ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){32u,0u},
                &result) != LIB_STATUS_OK || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.eip !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_GP_HANDLER;
    }
    if (failed) {
        lib_c_printf("dpl reason=%u last=%u/%08x cs=%04x ss=%04x ip=%08x\n",
            result.reason, diagnostic.last_delivered_exception.valid,
            diagnostic.last_delivered_exception.exception_mask, snapshot.cs.selector,
            snapshot.ss.selector, snapshot.eip);
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_success(X86_CORE_BASE_CPU_PROFILE_80286, LIB_FALSE)) return 1;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_success(X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE)) return 2;
    if (!ibmpc_hardware_test_board_base_composition_s47_outer_success(X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE)) return 3;
    if (!ibmpc_hardware_test_board_base_composition_s47_same_cpl()) return 4;
    if (!ibmpc_hardware_test_board_base_composition_s47_dpl_rejection()) return 5;
    lib_c_printf("PROTECTED-16-CALL-GATE:OK\n");
    return 0;
}
