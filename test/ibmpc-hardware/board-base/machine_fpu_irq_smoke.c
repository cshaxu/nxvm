#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "pic_fixture.h"
#include "board_board_fixture_interface.h"
#include "composition/debug_fixture.h"

typedef struct ibmpc_hardware_test_board_base_fpu_interface_machine {
    x86_core_base_machine_context *machine;
    ibmpc_hardware_board_base_state *board;
} ibmpc_hardware_test_board_base_fpu_interface_machine;

static lib_i32 ibmpc_hardware_test_board_base_fpu_interface_prepare(x86_core_base_cpu_profile profile,
    x86_core_base_fpu_profile fpu_profile, ibmpc_hardware_test_board_base_fpu_interface_machine *state)
{
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = profile, .fpu_profile = fpu_profile
    };
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {0}
    };
    lib_memory_set(state, 0, sizeof(*state));
    return ibmpc_hardware_test_board_base_machine_fixture_create_bind_freeze_reset(&config, LIB_NULL,
        LIB_NULL, &state->machine, &state->board) &&
        x86_core_base_machine_debug_patch_registers(state->machine, &entry) == LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_fpu_interface_irq(const lib_u8 *instruction,
    lib_size instruction_size)
{
    static const lib_u8 hlt = 0xf4u;
    const lib_u16 offset = 0x0100u;
    const lib_u16 segment = 0u;
    ibmpc_hardware_test_board_base_fpu_interface_machine state = {0};
    ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u8 code[8] = { 0u };
    lib_u16 frame_ip = 0u;
    lib_i32 failed = instruction_size >= sizeof(code) ||
        !ibmpc_hardware_test_board_base_fpu_interface_prepare(X86_CORE_BASE_CPU_PROFILE_80386,
            X86_CORE_BASE_FPU_PROFILE_NONE, &state);

    if (!failed) {
        lib_memory_copy(code, instruction, instruction_size);
        code[instruction_size] = 0x90u;
        failed |= x86_core_base_machine_memory_write(state.machine, 0u, code,
            instruction_size + 1u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0x80u, &offset,
            sizeof(offset)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, 0x82u, &segment,
            sizeof(segment)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_write(state.machine, offset, &hlt,
            sizeof(hlt)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_composition_machine_fixture_write_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
            ibmpc_hardware_test_board_base_composition_machine_fixture_read_register(state.machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS) | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        lib_memory_set(&irq, 0, sizeof(irq));
        ibmpc_hardware_test_board_base_pic_program_vector(state.board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&irq, state.board->shared_pic_master,
            state.board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed |= x86_core_base_machine_run(state.machine,
            (x86_core_base_machine_run_budget){ 2u, 0u }, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= after.eip != offset + 1u || frame_ip != 0u ||
            x86_core_base_machine_memory_read(state.machine,
                after.ss.base + (lib_u16)after.esp,
                (void *)lib_pointer_to_uptr(&(frame_ip)), sizeof(frame_ip)) != LIB_STATUS_OK ||
            frame_ip != instruction_size || after.eax != before.eax ||
            after.ebx != before.ebx || after.ecx != before.ecx ||
            after.edx != before.edx || after.ebp != before.ebp ||
            after.esi != before.esi || after.edi != before.edi ||
            !(((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u) || (((ibmpc_hardware_test_board_base_pic_read(state.board->shared_pic_master, 0x0au)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u))) != 0u);
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

int main(void)
{
    const lib_u8 wait[] = {0x9bu};
    const lib_u8 fninit[] = {0xdbu,0xe3u};
    if (!ibmpc_hardware_test_board_base_fpu_interface_irq(wait, sizeof(wait)) ||
        !ibmpc_hardware_test_board_base_fpu_interface_irq(fninit, sizeof(fninit))) return 1;
    lib_c_printf("%s\n", "FPU WAIT/ESC Board IRQ retirement: PASS");
    return 0;
}
