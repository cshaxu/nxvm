#include "lib/types/file_interface.h"
#include "pic_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "board_board_fixture_interface.h"
#include "ibmpc-hardware/board-base/pic_bus_interface.h"
#include "x86-core-base/machine/debug_interface.h"
static lib_i32 ibmpc_hardware_test_board_base_sign_extend_test_irq(void)
{
    static const lib_u8 opcodes[] = {0x98u, 0x99u};
    static const lib_u8 hlt = 0xf4u;
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    lib_u8 opcode;

    for (opcode = 0u; opcode < sizeof(opcodes); ++opcode) {
        x86_core_base_machine_context *machine = LIB_NULL;
        ibmpc_hardware_board_base_state *board = LIB_NULL;
        ibmpc_hardware_board_base_pic_irq_source *source = LIB_NULL;
        x86_core_base_machine_run_result result = {0};
        x86_core_base_cpu_debug_cpu_snapshot after = {0};
        x86_core_base_cpu_debug_register_patch patch = {0};
        const lib_u8 code[] = {opcodes[opcode], 0x90u};
        lib_u16 offset = 0x0100u, segment = 0u, frame = 0u;
        lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK ||
            x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

        if (!failed) {
            patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBX) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EBP) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESI) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
                X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
            patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = opcodes[opcode] == 0x98u ?
                0xaabb0080u : 0xaabb8000u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11223344u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EDX] = 0x55660000u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EBX] = 0x778899aau;
            patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0xbbbb8000u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EBP] = 0xccccddddu;
            patch.values[X86_CORE_BASE_CPU_DEBUG_ESI] = 0xeeeeffffu;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0x10203040u;
            patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
            failed |= x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0u, code, sizeof(code)) !=
                    LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x80u, &offset,
                    sizeof(offset)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x82u, &segment,
                    sizeof(segment)) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_write(machine, 0x100u, &hlt,
                    sizeof(hlt)) != LIB_STATUS_OK;
        }
        if (!failed) {
            ibmpc_hardware_test_board_base_pic_program_vector(board->shared_pic_master, 0x20u);
            ibmpc_hardware_test_board_base_pic_bind_source(&source,
                board->shared_pic_master, board->shared_pic_slave, 0u);
            ibmpc_hardware_board_base_pic_irq_source_assert(source);
            failed |= x86_core_base_machine_run(machine,
                    (x86_core_base_machine_run_budget){2u, 0u}, &result) != LIB_STATUS_OK ||
                result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
                x86_core_base_machine_memory_read(machine,
                    after.ss.base + (lib_u16)after.esp, &frame,
                    sizeof(frame)) != LIB_STATUS_OK ||
                after.eip != 0x101u || frame != 1u ||
                after.eax != (opcodes[opcode] == 0x98u ?
                    0xaabbff80u : 0xaabb8000u) ||
                after.edx != (opcodes[opcode] == 0x99u ?
                    0x5566ffffu : 0x55660000u) ||
                !(((ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0bu)) & (IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u))) != 0u);
            ibmpc_hardware_board_base_pic_irq_source_deassert(source);
        }
        x86_core_base_machine_destroy(machine);
        if (failed) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_sign_extend_test_irq()) return 1;
    lib_c_printf("SIGN-EXTEND:OK\n");
    lib_c_printf("SIGN-EXTEND-PROFILES:OK\n");
    return 0;
}
