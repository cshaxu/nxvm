#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../board_board_fixture_interface.h"

typedef struct ibmpc_hardware_test_board_base_composition_fpu_escape_machine {
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_composition_fpu_escape_machine;

static lib_i32 ibmpc_hardware_test_board_base_composition_prepare_machine(x86_core_base_fpu_profile fpu_profile,
    lib_u32 cr0, ibmpc_hardware_test_board_base_composition_fpu_escape_machine *state)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = fpu_profile
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CR0] = cr0}
    };
    if (state == LIB_NULL) return 1;
    lib_memory_set(state, 0, sizeof(*state));
    if (ibmpc_hardware_board_base_create(&config, &state->machine, LIB_NULL) != LIB_STATUS_OK) return 1;
    if (!ibmpc_hardware_test_board_base_machine_fixture_bind_freeze_reset(state->machine,
            LIB_NULL, LIB_NULL) ||
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 1;
    }
    return 0;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_run_case(const lib_u8 *program, lib_size program_size,
    x86_core_base_fpu_profile fpu_profile, lib_u32 cr0, lib_u32 expected_exception,
    lib_u32 expected_eip)
{
    ibmpc_hardware_test_board_base_composition_fpu_escape_machine state;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_state cpu;
    lib_i32 failed = ibmpc_hardware_test_board_base_composition_prepare_machine(fpu_profile, cr0, &state);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, program,
            program_size) != LIB_STATUS_OK;
        if (expected_exception != 0u) {
            failed |= x86_core_base_machine_run(state.machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR;
        } else {
            failed |= x86_core_base_machine_run(state.machine, budget, &result) != LIB_STATUS_OK;
        }
        failed |= x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_get_cpu_state(state.machine, &cpu) != LIB_STATUS_OK;
        if (!failed && expected_exception != 0u) {
            failed |= !diagnostic.first_fault.valid ||
                !(((diagnostic.first_fault.exception_mask) & (expected_exception)) != 0u) ||
                (((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_UD)) != 0u);
        } else if (!failed) {
            failed |= diagnostic.first_fault.valid || cpu.eip != expected_eip;
        }
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 ibmpc_hardware_test_board_base_composition_run_nm_delivery_case(const lib_u8 *program,
    lib_size program_size, lib_u32 cr0)
{
    static const lib_u8 handler[] = { 0x40u, 0xf4u };
    const lib_u16 handler_offset = 0x0100u;
    const lib_u16 handler_segment = 0u;
    ibmpc_hardware_test_board_base_composition_fpu_escape_machine state;
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    lib_u16 frame[3] = { 0u, 0u, 0u };
    lib_u32 original_eax = 0u;
    lib_i32 failed = ibmpc_hardware_test_board_base_composition_prepare_machine(X86_CORE_BASE_FPU_PROFILE_NONE, cr0, &state);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, program,
            program_size) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
            state.machine, 0x1cu, &handler_offset, sizeof(handler_offset)) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(state.machine, 0x1eu,
            &handler_segment, sizeof(handler_segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, handler_offset, handler,
            sizeof(handler)) != LIB_STATUS_OK;
    }
    if (!failed) {
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) != LIB_STATUS_OK;
        original_eax = before.eax;
        failed |= x86_core_base_machine_run(state.machine, budget, &result) !=
            LIB_STATUS_OK || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        if (!failed) failed |= diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_NM)) != 0u) || after.eip != handler_offset ||
            after.esp != ((before.esp & 0xffff0000u) |
                (lib_u16)(before.esp - 6u)) ||
            after.ss.selector != before.ss.selector ||
            after.ss.base != before.ss.base ||
            x86_core_base_machine_memory_read(state.machine,
                after.ss.base + (lib_u16)after.esp,
                (void *)lib_pointer_to_uptr(&(frame)), sizeof(frame)) != LIB_STATUS_OK ||
            frame[0] != 0u ||
            frame[1] != before.cs.selector || frame[2] !=
                (lib_u16)before.eflags;
    }
    if (!failed) {
        budget.instructions = 2u;
        failed |= x86_core_base_machine_run(state.machine, budget, &result) !=
            LIB_STATUS_OK || result.reason !=
            X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        failed |= x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
            X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
        failed |= after.eip != handler_offset + sizeof(handler) ||
            after.eax != original_eax + 1u;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 fninit[] = { 0xdbu, 0xe3u };
    static const lib_u8 memory_escape[] = { 0xd8u, 0x06u, 0x34u, 0x12u };
    static const lib_u8 fwait[] = { 0x9bu };
    lib_i32 failed = 0;

    failed |= ibmpc_hardware_test_board_base_composition_run_case(fninit, sizeof(fninit), X86_CORE_BASE_FPU_PROFILE_NONE,
        0u, 0u, 2u);
    failed |= ibmpc_hardware_test_board_base_composition_run_case(memory_escape, sizeof(memory_escape),
        X86_CORE_BASE_FPU_PROFILE_NONE, 0u, 0u, 4u);
    failed |= ibmpc_hardware_test_board_base_composition_run_nm_delivery_case(fninit, sizeof(fninit), X86_CORE_BASE_VCPU_CR0_EM);
    failed |= ibmpc_hardware_test_board_base_composition_run_case(fwait, sizeof(fwait), X86_CORE_BASE_FPU_PROFILE_NONE,
        X86_CORE_BASE_VCPU_CR0_TS, 0u, 1u);
    failed |= ibmpc_hardware_test_board_base_composition_run_nm_delivery_case(fwait, sizeof(fwait),
        X86_CORE_BASE_VCPU_CR0_TS | X86_CORE_BASE_VCPU_CR0_MP);
    failed |= ibmpc_hardware_test_board_base_composition_run_case(fninit, sizeof(fninit), X86_CORE_BASE_FPU_PROFILE_80387,
        0u, 0u, 2u);
    if (failed) return 1;
    lib_c_printf("FPU-ESC:OK\n");
    return 0;
}
