#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: UD and shutdown remain distinct CPU proofs. */

static lib_i32 x86_core_soft_test_cpu_push_immediate_test_success(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, lib_u8 width, lib_u32 expected)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_u32 observed = 0u;
    lib_u32 stack = 0x8000u - width;
    lib_i32 failed = 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    if (!failed)
    {
        x86_core_soft_test_cpu_support_instruction_seed_stack(&state);
        before = state.cpu;
        failed |= x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK || state.fault.valid ||
            after.data.eip != bytes || after.data.esp !=
            ((before.data.esp & 0xffff0000u) | stack) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(&before, &after) ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, stack, &observed, width,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
            observed != (width == 2u ? (expected & 0xffffu) : expected);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_push_immediate_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    lib_u32 sentinel = 0xdeadbeefu;
    lib_u32 observed = 0u;
    lib_i32 failed = 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    if (!failed)
    {
        x86_core_soft_test_cpu_support_instruction_seed_stack(&state);
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x7ffcu, &sentinel, sizeof(sentinel),
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
        before = state.cpu;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, 0x7ffcu, &observed, sizeof(observed),
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
            LIB_STATUS_OK || observed != (profile < X86_CORE_BASE_CPU_PROFILE_80186 ? sentinel :
                (lib_u32)(lib_u16)(before.data.flags | 2u |
                    (profile < X86_CORE_BASE_CPU_PROFILE_80286 ? 0xf000u : 0u)) << 16u);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_push_immediate_test_defaults(void)
{
    static const x86_core_base_cpu_profile supported[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 push_iw[] = {0x68u, 0x34u, 0x12u};
    static const lib_u8 push_ib[] = {0x6au, 0x80u};
    static const lib_u8 push_iw_8086[] = {0x68u, 0x34u, 0x12u};
    static const lib_u8 push_ib_8086[] = {0x6au, 0x80u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(supported) / sizeof(supported[0]); ++profile)
    {
        if (!x86_core_soft_test_cpu_push_immediate_test_success(supported[profile], push_iw,
            sizeof(push_iw), 2u, 0x1234u) || !x86_core_soft_test_cpu_push_immediate_test_success(
            supported[profile], push_ib, sizeof(push_ib), 2u, 0xff80u))
            return 0;
    }
    return x86_core_soft_test_cpu_push_immediate_expect_ud(X86_CORE_BASE_CPU_PROFILE_8086, push_iw_8086,
        sizeof(push_iw_8086)) && x86_core_soft_test_cpu_push_immediate_expect_ud(
        X86_CORE_BASE_CPU_PROFILE_8086, push_ib_8086, sizeof(push_ib_8086));
}

static lib_i32 x86_core_soft_test_cpu_push_immediate_test_attributes_and_lock(void)
{
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 iw32[] = {0x66u, 0x68u, 0x78u, 0x56u, 0x34u, 0x12u};
    static const lib_u8 ib32[] = {0x66u, 0x6au, 0x80u};
    static const lib_u8 iw67[] = {0x67u, 0x68u, 0x34u, 0x12u};
    static const lib_u8 ib66_67[] = {0x66u, 0x67u, 0x6au, 0x80u};
    static const lib_u8 locks[][7] = {{0xf0u, 0x68u, 0x34u, 0x12u},
        {0xf0u, 0x6au, 0x80u}, {0xf0u, 0x66u, 0x68u, 0x78u, 0x56u, 0x34u, 0x12u},
        {0xf0u, 0x66u, 0x6au, 0x80u}};
    static const lib_u8 attrs[][6] = {{0x66u, 0x68u, 0x34u, 0x12u},
        {0x67u, 0x6au, 0x80u}, {0x66u, 0x67u, 0x6au, 0x80u}};
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    lib_u8 profile;
    lib_u8 form;

    for (profile = 0u; profile != sizeof(modern) / sizeof(modern[0]); ++profile)
    if (!x86_core_soft_test_cpu_push_immediate_test_success(modern[profile], iw32,
        sizeof(iw32), 4u, 0x12345678u) || !x86_core_soft_test_cpu_push_immediate_test_success(
        modern[profile], ib32, sizeof(ib32), 4u, 0xffffff80u) ||
        !x86_core_soft_test_cpu_push_immediate_test_success(modern[profile], iw67,
        sizeof(iw67), 2u, 0x1234u) || !x86_core_soft_test_cpu_push_immediate_test_success(
        modern[profile], ib66_67, sizeof(ib66_67), 4u,
        0xffffff80u))
        return 0;
    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]); ++profile)
    {
        for (form = 0u; form != sizeof(attrs) / sizeof(attrs[0]); ++form)
        {
            lib_u8 bytes = form == 0u ? 4u : (form == 1u ? 3u : 4u);

            if (!x86_core_soft_test_cpu_push_immediate_expect_ud(legacy[profile], attrs[form], bytes))
                return 0;
        }
    }
    for (profile = 0u; profile != sizeof(modern) / sizeof(modern[0]); ++profile)
    for (form = 0u; form != sizeof(locks) / sizeof(locks[0]); ++form)
    {
        lib_u8 bytes = form == 0u ? 4u : (form == 1u ? 3u :
            (form == 2u ? 7u : 4u));

        if (!x86_core_soft_test_cpu_push_immediate_expect_ud(modern[profile],
            locks[form], bytes))
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_push_immediate_test_protected(x86_core_base_cpu_profile profile)
{
    static const lib_u8 codes[][6] = {{0x68u,0x34u,0x12u},
        {0x66u,0x6au,0x80u}};
    static const lib_u8 bytes[] = {3u,3u};
    lib_u8 form;

    for (form = 0u; form != 2u; ++form)
    {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_u32 sentinel = 0xdeadbeefu;
        lib_u32 observed = 0u;
        lib_i32 failed = 0;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

        if (!failed)
            failed |= !x86_core_soft_test_cpu_support_instruction_boot_protected(&state);
        if (!failed)
        {
            lib_u32 stack = form == 0u ? 0xbffeu : 0xbffcu;
            lib_u8 width = form == 0u ? 2u : 4u;

            x86_core_soft_test_cpu_support_instruction_seed_stack(&state);
            state.cpu.data.ss.limit = 0xffffu;
            state.cpu.data.ss.seg.data.expdown = LIB_TRUE;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, stack, &sentinel, width,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||

                x86_core_soft_test_cpu_support_instruction_write(&state, 0x2000u, codes[form], bytes[form],
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            before = state.cpu;
            state.cpu.data.eip = 0u;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            failed |= !x86_core_soft_cpu_is_shutdown(&state.execution) || state.execution.stop_requested;
            after = state.cpu;
            failed |= state.fault.valid || !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != 0u || after.data.eax != before.data.eax ||
                after.data.ecx != before.data.ecx || after.data.edx != before.data.edx ||
                after.data.ebx != before.data.ebx || after.data.esp != before.data.esp ||
                after.data.ebp != before.data.ebp || after.data.esi != before.data.esi ||
                after.data.edi != before.data.edi || after.data.eflags !=
            before.data.eflags || !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, stack, &observed, width,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
            observed != (width == 2u ? (sentinel & 0xffffu) : sentinel);
        }
        if (failed)
            return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_cpu_push_immediate_test_protected(X86_CORE_BASE_CPU_PROFILE_80386) ||
        !x86_core_soft_test_cpu_push_immediate_test_protected(X86_CORE_BASE_CPU_PROFILE_80486SX))
    {
        lib_c_printf("CPU stack cache stage=test_protected\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_push_immediate_test_defaults())
    {
        lib_c_printf("PUSH-IMMEDIATE stage=defaults\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_push_immediate_test_attributes_and_lock())
    {
        lib_c_printf("PUSH-IMMEDIATE stage=attributes-lock\n");
        return 1;
    }
    lib_c_printf("PUSH-IMMEDIATE:OK\n");
    return 0;
}
