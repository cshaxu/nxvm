#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "x86-core-base/machine/machine_interface.h"

#define main vm86_lgdt_lidt_vm86_delivery_main
#include "machine_vm86_delivery_smoke.c"
#undef main

static lib_i32 ibmpc_hardware_test_board_base_vm86_lgdt_lidt_case(lib_u8 reg)
{
    ibmpc_hardware_test_board_base_vm86_delivery_state state;
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot before;
    x86_core_base_cpu_debug_cpu_snapshot after;
    lib_u32 frame[10u] = { 0u };
    lib_u8 source[6u] = { 0x5au, 0x5au, 0x5au, 0x5au, 0x5au, 0x5au };
    lib_u8 observed[6u] = { 0u };
    lib_u8 code[] = { 0x0fu, 0x01u, (lib_u8)(0x16u | (reg << 3u)),
        0x00u, 0x04u };
    lib_i32 failed = !ibmpc_hardware_test_board_base_vm86_delivery_prepare(&state, 13u);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(state.machine, 0x2000u, code,
                sizeof(code)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(state.machine, 0x4400u, source,
                sizeof(source)) != LIB_STATUS_OK;
        before = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        failed |= ibmpc_hardware_test_board_base_composition_machine_fixture_run_after_delivery(state.machine, (x86_core_base_machine_run_budget){ 8u, 0u },
                &result) != LIB_STATUS_OK ||
            x86_core_base_machine_get_cpu_diagnostic(state.machine, &diagnostic) != LIB_STATUS_OK;
        after = ibmpc_hardware_test_board_base_composition_capture_cpu(state.machine);
        if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            diagnostic.first_fault.valid || !diagnostic.last_delivered_exception.valid ||
            !(((diagnostic.last_delivered_exception.exception_mask) & ((1u << 13u))) != 0u) || diagnostic.last_delivered_exception.exception_code != 0u ||
            diagnostic.last_delivered_exception.point.eip != 0u || after.eip != 0x101u ||
            after.esp != IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 40u ||
            after.eax != before.eax || after.ecx != before.ecx ||
            after.edx != before.edx || after.ebx != before.ebx ||
            after.ebp != before.ebp || after.esi != before.esi ||
            after.edi != before.edi ||
            after.gdtr.base != before.gdtr.base ||
            after.gdtr.limit != before.gdtr.limit ||
            after.idtr.base != before.idtr.base ||
            after.idtr.limit != before.idtr.limit ||
            x86_core_base_machine_memory_read(state.machine, 0x4400u,
                (void *)observed, sizeof(observed)) != LIB_STATUS_OK ||
            lib_memory_compare(source, observed, sizeof(source)) != 0 ||
            x86_core_base_machine_memory_read(state.machine,
                IBMPC_HARDWARE_TEST_BOARD_BASE_VM86_STACK_TOP - 40u, (void *)frame,
                sizeof(frame)) != LIB_STATUS_OK || frame[0] != 0u ||
            frame[1] != 0u || frame[2] != 0x0200u ||
            frame[3] != (X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM | X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF |
                0x00010000u) ||
            frame[4] != 0x1234u || frame[5] != 0x0300u ||
            frame[6] != 0x0500u || frame[7] != 0x0400u ||
            frame[8] != 0x0600u || frame[9] != 0x0700u;
    }
    x86_core_base_machine_destroy(state.machine);
    return !failed;
}

lib_i32 main(void)
{
    if (!ibmpc_hardware_test_board_base_vm86_lgdt_lidt_case(2u) || !ibmpc_hardware_test_board_base_vm86_lgdt_lidt_case(3u)) return 1;
    lib_c_printf("VM86-LGDT-LIDT:OK\n");
    return 0;
}
