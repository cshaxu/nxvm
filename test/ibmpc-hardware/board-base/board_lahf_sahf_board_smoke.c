#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "cpu_board_flags_protected_fixture.h"
#include "cpu_board_irq_fixture.h"

#define IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | \
    X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF)

static lib_i32 ibmpc_hardware_test_board_base_lahf_sahf_nonparticipants_same(
    const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after, lib_bool irq)
{
    return before->ecx == after->ecx && before->edx == after->edx &&
        before->ebx == after->ebx &&
        (irq || before->esp == after->esp) &&
        before->ebp == after->ebp && before->esi == after->esi &&
        before->edi == after->edi;
}

static lib_i32 ibmpc_hardware_test_board_base_lahf_sahf_test_protected(void)
{
    static const lib_u8 opcodes[] = {0x9fu,0x9eu};
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF | 0x00003000u | IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK;

    for (lib_size opcode = 0u; opcode < sizeof(opcodes); ++opcode) {
        ibmpc_hardware_test_board_base_cpu_board_flags_protected_result result = {0};
        lib_u32 eax = opcodes[opcode] == 0x9eu ?
            0xaabb00ddU : 0xaabbccddU;

        if (!ibmpc_hardware_test_board_base_cpu_board_flags_protected_run(&opcodes[opcode], 1u,
            eax, flags, &result) || result.diagnostic.first_fault.valid ||
            result.after.eip != 1u ||
            !ibmpc_hardware_test_board_base_lahf_sahf_nonparticipants_same(&result.before, &result.after,
                LIB_FALSE) ||
            (opcodes[opcode] == 0x9eu ?
                result.after.eax != result.before.eax ||
                (result.after.eflags & IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK) != 0u ||
                (result.after.eflags & ~IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK) !=
                    (result.before.eflags & ~IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK) :
                result.after.eax != ((result.before.eax & 0xffff00ffu) |
                    ((IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK | 0x02u) << 8u)) ||
                result.after.eflags != result.before.eflags) ||
            lib_memory_compare(&result.before.cs, &result.after.cs,
                sizeof(result.before.cs)) != 0 ||
            lib_memory_compare(&result.before.ds, &result.after.ds,
                sizeof(result.before.ds)) != 0 ||
            lib_memory_compare(&result.before.es, &result.after.es,
                sizeof(result.before.es)) != 0 ||
            lib_memory_compare(&result.before.ss, &result.after.ss,
                sizeof(result.before.ss)) != 0) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_lahf_sahf_test_irq(void)
{
    static const lib_u8 opcodes[] = {0x9fu,0x9eu};

    for (lib_size opcode = 0u; opcode < sizeof(opcodes); ++opcode) {
        const lib_bool sahf = opcodes[opcode] == 0x9eu;
        const ibmpc_hardware_test_board_base_cpu_board_irq_case entry = {
            .code = {opcodes[opcode],0x90u},
            .eax = sahf ? 0xaabbffddU : 0xaabbccddU,
            .flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF, .budget = 2u
        };
        ibmpc_hardware_test_board_base_cpu_board_irq_result result = {0};

        if (!ibmpc_hardware_test_board_base_cpu_board_irq_run(&entry, &result) ||
            result.after.eip != 0x101u || result.frame_ip != 1u ||
            !ibmpc_hardware_test_board_base_lahf_sahf_nonparticipants_same(&result.before, &result.after,
                LIB_TRUE) ||
            result.after.eax != (sahf ? 0xaabbffddU : 0xaabb02ddU) ||
            result.after.eflags != (sahf ? IBMPC_HARDWARE_TEST_BOARD_BASE_LAHF_SAHF_MASK : 0u) ||
            !(result.isr & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) ||
            (result.irr & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u)) != 0u) return 0;
    }
    return 1;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_lahf_sahf_test_protected() || !ibmpc_hardware_test_board_base_lahf_sahf_test_irq()) {
        lib_c_fprintf(lib_c_stderr, "%s", "BOARD-LAHF-SAHF:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "BOARD-LAHF-SAHF:OK");
    return 0;
}
