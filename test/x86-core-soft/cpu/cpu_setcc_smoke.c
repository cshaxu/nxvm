#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

static lib_u32 x86_core_soft_test_cpu_setcc_flags(lib_u8 image)
{
    return X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
        ((image & 1u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF : 0u) |
        ((image & 2u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF : 0u) |
        ((image & 4u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF : 0u) |
        ((image & 8u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF : 0u) |
        ((image & 16u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF : 0u);
}

static lib_bool x86_core_soft_test_cpu_setcc_expected(lib_u8 condition, lib_u8 image)
{
    const lib_bool cf = (image & 1u) != 0u;
    const lib_bool pf = (image & 2u) != 0u;
    const lib_bool zf = (image & 4u) != 0u;
    const lib_bool sf = (image & 8u) != 0u;
    const lib_bool of = (image & 16u) != 0u;
    const lib_bool values[] = {of,!of,cf,!cf,zf,!zf,cf || zf,!cf && !zf,
        sf,!sf,pf,!pf,sf != of,sf == of,zf || sf != of,!zf && sf == of};

    return values[condition];
}

static lib_i32 x86_core_soft_test_cpu_setcc_test_register_conditions(x86_core_base_cpu_profile profile)
{
    for (lib_u8 context = 0u; context < 12u; ++context) {
        const lib_u8 mode = (lib_u8)(context % 6u);
        const lib_bool code32 = context >= 6u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers initial;

        if (code32 && (mode == 0u || mode == 5u)) continue;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        if (mode != 0u) x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(
            &state, mode == 5u ? 4u : (lib_u8)(mode - 1u));
        state.cpu.data.cs.seg.exec.defsize = code32;
        state.cpu.data.eax = 0x123456a5u;
        state.cpu.data.ecx = 0x89abcdefu;
        state.cpu.data.edx = 0xfedcba98u;
        state.cpu.data.ebx = 0x76543210u;
        initial = state.cpu;
        for (lib_u32 index = 0u; index < 4096u; ++index) {
            const lib_u8 condition = (lib_u8)(index & 15u);
            const lib_u8 image = (lib_u8)((index >> 4u) & 31u);
            const lib_u8 reg = (lib_u8)(index >> 9u);
            const lib_u8 code[] = {0x0fu, (lib_u8)(0x90u | condition),
                (lib_u8)(0xc0u | reg)};
            const lib_u32 shift = reg < 4u ? 0u : 8u;
            x86_core_soft_cpu_registers expected;
            x86_core_soft_cpu_registers after;
            lib_u32 *destinations[] = {&expected.data.eax, &expected.data.ecx,
                &expected.data.edx, &expected.data.ebx};
            lib_u32 *destination = destinations[reg & 3u];

            state.cpu = initial;
            state.cpu.data.eflags |= x86_core_soft_test_cpu_setcc_flags(image);
            expected = state.cpu;
            *destination = (*destination & ~(0xffu << shift)) |
                ((lib_u32)x86_core_soft_test_cpu_setcc_expected(condition, image) << shift);
            expected.data.eip = sizeof(code);
            x86_core_soft_cpu_execution_invalidate_prefetch(&state.execution);
            if (x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) !=
                    LIB_STATUS_OK || state.fault.valid ||
                state.delivered_exception.valid || state.writes != 0u ||
                x86_core_soft_cpu_is_shutdown(&state.execution) ||
                lib_memory_compare(&expected, &after, sizeof(after)) != 0) {
                lib_c_fprintf(lib_c_stderr,
                    "SETCC:MATRIX profile=%u context=%u case=%u\n",
                    profile, context, index);
                return 0;
            }
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_setcc_test_memory_conditions(x86_core_base_cpu_profile profile)
{
    const lib_u16 destination = 0x1200u;
    lib_u8 condition;
    lib_u8 image;

    for (condition = 0u; condition != 16u; ++condition)
    for (image = 0u; image != 32u; ++image) {
        const lib_u8 code[] = {0x0fu, (lib_u8)(0x90u + condition), 0x06u,
            (lib_u8)destination, (lib_u8)(destination >> 8u)};
        const lib_u32 flags = x86_core_soft_test_cpu_setcc_flags(image);
        const lib_bool truth = x86_core_soft_test_cpu_setcc_expected(condition, image);
        const lib_u8 initial = 0xa5u;
        lib_u8 value = 0u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.eax = 0x87654321u;
        state.cpu.data.eflags = flags;
        if (x86_core_soft_test_cpu_support_instruction_write(&state, destination, &initial, sizeof(initial),
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            x86_core_soft_test_cpu_support_instruction_read(&state, destination, &value, sizeof(value),
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                LIB_STATUS_OK || value != (lib_u8)truth ||
            after.data.eax != 0x87654321u || after.data.eflags != flags ||
            after.data.eip != sizeof(code)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_setcc_test_prefix_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 operand_prefix[] = {0x66u, 0x0fu, 0x94u, 0xc0u};
    static const lib_u8 address_prefix[] = {0x67u, 0x0fu, 0x94u, 0x06u};
    const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
    const lib_u32 address = 0x00002345u;
    const lib_u8 initial = 0xa5u;
    lib_u8 value = 0u;
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.eax = 0x112233a5u;
    state.cpu.data.eflags = flags;
    if (x86_core_soft_test_cpu_support_instruction_run(&state, operand_prefix, sizeof(operand_prefix),
            &after) != LIB_STATUS_OK || state.fault.valid ||
        after.data.eax != 0x11223301u || after.data.eflags != flags ||
        after.data.eip != sizeof(operand_prefix)) return 0;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.esi = address;
    state.cpu.data.eflags = flags;
    if (x86_core_soft_test_cpu_support_instruction_write(&state, address, &initial, sizeof(initial),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
        x86_core_soft_test_cpu_support_instruction_run(&state, address_prefix, sizeof(address_prefix),
            &after) != LIB_STATUS_OK || state.fault.valid ||
        x86_core_soft_test_cpu_support_instruction_read(&state, address, &value, sizeof(value),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
            LIB_STATUS_OK || value != 1u || after.data.esi != address ||
        after.data.eflags != flags ||
        after.data.eip != sizeof(address_prefix)) return 0;
    return 1;
}

/* REAL_UD_TERMINAL_CPU_OWNER: SETcc before 386 is CPU-owned #UD. */
static lib_i32 x86_core_soft_test_cpu_setcc_test_pre_fault_nonpublication(void)
{
    static const lib_u8 ud_code[] = {0x0fu, 0x94u, 0xc0u};
    const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    x86_core_soft_test_cpu_support_instruction_fixture state;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80286);
    state.cpu.data.eax = 0x556677a5u;
    state.cpu.data.eflags = flags;
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, ud_code, sizeof(ud_code), 6u);
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_setcc_test_pre_fault_nonpublication()) return 1;
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        if (!x86_core_soft_test_cpu_setcc_test_register_conditions(profiles[index]) ||
            !x86_core_soft_test_cpu_setcc_test_memory_conditions(profiles[index]) ||
            !x86_core_soft_test_cpu_setcc_test_prefix_forms(profiles[index])) return 1;
    }
    lib_c_printf("CPU-SETCC:OK\n");
    return 0;
}
