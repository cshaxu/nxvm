#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "cpu_board_irq_fixture.h"
#include "cpu_board_limit_fixture.h"
#include "support/instruction_fixture.h"

static lib_i32 ibmpc_hardware_test_board_base_pushf_board_gprs_same(
    const x86_core_base_cpu_debug_cpu_snapshot *before,
    const x86_core_base_cpu_debug_cpu_snapshot *after)
{
    return before->eax == after->eax && before->ecx == after->ecx &&
        before->edx == after->edx && before->ebx == after->ebx &&
        before->ebp == after->ebp && before->esi == after->esi &&
        before->edi == after->edi;
}

static lib_i32 ibmpc_hardware_test_board_base_pushf_board_irq(void)
{
    for (lib_u8 form = 0u; form != 2u; ++form) {
        const lib_u16 image = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
        const ibmpc_hardware_test_board_base_cpu_board_irq_case entry = {
            .code = {form == 0u ? 0x9cu : 0x9du, 0x90u},
            .flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | 0x02u,
            .stack_image = image,
            .write_stack_image = form != 0u,
            .budget = 3u
        };
        ibmpc_hardware_test_board_base_cpu_board_irq_result result;

        if (!ibmpc_hardware_test_board_base_cpu_board_irq_run(&entry, &result) ||
            result.after.eip != 0x101u || result.frame_ip != 1u ||
            (result.isr & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) == 0u ||
            (result.irr & IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u)) != 0u ||
            !ibmpc_hardware_test_board_base_pushf_board_gprs_same(&result.before, &result.after) ||
            !ibmpc_hardware_test_board_base_support_instruction_segments_same(&result.before, &result.after))
            return 0;
        if (form == 0u) {
            if (result.after.esp != 0x7ff8u ||
                result.stack_word != (lib_u16)((result.before.eflags &
                    ~0xfffc802au) | 0x02u)) return 0;
        } else if (result.after.esp != 0x7ffcu ||
            (result.after.eflags & 0xffffu) !=
                ((image & ~(0xfffc802au | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF)) |
                    0x02u)) return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_pushf_board_stack_limit_fault(void)
{
    /* Reload a real guest SS descriptor whose 0x7fff limit excludes ESP. */
    static const lib_u8 code[] = {
        0xb8u,0x18u,0x00u,0x8eu,0xd0u,0x66u,0x9du
    };
    const lib_u8 limit_high = 0x7fu;
    const lib_u32 image = X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_cpu_snapshot before = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_debug_register_patch patch = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP)
    };
    x86_core_base_machine_run_result result = {0};
    lib_status fault_status = LIB_STATUS_OK;
    lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare(&machine, code,
        sizeof(code), LIB_TRUE, LIB_FALSE);

    if (!failed) {
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x7ffcu;
        failed = x86_core_base_machine_memory_write(machine, 0x0319u,
                &limit_high, sizeof(limit_high)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_patch_registers(machine, &patch) !=
                LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0xc000u,
                &image, sizeof(image)) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){2u,0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u;
        if (!failed) failed = x86_core_base_machine_debug_patch_registers(machine,
                &patch) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &before) !=
                LIB_STATUS_OK || before.eip != 5u;
        if (!failed) fault_status = x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){1u,0u}, &result);
        if (!failed) {
            failed = !ibmpc_hardware_test_board_base_machine_fixture_shutdown_wait(fault_status,
                    &result) ||
                x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) !=
                    LIB_STATUS_OK;
        }
        if (!failed) failed = after.eip != before.eip || after.esp != before.esp ||
            after.eflags != before.eflags;
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

int main(void)
{
    if (!ibmpc_hardware_test_board_base_pushf_board_irq() || !ibmpc_hardware_test_board_base_pushf_board_stack_limit_fault()) {
        lib_c_fprintf(lib_c_stderr, "%s", "PUSHF-POPF-BOARD:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "PUSHF-POPF-BOARD:OK");
    return 0;
}
