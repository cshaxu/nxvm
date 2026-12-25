#include "support/cpu_operand_probe_fixture.h"
#include "lib/types/file_interface.h"

static lib_i32 x86_core_soft_test_cpu_imul_forms(x86_core_base_cpu_profile profile)
{
    static const lib_i32 left[] = { -2, 0x7fff, -2, 0x7fffffff };
    static const lib_i32 right[] = { 3, 2, 0x40000000, 2 };
    lib_u8 width, memory, overflow;

    for (width = 0u; width < 2u; ++width)
    for (memory = 0u; memory < 2u; ++memory)
    for (overflow = 0u; overflow < 2u; ++overflow) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        lib_u8 code[6] = {0};
        lib_size bytes = 0u;
        const lib_i32 lhs = left[width * 2u + overflow];
        const lib_i32 rhs = right[width * 2u + overflow];
        const lib_i64 product = (lib_i64)lhs * (lib_i64)rhs;
        const lib_u32 expected = (lib_u32)product;
        const lib_i32 overflows = width ?
            (product > LIB_INT32_MAX || product < LIB_INT32_MIN) :
            (product > LIB_INT16_MAX || product < LIB_INT16_MIN);
        lib_i32 failed = 0;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        if (memory && width) code[bytes++] = 0x67u;
        if (width) code[bytes++] = 0x66u;
        code[bytes++] = 0x0fu;
        code[bytes++] = 0xafu;
        if (memory) {
            code[bytes++] = 0x0eu;
            if (!width) {
                code[bytes++] = 0x00u;
                code[bytes++] = 0x40u;
            }
        } else code[bytes++] = 0xc8u;

        state.cpu.data.eax = (lib_u32)rhs;
        state.cpu.data.ecx = width ? (lib_u32)lhs :
            0xaabb0000u | ((lib_u32)lhs & 0xffffu);
        state.cpu.data.esi = 0x4000u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (memory)
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &rhs,
                width ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
                LIB_STATUS_OK;
        failed |= x86_core_soft_test_cpu_support_instruction_run(&state, code, (lib_u8)bytes, &after) !=
            LIB_STATUS_OK || state.fault.valid ||
            (width ? after.data.ecx : (after.data.ecx & 0xffffu)) !=
                (width ? expected : (expected & 0xffffu)) ||
            !!X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) != overflows ||
            !!X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF) != overflows;
        if (failed) return 0;
    }
    return 1;
}

/* REAL_UD_TERMINAL_CPU_OWNER: unsupported IMUL forms are CPU-owned. */
static lib_i32 x86_core_soft_test_cpu_imul_profile(void)
{
    static const lib_u8 code[] = { 0x0fu, 0xafu, 0x0eu, 0x00u, 0x50u };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    lib_u8 index;

    for (index = 0u; index < 2u; ++index) {
        x86_core_soft_test_cpu_support_operand_probe_fixture fixture;
        x86_core_soft_test_cpu_support_instruction_fixture *state = &fixture.instruction;

        x86_core_soft_test_cpu_support_operand_probe_prepare(&fixture, profiles[index]);
        state->cpu.data.ecx = 0xaabbccddu;
        state->cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
        if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(state, code, sizeof(code), 6u) ||
            fixture.operand_reads != 0u || fixture.operand_writes != 0u) return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_cpu_imul_forms(X86_CORE_BASE_CPU_PROFILE_80386) ||
        !x86_core_soft_test_cpu_imul_forms(X86_CORE_BASE_CPU_PROFILE_80486SX) || !x86_core_soft_test_cpu_imul_profile()) return 1;
    lib_c_printf("CPU-IMUL2:OK\n");
    return 0;
}
