#ifndef IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_RECIPE_H
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_RECIPE_H
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/memory_interface.h"

/* Finite guest descriptor/program setup for the manual-ledger recipes.
 * These public-only inputs do not include another package's unit program. */
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_GDT_POINTER 0x0100u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_GDT_BASE 0x0300u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_TSS_BASE 0x0600u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_KERNEL_BASE 0x2000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_USER_CODE_BASE 0x4000u
#define IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_USER_DATA_BASE 0x5000u

typedef struct ibmpc_hardware_test_board_base_qualification_call_gate_machine {
    x86_core_base_machine_context *machine;
} ibmpc_hardware_test_board_base_qualification_call_gate_machine;

static lib_i32 ibmpc_hardware_test_board_base_qualification_call_gate_prepare(ibmpc_hardware_test_board_base_qualification_call_gate_machine *state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };

    if (state == LIB_NULL) return 0;
    lib_memory_set(state, 0, sizeof(*state));
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK) return 0;
    if (x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(state->machine,
            &(x86_core_base_cpu_debug_register_patch){
                .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
                    X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
            }) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_call_gate_write(ibmpc_hardware_test_board_base_qualification_call_gate_machine *machine, lib_u32 address,
    const lib_u8 *bytes, lib_size count)
{
    return x86_core_base_machine_memory_write(machine->machine, address, bytes, count) ==
        LIB_STATUS_OK;
}

static lib_i32 ibmpc_hardware_test_board_base_qualification_call_gate_install(ibmpc_hardware_test_board_base_qualification_call_gate_machine *state)
{
    static const lib_u8 gdt_pointer[] = {
        0x37u,0x00u,0x00u,0x03u,0x00u,0x00u
    };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xff,0xff,0,0x20,0,0x9a,0,0,
        0xff,0xff,0,0x30,0,0x92,0,0,
        0xff,0xff,0,0x40,0,0xfa,0,0,
        0xff,0xff,0,0x50,0,0xf2,0,0,
        0x2b,0,0,0x06,0,0x81,0,0,
        0x00,0x01,0x08,0x00,0x00,0xe4,0x00,0x00
    };
    static const lib_u8 real_code[] = {
        0x0f,0x01,0x16,0x00,0x01,
        0xb8,0x01,0x00,0x0f,0x01,0xf0,
        0xb8,0x28,0x00,0x0f,0x00,0xd8,
        0xb8,0x10,0x00,0x8e,0xd0,0xbc,0x00,0x80,
        0xea,0x00,0x00,0x08,0x00
    };
    static const lib_u8 kernel_code[] = {
        0xb8,0x10,0x00,0x8e,0xd8,
        0xb8,0x23,0x00,0x50,
        0xb8,0x00,0xa0,0x50,
        0xb8,0x02,0x02,0x50,
        0xb8,0x1b,0x00,0x50,
        0xb8,0x00,0x00,0x50,
        0xb8,0x23,0x00,0x8e,0xd8,
        0xcf
    };
    static const lib_u8 gate_target[] = {
        0xb8,0x11,0x11,0xa3,0x00,0x00,0xcb
    };
    static const lib_u8 user_code[] = {
        0x9a,0x00,0x00,0x33,0x00,
        0xb8,0x22,0x22,0xa3,0x02,0x00,0xeb,0xfe
    };
    const lib_u16 sp0 = 0x9000u;
    const lib_u16 ss0 = 0x0010u;

    return ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_GDT_POINTER, gdt_pointer,
            sizeof(gdt_pointer)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_GDT_BASE, gdt, sizeof(gdt)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_TSS_BASE + 2u, (const lib_u8 *)&sp0,
            sizeof(sp0)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_TSS_BASE + 4u, (const lib_u8 *)&ss0,
            sizeof(ss0)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, 0u, real_code, sizeof(real_code)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_KERNEL_BASE, kernel_code,
            sizeof(kernel_code)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_KERNEL_BASE + 0x100u, gate_target,
            sizeof(gate_target)) &&
        ibmpc_hardware_test_board_base_qualification_call_gate_write(state, IBMPC_HARDWARE_TEST_BOARD_BASE_QUALIFICATION_CALL_GATE_USER_CODE_BASE, user_code,
            sizeof(user_code));
}
#endif
