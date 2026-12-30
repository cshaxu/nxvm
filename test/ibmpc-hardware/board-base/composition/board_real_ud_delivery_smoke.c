#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../board_board_fixture_interface.h"

/* REAL_UD_DELIVERY_CONTRACT: this owner proves the shared real #UD path. */

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_CODE_OFFSET 0x0200u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_HANDLER_OFFSET 0x0100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_STACK_OFFSET 0x8000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_VECTOR 0x06u

typedef struct ibmpc_hardware_test_board_base_composition_real_ud_machine {
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_composition_real_ud_machine;

typedef struct ibmpc_hardware_test_board_base_composition_real_ud_case {
    const lib_u8 *program;
    lib_size bytes;
    x86_core_base_cpu_profile profile;
} ibmpc_hardware_test_board_base_composition_real_ud_case;

static lib_i32 ibmpc_hardware_test_board_base_composition_real_ud_prepare(ibmpc_hardware_test_board_base_composition_real_ud_machine *state,
    const ibmpc_hardware_test_board_base_composition_real_ud_case *test_case, lib_u16 idtr_limit)
{
    static const lib_u8 handler[] = { 0x40u, 0xf4u };
    ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u16 handler_offset = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_HANDLER_OFFSET;
    const lib_u16 handler_segment = 0u;
    static const lib_u8 load_idtr[] = { 0x0fu, 0x01u, 0x1eu, 0x00u, 0x04u };
    const lib_u8 idtr[] = { (lib_u8)idtr_limit, (lib_u8)(idtr_limit >> 8u),
        0u, 0u, 0u, 0u };
    const x86_core_base_cpu_debug_register_patch setup = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0300u }
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_CODE_OFFSET,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_STACK_OFFSET,
            [X86_CORE_BASE_CPU_DEBUG_EAX] = 0x12340000u,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF }
    };
    x86_core_base_machine_run_result result;

    if (state == LIB_NULL || test_case == LIB_NULL) return 0;
    config.cpu_profile = test_case->profile;
    lib_memory_set(state, 0, sizeof(*state));
    if (ibmpc_hardware_board_base_create(&config, &state->machine, LIB_NULL) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine, &setup) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x0300u, load_idtr,
            sizeof(load_idtr)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x0400u, idtr,
            sizeof(idtr)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){1u, 0u},
            &result) != LIB_STATUS_OK || result.executed != 1u ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_CODE_OFFSET,
            test_case->program, test_case->bytes) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_VECTOR * 4u,
            &handler_offset, sizeof(handler_offset)) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_VECTOR * 4u + 2u,
            &handler_segment, sizeof(handler_segment)) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_HANDLER_OFFSET,
            handler, sizeof(handler)) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_ud_test_delivery_case(const ibmpc_hardware_test_board_base_composition_real_ud_case *test_case)
{
    ibmpc_hardware_test_board_base_composition_real_ud_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u16 frame[3] = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_real_ud_prepare(&state, test_case,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_VECTOR * 4u + 3u);

    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_UD)) != 0u) || after.eip !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_HANDLER_OFFSET || after.esp !=
            ((before.esp & 0xffff0000u) |
                (lib_u16)(before.esp - 6u)) ||
            after.eflags != (before.eflags &
                ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) ||
            x86_core_base_machine_debug_read_linear(state.machine,
                after.ss.base + (lib_u16)after.esp,
                frame, sizeof(frame)) != LIB_STATUS_OK || frame[0] !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_CODE_OFFSET || frame[1] != before.cs.selector ||
            frame[2] != (lib_u16)((before.eflags &
                0x00037fd5u) | 0x02u);
    }
    if (!failed) {
        failed |= x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            after.eip != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_HANDLER_OFFSET + 2u ||
            after.eax != before.eax + 1u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_ud_test_delivery(void)
{
    static const lib_u8 primary[] = { 0xf1u };
    static const lib_u8 escape[] = { 0x0fu, 0xffu };
    static const lib_u8 operand[] = { 0x62u, 0xc0u };
    static const lib_u8 profile[] = { 0x66u, 0x90u };
    static const lib_u8 lock[] = { 0xf0u, 0x90u };
    static const ibmpc_hardware_test_board_base_composition_real_ud_case cases[] = {
        { primary, sizeof(primary), X86_CORE_BASE_CPU_PROFILE_80386 },
        { escape, sizeof(escape), X86_CORE_BASE_CPU_PROFILE_80386 },
        { operand, sizeof(operand), X86_CORE_BASE_CPU_PROFILE_80386 },
        { profile, sizeof(profile), X86_CORE_BASE_CPU_PROFILE_80286 },
        { lock, sizeof(lock), X86_CORE_BASE_CPU_PROFILE_80386 }
    };
    lib_size index;

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
        if (!ibmpc_hardware_test_board_base_composition_real_ud_test_delivery_case(&cases[index])) return 0;
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_ud_test_delivery_failure(void)
{
    static const lib_u8 program[] = { 0xf1u };
    const ibmpc_hardware_test_board_base_composition_real_ud_case test_case = {
        program, sizeof(program), X86_CORE_BASE_CPU_PROFILE_80386
    };
    ibmpc_hardware_test_board_base_composition_real_ud_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_real_ud_prepare(&state, &test_case,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_UD_VECTOR * 4u - 1u);

    if (!failed) {
        failed |= x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
            X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u, 0u }, &result), &result) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            after.eip !=
            before.eip || after.esp != before.esp ||
            after.eax != before.eax || after.eflags !=
            before.eflags || lib_memory_compare(&after.cs, &before.cs,
                sizeof(after.cs)) != 0 || lib_memory_compare(&after.ss,
                &before.ss, sizeof(after.ss)) != 0;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_composition_real_ud_test_delivery() || !ibmpc_hardware_test_board_base_composition_real_ud_test_delivery_failure()) return 1;
    lib_c_printf("REAL-UD-DELIVERY:OK\n");
    return 0;
}
