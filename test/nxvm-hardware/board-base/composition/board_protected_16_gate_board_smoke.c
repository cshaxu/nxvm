#include "lib/types/file_interface.h"
#include "../board_board_fixture_interface.h"
#include "support/protected_16_bootstrap_fixture.h"
#define NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR 0x30u
#define NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER 0x0100u

static lib_i32 nxvm_hardware_test_board_base_composition_s47_patch_register(nxvm_hardware_test_board_base_composition_support_protected_16_machine *state,
    x86_core_base_cpu_debug_register register_id, lib_u32 value)
{
    x86_core_base_cpu_debug_register_patch patch = {0};

    patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(register_id);
    patch.values[register_id] = value;
    return x86_core_base_machine_debug_patch_registers(state->machine, &patch) ==
        LIB_STATUS_OK;
}

static lib_i32 nxvm_hardware_test_board_base_composition_s47_install_gate(nxvm_hardware_test_board_base_composition_support_protected_16_machine *state,
    lib_u8 vector, lib_u8 type, lib_u8 present)
{
    static const lib_u8 hlt[] = {0xf4u};

    return nxvm_hardware_test_board_base_composition_support_protected_16_install_gate(state, vector, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER,
        0x0008u, type, 0u, present) &&
        nxvm_hardware_test_board_base_composition_support_protected_16_write(state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE + NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER,
            hlt, sizeof(hlt));
}

static lib_i32 nxvm_hardware_test_board_base_composition_s47_gate_entry(x86_core_base_cpu_profile profile, lib_u8 type)
{
    static const lib_u8 interrupt[] = {0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    nxvm_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    lib_u16 frame[3u] = {0};
    lib_i32 failed = !NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile);

    if (!failed) {
        failed = !nxvm_hardware_test_board_base_composition_s47_install_gate(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR, type, LIB_TRUE) ||
            !nxvm_hardware_test_board_base_composition_support_protected_16_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE,
                interrupt, sizeof(interrupt)) || !nxvm_hardware_test_board_base_composition_s47_patch_register(&state,
                X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF) || x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){32u,0u}, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            !nxvm_hardware_test_board_base_composition_support_protected_16_snapshot(&state, &snapshot) ||
            snapshot.eip != NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_HANDLER + 1u ||
            snapshot.esp != NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP - sizeof(frame) ||
            !nxvm_hardware_test_board_base_composition_support_protected_16_read(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_STACK_TOP -
                sizeof(frame), frame, sizeof(frame)) || frame[0] != 2u ||
            frame[1] != 0x0008u || frame[2] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF);
    }
    if (failed) {
        lib_c_printf("profile=%u type=%u reason=%u ip=%08x sp=%08x frame=%04x/%04x/%04x\n",
            profile, type, result.reason, snapshot.eip, snapshot.esp,
            frame[0], frame[1], frame[2]);
    }
    nxvm_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_composition_s47_rejected_encoding(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_size code_bytes)
{
    nxvm_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    lib_i32 failed = !NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile);

    if (!failed) {
        failed = !nxvm_hardware_test_board_base_composition_support_protected_16_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE,
            code, code_bytes) || !nxvm_hardware_test_board_base_machine_fixture_shutdown_wait(
            x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){8u,0u},
                &result), &result);
    }
    nxvm_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_composition_s47_not_present_gate(void)
{
    static const lib_u8 interrupt[] = {0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    nxvm_hardware_test_board_base_composition_support_protected_16_machine state;
    x86_core_base_machine_run_result result = {0};
    lib_i32 failed = !NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state,
        X86_CORE_BASE_CPU_PROFILE_80386);

    if (!failed) {
        failed = !nxvm_hardware_test_board_base_composition_s47_install_gate(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR,
            NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16, LIB_FALSE) ||
            !nxvm_hardware_test_board_base_composition_support_protected_16_write(&state, NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_CODE_BASE,
                interrupt, sizeof(interrupt)) || !nxvm_hardware_test_board_base_machine_fixture_shutdown_wait(
                x86_core_base_machine_run(state.machine, (x86_core_base_machine_run_budget){8u,0u},
                    &result), &result);
    }
    nxvm_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return !failed;
}

static lib_i32 nxvm_hardware_test_board_base_composition_s47_outer_entry(x86_core_base_cpu_profile profile)
{
    nxvm_hardware_test_board_base_composition_support_protected_16_machine state;
    lib_i32 passed = NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_PREPARE(&state, profile) &&
        NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_16_ENTER_USER(&state, profile);

    nxvm_hardware_test_board_base_composition_support_protected_16_destroy(&state);
    return passed;
}

int main(void)
{
    static const lib_u8 prefix66[] = {0x66u,0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    static const lib_u8 prefix67[] = {0x67u,0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};
    static const lib_u8 lock[] = {0xf0u,0xcdu,NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_S47_VECTOR};

    if (!nxvm_hardware_test_board_base_composition_s47_gate_entry(X86_CORE_BASE_CPU_PROFILE_80286,
            NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 1;
    if (!nxvm_hardware_test_board_base_composition_s47_gate_entry(X86_CORE_BASE_CPU_PROFILE_80286,
            NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 2;
    if (!nxvm_hardware_test_board_base_composition_s47_gate_entry(X86_CORE_BASE_CPU_PROFILE_80386,
            NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_INTERRUPT_GATE_16)) return 3;
    if (!nxvm_hardware_test_board_base_composition_s47_gate_entry(X86_CORE_BASE_CPU_PROFILE_80386,
            NXVM_HARDWARE_TEST_BOARD_BASE_COMPOSITION_SUPPORT_PROTECTED_TRAP_GATE_16)) return 4;
    if (!nxvm_hardware_test_board_base_composition_s47_outer_entry(X86_CORE_BASE_CPU_PROFILE_80286)) return 5;
    if (!nxvm_hardware_test_board_base_composition_s47_outer_entry(X86_CORE_BASE_CPU_PROFILE_80386)) return 6;
    if (!nxvm_hardware_test_board_base_composition_s47_rejected_encoding(X86_CORE_BASE_CPU_PROFILE_80286, prefix66,
            sizeof(prefix66))) return 7;
    if (!nxvm_hardware_test_board_base_composition_s47_rejected_encoding(X86_CORE_BASE_CPU_PROFILE_80286, prefix67,
            sizeof(prefix67))) return 8;
    if (!nxvm_hardware_test_board_base_composition_s47_rejected_encoding(X86_CORE_BASE_CPU_PROFILE_80386, lock,
            sizeof(lock))) return 9;
    if (!nxvm_hardware_test_board_base_composition_s47_not_present_gate()) return 10;
    lib_c_printf("PROTECTED-16-GATE:OK\n");
    return 0;
}
