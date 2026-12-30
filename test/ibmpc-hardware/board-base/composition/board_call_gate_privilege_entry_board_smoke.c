#include "lib/types/file_interface.h"
#include "support/protected_16_bootstrap_fixture.h"
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_GATE_SELECTOR 0x0033u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET 0x0320u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_GP_HANDLER 0x0360u

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_prepare_user32(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state)
{
    return IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_32_PREPARE(state) && ibmpc_hardware_test_board_base_composition_support_protected_32_enter_user(state);
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_install_call_gate(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 access, lib_u8 parameter_count, lib_u16 target_selector)
{
    lib_u8 descriptor[8u] = {0};
    static const lib_u8 hlt[] = {0xf4u};

    descriptor[0] = (lib_u8)IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET;
    descriptor[1] = (lib_u8)(IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET >> 8u);
    descriptor[2] = (lib_u8)target_selector;
    descriptor[3] = (lib_u8)(target_selector >> 8u);
    descriptor[4] = parameter_count;
    descriptor[5] = access;
    return ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_GDT_BASE + 48u,
        descriptor, sizeof(descriptor)) && ibmpc_hardware_test_board_base_composition_support_protected_16_write(state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET, hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_write_call(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state)
{
    const lib_u8 call[] = {0x9au,(lib_u8)IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET,
        (lib_u8)(IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET >> 8u),0u,0u,0x33u,0u};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE +
        0x0100u, call, sizeof(call));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_snapshot_equal(const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->cs.selector == after->cs.selector &&
        before->ss.selector == after->ss.selector && before->eip == after->eip &&
        before->esp == after->esp && before->eflags == after->eflags;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_outer_parameter_copy(lib_u8 parameter_count)
{
    static const lib_u32 parameters[] = {0x11223344u,0x55667788u};
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u32 frame[6u] = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_s48_prepare_user32(&state);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s48_install_call_gate(&state, (lib_u8)(0x80u | (3u << 5u) |
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_CALL_GATE_32), parameter_count, 0x0008u) ||
            !ibmpc_hardware_test_board_base_composition_s48_write_call(&state) || (parameter_count != 0u &&
            !ibmpc_hardware_test_board_base_composition_support_protected_16_write(&state, 0x7000u, parameters,
                (lib_size)parameter_count * sizeof(parameters[0]))) ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){32u,0u},
                &result) != LIB_STATUS_OK || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.cs.selector != 0x0008u || snapshot.ss.selector != 0x0010u ||
            snapshot.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_TARGET + 1u || snapshot.esp !=
                IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - (lib_u32)(4u + parameter_count) * 4u ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_read(&state, snapshot.esp, frame,
                (lib_size)(4u + parameter_count) * sizeof(frame[0])) ||
            frame[0] != 0x0107u || frame[1] != 0x0000001bu ||
            frame[2u + parameter_count] != 0x7000u ||
            frame[3u + parameter_count] != 0x00000023u ||
            (parameter_count > 0u && frame[2] != parameters[0]) ||
            (parameter_count > 1u && frame[3] != parameters[1]);
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_install_gp_handler(ibmpc_hardware_test_board_base_composition_support_protected_16_machine *state)
{
    static const lib_u8 hlt[] = {0xf4u};

    return ibmpc_hardware_test_board_base_composition_support_protected_16_install_gate(state, 0x0du, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_GP_HANDLER,
        0x0008u, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_32, 0u, LIB_TRUE) &&
        ibmpc_hardware_test_board_base_composition_support_protected_16_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE +
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_GP_HANDLER, hlt, sizeof(hlt));
}

static lib_i32 ibmpc_hardware_test_board_base_composition_s48_gate_rejection(lib_u8 gate_access, lib_u8 target_access)
{
    ibmpc_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_s48_prepare_user32(&state);

    if (!failed) {
        failed = !ibmpc_hardware_test_board_base_composition_s48_install_call_gate(&state, gate_access, 0u,
            target_access != 0u ? 0x0028u : 0x0008u) ||
            !ibmpc_hardware_test_board_base_composition_s48_write_call(&state) || !ibmpc_hardware_test_board_base_composition_s48_install_gp_handler(&state) ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &before) ||
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){32u,0u},
                &result) != LIB_STATUS_OK || result.reason !=
                X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
                LIB_STATUS_OK || !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
            !ibmpc_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &after) ||
            after.cs.selector != 0x0008u || after.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S48_GP_HANDLER ||
            ibmpc_hardware_test_board_base_composition_s48_snapshot_equal(&before, &after);
    }
    ibmpc_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_composition_s48_outer_parameter_copy(0u)) return 1;
    if (!ibmpc_hardware_test_board_base_composition_s48_outer_parameter_copy(2u)) return 2;
    if (!ibmpc_hardware_test_board_base_composition_s48_gate_rejection((lib_u8)(0x80u | IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_CALL_GATE_32),
            0u)) return 3;
    if (!ibmpc_hardware_test_board_base_composition_s48_gate_rejection((lib_u8)(0x80u | (3u << 5u) |
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_CALL_GATE_16), 0u)) return 4;
    if (!ibmpc_hardware_test_board_base_composition_s48_gate_rejection((lib_u8)(0x80u | (3u << 5u) |
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_CALL_GATE_32), 0x92u)) return 5;
    lib_c_printf("CALL-GATE-PRIVILEGE-ENTRY:OK\n");
    return 0;
}
