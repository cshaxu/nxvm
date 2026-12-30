#include "lib/types/file_interface.h"
#include "cpu_board_limit_fixture.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"
#include "pic_fixture.h"
static lib_i32 ibmpc_hardware_test_board_base_scas_protected_case(lib_bool repeated)
{
    static const lib_u8 single[] = {0xaeu};
    static const lib_u8 rep[] = {0xf3u, 0xaeu};
    const lib_u8 *code = repeated ? rep : single;
    lib_u8 bytes = repeated ? sizeof(rep) : sizeof(single);
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_cpu_diagnostic diagnostic = {0};
    x86_core_base_machine_run_result result = {0};
    lib_u8 image[] = {repeated ? 0x10u : 1u, 1u};
    lib_i32 failed = !ibmpc_hardware_test_board_base_cpu_board_limit_prepare_exact(&machine,
        code, bytes, LIB_TRUE, repeated ? 0x10u : 0x0fu);

    if (!failed) {
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS);
        patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabb0010u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11220003u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0x10u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
        failed = x86_core_base_machine_debug_patch_registers(machine, &patch) !=
            LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
            0x3010u, image, sizeof(image)) != LIB_STATUS_OK;
    }
    if (!failed)
        failed = x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){repeated ? 2u : 1u, 0u},
            &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            result.detail != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
            x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK;
    if (!failed)
        failed = diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            !(diagnostic.last_delivered_exception.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) ||
            after.eip != 0u || after.eax != 0xaabb0010u ||
            after.ecx != (repeated ? 0x11220002u : 0x11220003u) ||
            after.edi != (repeated ? 0x11u : 0x10u) ||
            after.eflags != (repeated ? X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF |
                X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF : X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF);
    x86_core_base_machine_destroy(machine);
    return !failed;
}

static lib_i32 ibmpc_hardware_test_board_base_scas_irq_case(lib_bool repeated)
{
    static const lib_u8 single[] = {0xaeu, 0x90u};
    static const lib_u8 rep[] = {0xf3u, 0xaeu, 0x90u};
    static const lib_u8 halt = 0xf4u;
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const lib_u8 *code = repeated ? rep : single;
    lib_u8 bytes = repeated ? sizeof(rep) : sizeof(single);
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    ibmpc_hardware_board_base_pic_irq_source *irq = LIB_NULL;
    x86_core_base_cpu_debug_register_patch patch = {0};
    x86_core_base_cpu_debug_cpu_snapshot after = {0};
    x86_core_base_machine_run_result result = {0};
    lib_u16 offset = 0x100u, segment = 0u, frame_ip = 0xffffu;
    lib_u8 image[] = {0x10u, 1u, 1u};
    lib_i32 failed = ibmpc_hardware_board_base_create(&config, &machine, &board) != LIB_STATUS_OK;

    if (!failed) {
        patch.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ESP) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EFLAGS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EAX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ECX) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EDI);
        patch.values[X86_CORE_BASE_CPU_DEBUG_ES] = 0x2000u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ESP] = 0x8000u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EFLAGS] = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EAX] = 0xaabb0010u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_ECX] = 0x11220003u;
        patch.values[X86_CORE_BASE_CPU_DEBUG_EDI] = 0x20u;
        failed = x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_patch_registers(machine, &patch) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x20020u, image,
                sizeof(image)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, code, bytes) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x80u, &offset,
                sizeof(offset)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x82u, &segment,
                sizeof(segment)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x100u, &halt,
                sizeof(halt)) != LIB_STATUS_OK;
    }
    if (!failed) {
        ibmpc_hardware_test_board_base_pic_program_vector(board->shared_pic_master, 0x20u);
        ibmpc_hardware_test_board_base_pic_bind_source(&irq, board->shared_pic_master,
            board->shared_pic_slave, 0u);
        ibmpc_hardware_board_base_pic_irq_source_assert(irq);
        failed = x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){repeated ? 4u : 2u, 0u},
            &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_debug_capture_cpu_snapshot(machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &after) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_memory(machine,
                after.ss.base + (lib_u16)after.esp, &frame_ip,
                sizeof(frame_ip)) != LIB_STATUS_OK;
        ibmpc_hardware_board_base_pic_irq_source_deassert(irq);
        if (!failed)
            failed = after.eip != 0x101u ||
                frame_ip != (repeated ? 0u : 1u) ||
                after.edi != 0x21u ||
                (repeated && after.ecx != 0x11220002u) ||
                !(ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0bu) &
                    IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_ISR_IRQ(0u)) ||
                (ibmpc_hardware_test_board_base_pic_read(board->shared_pic_master, 0x0au) &
                    IBMPC_HARDWARE_TEST_BOARD_BASE_VPIC_IRR_IRQ(0u));
    }
    x86_core_base_machine_destroy(machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_scas_protected_case(LIB_FALSE) ||
        !ibmpc_hardware_test_board_base_scas_protected_case(LIB_TRUE) ||
        !ibmpc_hardware_test_board_base_scas_irq_case(LIB_FALSE) || !ibmpc_hardware_test_board_base_scas_irq_case(LIB_TRUE)) {
        lib_c_printf("SCAS board fault/IRQ failed\n");
        return 1;
    }
    lib_c_printf("SCAS-BOARD:OK\n");
    return 0;
}
