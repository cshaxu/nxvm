#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../board_board_fixture_interface.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_CODE_OFFSET 0x0200u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_HANDLER_OFFSET 0x0100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_STACK_OFFSET 0x8000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_GP_VECTOR 0x0du

typedef struct ibmpc_hardware_test_board_base_composition_real_final_machine {
    x86_core_base_machine_context *machine;
    lib_status reset_status;
} ibmpc_hardware_test_board_base_composition_real_final_machine;

static lib_status ibmpc_hardware_test_board_base_composition_real_final_set_entry(x86_core_base_machine_context *machine)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0500u}
    };
    return x86_core_base_machine_debug_patch_registers(machine, &entry);
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_final_prepare(ibmpc_hardware_test_board_base_composition_real_final_machine *state,
    lib_u16 idtr_limit)
{
    static const lib_u8 program[] = { 0xa1u, 0xffu, 0xffu };
    static const lib_u8 handler[] = { 0xf4u };
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u16 handler_offset = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_HANDLER_OFFSET;
    const lib_u16 handler_segment = 0u;
    const lib_u8 lidt[] = {0x0fu, 0x01u, 0x1eu, 0x00u, 0x06u};
    const lib_u8 idt_pointer[] = {
        (lib_u8)idtr_limit, (lib_u8)(idtr_limit >> 8u), 0u, 0u, 0u, 0u
    };
    x86_core_base_machine_run_result setup;
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS),
        .values = {
            [X86_CORE_BASE_CPU_DEBUG_EIP] = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_CODE_OFFSET,
            [X86_CORE_BASE_CPU_DEBUG_ESP] = IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_STACK_OFFSET,
            [X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF
        }
    };

    if (state == LIB_NULL)
        return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (!ibmpc_hardware_test_board_base_machine_fixture_create_bind_freeze_reset(&config,
            LIB_NULL, LIB_NULL, &state->machine, LIB_NULL) ||
        (state->reset_status = ibmpc_hardware_test_board_base_composition_real_final_set_entry(state->machine)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x0500u, lidt,
            sizeof(lidt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, 0x0600u, idt_pointer,
            sizeof(idt_pointer)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(state->machine, (x86_core_base_machine_run_budget){1u, 0u},
            &setup) != LIB_STATUS_OK || setup.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_CODE_OFFSET,
            program, sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_GP_VECTOR * 4u, &handler_offset,
            sizeof(handler_offset)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine,
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_GP_VECTOR * 4u + 2u, &handler_segment,
            sizeof(handler_segment)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(state->machine, IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_HANDLER_OFFSET,
            handler, sizeof(handler)) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_final_test_gp_delivery(void)
{
    ibmpc_hardware_test_board_base_composition_real_final_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result = {0};
    lib_u16 frame[3] = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_real_final_prepare(&state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_GP_VECTOR * 4u + 3u);

    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            before.eflags !=
            (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF) ||
            x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_GP)) != 0u) || after.eip !=
            IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_HANDLER_OFFSET || after.esp !=
            ((before.esp & 0xffff0000u) |
                (lib_u16)(before.esp - 6u)) ||
            after.eflags != (before.eflags &
                ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) ||
            x86_core_base_machine_debug_read_linear(state.machine,
                after.ss.base + (lib_u16)after.esp, frame, sizeof(frame)) !=
            LIB_STATUS_OK || frame[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_CODE_OFFSET ||
            frame[1] != before.cs.selector || frame[2] !=
            (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x02u);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_final_test_gp_delivery_failure(void)
{
    ibmpc_hardware_test_board_base_composition_real_final_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_machine_run_result result = {0};
    lib_u16 frame[3] = {0u, 0u, 0u};
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_real_final_prepare(&state,
        IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_GP_VECTOR * 4u - 1u);
    const lib_u16 df_vector[] = {0x0180u, 0u};
    const lib_u8 hlt = 0xf4u;

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 8u * 4u,
                df_vector, sizeof(df_vector)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x0180u, &hlt,
                sizeof(hlt)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK ||
            x86_core_base_machine_run(state.machine,
                (x86_core_base_machine_run_budget){ 1u, 0u }, &result) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            diagnostic.last_delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_DF ||
            diagnostic.last_delivered_exception.exception_code != 0u ||
            after.eip != 0x0180u || after.esp != before.esp - 6u ||
            result.executed != 0u || result.ticks != 0u ||
            after.eflags != (before.eflags &
                ~(X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF)) ||
            x86_core_base_machine_debug_read_linear(state.machine,
                after.ss.base + (lib_u16)after.esp, frame, sizeof(frame)) !=
                LIB_STATUS_OK || frame[0] != IBMPC_HARDWARE_TEST_BOARD_BASE_COMPOSITION_REAL_FINAL_CODE_OFFSET ||
            frame[1] != before.cs.selector || frame[2] !=
                (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x02u);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_real_final_test_shutdown_wait(void)
{
    ibmpc_hardware_test_board_base_composition_real_final_machine state;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_debug_cpu_snapshot before = {0}, after = {0};
    lib_i32 failed = !ibmpc_hardware_test_board_base_composition_real_final_prepare(&state, 0u);

    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        for (lib_u8 round = 0u; round < 2u && !failed; ++round) {
            failed |= x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                result.executed != 0u || result.ticks != 0u ||
                x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                after.eip != before.eip || after.esp != before.esp ||
                after.eflags != before.eflags;
        }
        if (!failed) {
            x86_core_base_machine_signal_processor_reset(state.machine);
            failed |= x86_core_base_machine_run(state.machine,
                    (x86_core_base_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED;
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_composition_real_final_test_gp_delivery() ||
        !ibmpc_hardware_test_board_base_composition_real_final_test_gp_delivery_failure() || !ibmpc_hardware_test_board_base_composition_real_final_test_shutdown_wait())
        return 1;
    lib_c_printf("REAL-EXCEPTION-FINAL:OK\n");
    return 0;
}
