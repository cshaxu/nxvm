#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: rejection and shutdown remain distinct. */
static lib_i32 x86_core_soft_test_cpu_sreg_mov_prepare(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    return 1;
}

static void x86_core_soft_test_cpu_sreg_mov_seed(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    state->cpu.data.eax = 0xaabb3344u;
    state->cpu.data.ecx = 0x11225566u;
    state->cpu.data.edx = 0x778899aau;
    state->cpu.data.ebx = 0xbbccddeeU;
    state->cpu.data.esp = 0x00008000u;
    state->cpu.data.ebp = 0x00000120u;
    state->cpu.data.esi = 0x00000010u;
    state->cpu.data.edi = 0x00000020u;
    state->cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
    state->cpu.data.es.selector = 0x1111u;
    state->cpu.data.es.base = 0x11110u;
    state->cpu.data.ss.selector = 0x2222u;
    state->cpu.data.ss.base = 0x22220u;
    state->cpu.data.ds.selector = 0x3333u;
    state->cpu.data.ds.base = 0x33330u;
    state->cpu.data.fs.selector = 0x4444u;
    state->cpu.data.fs.base = 0x44440u;
    state->cpu.data.gs.selector = 0x5555u;
    state->cpu.data.gs.base = 0x55550u;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_run(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_u8 bytes, x86_core_soft_cpu_registers *after, x86_core_base_cpu_diagnostic *diagnostic,
    lib_status *status)
{
    *status = x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, after);
    *diagnostic = (x86_core_base_cpu_diagnostic){ .first_fault = state->fault,
        .last_delivered_exception = state->delivered_exception };
    return 1;
}

static const x86_core_soft_cpu_data_sreg *x86_core_soft_test_cpu_sreg_mov_sreg(const x86_core_soft_cpu_registers *cpu, lib_u8 index)
{
    switch (index) {
    case 0u: return &cpu->data.es;
    case 1u: return &cpu->data.cs;
    case 2u: return &cpu->data.ss;
    case 3u: return &cpu->data.ds;
    case 4u: return &cpu->data.fs;
    default: return &cpu->data.gs;
    }
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_gprs_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after,
    lib_u8 changed)
{
    return before->data.eflags == after->data.eflags &&
        (changed == 0u || before->data.eax == after->data.eax) &&
        (changed == 1u || before->data.ecx == after->data.ecx) &&
        (changed == 2u || before->data.edx == after->data.edx) &&
        (changed == 3u || before->data.ebx == after->data.ebx) &&
        (changed == 4u || before->data.esp == after->data.esp) &&
        (changed == 5u || before->data.ebp == after->data.ebp) &&
        (changed == 6u || before->data.esi == after->data.esi) &&
        (changed == 7u || before->data.edi == after->data.edi);
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_test_real_forms(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;
    lib_u8 sreg;
    lib_i32 failed = 0;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
         ++profile) {
        for (sreg = 0u; sreg != 4u; ++sreg) {
            const lib_u8 store_register[] = {0x8cu,
                (lib_u8)(0xc0u | (sreg << 3u))};
            const lib_u8 store_memory[] = {0x8cu,
                (lib_u8)(0x06u | (sreg << 3u)),0x00u,0x10u};
            const lib_u8 load_register[] = {0x8eu,
                (lib_u8)(0xc0u | (sreg << 3u))};
            const lib_u8 load_memory[] = {0x8eu,
                (lib_u8)(0x06u | (sreg << 3u)),0x00u,0x10u};
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before;
            x86_core_soft_cpu_registers after;
            x86_core_base_cpu_diagnostic diagnostic;
            lib_status status;
            lib_u16 image = 0xbe5au;
            const x86_core_soft_cpu_data_sreg *source;

            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, profiles[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            before = state.cpu;
            source = x86_core_soft_test_cpu_sreg_mov_sreg(&before, sreg);
            failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, store_register,
                sizeof(store_register), &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.first_fault.valid ||
                after.data.eip != sizeof(store_register) ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 0u) ||
                after.data.eax != ((before.data.eax & 0xffff0000u) |
                    source->selector);

            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, profiles[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            before = state.cpu;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state,
                store_memory, sizeof(store_memory), &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.first_fault.valid ||
                after.data.eip != sizeof(store_memory) ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
                x86_core_soft_test_cpu_support_instruction_read(&state, before.data.ds.base + 0x1000u, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                    LIB_STATUS_OK || image != x86_core_soft_test_cpu_sreg_mov_sreg(&before, sreg)->selector;

            if (sreg == 1u) continue;
            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, profiles[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            before = state.cpu;
            failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, load_register,
                sizeof(load_register), &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.first_fault.valid ||
                after.data.eip != sizeof(load_register) ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
                x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->selector != 0x3344u ||
                x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->base != 0x33440u;

            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, profiles[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            before = state.cpu;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state,
                load_memory, sizeof(load_memory), &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.first_fault.valid ||
                after.data.eip != sizeof(load_memory) ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
                x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->selector != image ||
                x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->base != ((lib_u32)image << 4u);
        }
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_test_386_extensions(x86_core_base_cpu_profile cpu_profile)
{
    lib_u8 sreg;
    lib_i32 failed = 0;

    for (sreg = 4u; sreg != 6u; ++sreg) {
        const lib_u8 store[] = {0x8cu, (lib_u8)(0xc0u | (sreg << 3u))};
        const lib_u8 store_memory[] = {0x8cu,
            (lib_u8)(0x06u | (sreg << 3u)), 0x00u, 0x10u};
        const lib_u8 load[] = {0x8eu, (lib_u8)(0xc0u | (sreg << 3u))};
        const lib_u8 load_memory[] = {0x8eu,
            (lib_u8)(0x06u | (sreg << 3u)), 0x00u, 0x10u};
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_status status;
        lib_u16 image = 0xbe5au;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, store, sizeof(store), &after,
            &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || after.data.eip != sizeof(store) ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 0u) ||
            after.data.eax != ((before.data.eax & 0xffff0000u) |
                x86_core_soft_test_cpu_sreg_mov_sreg(&before, sreg)->selector);

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state, store_memory,
            sizeof(store_memory), &after, &diagnostic, &status) || status !=
            LIB_STATUS_OK || diagnostic.first_fault.valid || after.data.eip !=
            sizeof(store_memory) || !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, before.data.ds.base + 0x1000u, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || image !=
                x86_core_soft_test_cpu_sreg_mov_sreg(&before, sreg)->selector;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, load, sizeof(load), &after,
            &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || after.data.eip != sizeof(load) ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->selector != 0x3344u ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after,
                sreg)->base != 0x33440u;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        image = 0xbe5au;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state, load_memory,
            sizeof(load_memory), &after, &diagnostic, &status) || status !=
            LIB_STATUS_OK || diagnostic.first_fault.valid || after.data.eip !=
            sizeof(load_memory) || !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->selector != image ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, sreg)->base != ((lib_u32)image << 4u);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_test_rejections_and_attributes(x86_core_base_cpu_profile cpu_profile)
{
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 rejected[][3] = {
        {0x8eu, 0xc8u},
        {0x8cu, 0xf0u},
        {0x8eu, 0xf0u}
    };
    /* SS-null #GP, DS non-present #NP, DS code/type #GP, DS RPL/DPL #GP. */
    lib_u8 profile;
    lib_u8 form;
    lib_i32 failed = 0;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]);
         ++profile) {
        for (form = 0u; form != 2u; ++form) {
            const lib_u8 fs[] = {
                (lib_u8)(form ? 0x8eu : 0x8cu), 0xe0u
            };
            const lib_u8 attr[] = {form ? 0x66u : 0x67u,
                (lib_u8)(form ? 0x8eu : 0x8cu), 0xc0u};
            x86_core_soft_test_cpu_support_instruction_fixture state;

            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, legacy[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, fs, sizeof(fs), 6u);
            if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, legacy[profile])) return 0;
            x86_core_soft_test_cpu_sreg_mov_seed(&state);
            failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, attr, sizeof(attr), 6u);
        }
    }
    for (form = 0u; form != sizeof(rejected) / sizeof(rejected[0]); ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected[form], 2u, 6u);
    }
    for (form = 0u; form != 2u; ++form) {
        const lib_u8 code[] = {0xf0u,
            (lib_u8)(form ? 0x8eu : 0x8cu), 0xc0u};
        x86_core_soft_test_cpu_support_instruction_fixture state;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, sizeof(code), 6u);
    }
    for (form = 0u; form != 2u; ++form) {
        const lib_u8 code[] = {0xf0u, (lib_u8)(form ? 0x8eu : 0x8cu),
            0x06u, 0x00u, 0x10u};
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        lib_u16 image = 0xbe5au;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, sizeof(code), 6u) || x86_core_soft_test_cpu_support_instruction_read(&state, before.data.ds.base + 0x1000u, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
            image != 0xbe5au;
    }
    {
        static const lib_u8 code[] = {0x8eu, 0x0eu, 0x00u, 0x10u};
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        lib_u16 image = 0xbe5au;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, sizeof(code), 6u) || x86_core_soft_test_cpu_support_instruction_read(&state, before.data.ds.base + 0x1000u, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
            image != 0xbe5au;
    }
    {
        static const lib_u8 store[] = {0x66u, 0x8cu, 0xc0u};
        static const lib_u8 load[] = {0x66u, 0x8eu, 0xc0u};
        static const lib_u8 store67[] = {
            0x67u, 0x8cu, 0x05u, 0x00u, 0x10u, 0, 0
        };
        static const lib_u8 load6766[] = {
            0x66u, 0x67u, 0x8eu, 0x05u, 0x00u, 0x10u, 0, 0
        };
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_status status;
        lib_u16 image = 0xbe5au;

        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile)) return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, store, sizeof(store), &after,
            &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || after.data.eip != sizeof(store) ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 0u) || after.data.eax !=
            ((before.data.eax & 0xffff0000u) | before.data.es.selector);
        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= !x86_core_soft_test_cpu_sreg_mov_run(&state, load, sizeof(load), &after,
            &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || after.data.eip != sizeof(load) ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, 0u)->selector != 0x3344u ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, 0u)->base != 0x33440u;
        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state, store67, sizeof(store67),
            &after, &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.first_fault.valid || after.data.eip != sizeof(store67) ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, before.data.ds.base + 0x1000u, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || image != before.data.es.selector;
        if (!x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile))
            return 0;
        x86_core_soft_test_cpu_sreg_mov_seed(&state);
        before = state.cpu;
        image = 0xbe5au;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, before.data.ds.base + 0x1000u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_run(&state, load6766,
            sizeof(load6766), &after, &diagnostic, &status) || status !=
            LIB_STATUS_OK || diagnostic.first_fault.valid || after.data.eip !=
            sizeof(load6766) || !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u) ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, 0u)->selector != image ||
            x86_core_soft_test_cpu_sreg_mov_sreg(&after, 0u)->base != ((lib_u32)image << 4u);
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_boot_protected(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    static const lib_u8 pointer[] = {0x3fu, 0, 0, 0x03u, 0, 0};
    static const lib_u8 gdt[] = {
        0, 0, 0, 0, 0, 0, 0, 0,
        0xffu, 0xffu, 0, 0x20u, 0, 0x9au, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x92u, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x12u, 0, 0,
        0xffu, 0xffu, 0, 0x30u, 0, 0x98u, 0, 0,
        0xffu, 0xffu, 0, 0x50u, 0, 0x92u, 0, 0,
        0xffu, 0xffu, 0, 0x50u, 0, 0x92u, 0, 0,
        0x0fu, 0, 0, 0x50u, 0, 0x92u, 0, 0
    };
    static const lib_u8 boot[] = {
        0x0fu, 0x01u, 0x16u, 0, 1u,
        0xb8u, 1u, 0, 0x0fu, 0x01u, 0xf0u,
        0xb8u, 0x10u, 0, 0x8eu, 0xd8u, 0x8eu, 0xc0u,
        0x8eu, 0xd0u, 0xbcu, 0, 0x80u,
        0xeau, 0, 0, 8u, 0
    };

    lib_memory_copy(state->memory + 0x100u, pointer, sizeof(pointer));
    lib_memory_copy(state->memory + 0x300u, gdt, sizeof(gdt));
    lib_memory_copy(state->memory, boot, sizeof(boot));
    for (lib_u8 step = 0u; step != 9u; ++step) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested || state->fault.valid) return 0;
    }
    return state->cpu.data.cs.selector == 8u && state->cpu.data.eip == 0u;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_protected_step(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after,
    x86_core_base_cpu_diagnostic *diagnostic, lib_status *status)
{
    if (x86_core_soft_test_cpu_support_instruction_write(state, 0x2000u, code, bytes,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK) return 0;
    state->cpu.data.eip = 0u;
    x86_core_soft_cpu_execution_refresh(&state->execution);
    *status = state->execution.stop_requested ? LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
    *after = state->cpu;
    *diagnostic = (x86_core_base_cpu_diagnostic){ .first_fault = state->fault,
        .last_delivered_exception = state->delivered_exception };
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_protected_fault(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, const x86_core_soft_cpu_registers *before,
    lib_u32 address, lib_u16 image)
{
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_status status;

    return x86_core_soft_test_cpu_sreg_mov_protected_step(state, code, bytes, &after, &diagnostic,
        &status) && status == LIB_STATUS_OK && x86_core_soft_cpu_is_shutdown(&state->execution) &&
        !diagnostic.first_fault.valid && diagnostic.last_delivered_exception.valid &&
        diagnostic.last_delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        after.data.eip == 0u && x86_core_soft_test_cpu_sreg_mov_gprs_same(before, &after, 8u) &&
        lib_memory_compare(&before->data.es, &after.data.es, sizeof(before->data.es)) == 0 &&
        lib_memory_compare(&before->data.ss, &after.data.ss, sizeof(before->data.ss)) == 0 &&
        lib_memory_compare(&before->data.ds, &after.data.ds, sizeof(before->data.ds)) == 0 &&
        lib_memory_compare(&before->data.fs, &after.data.fs, sizeof(before->data.fs)) == 0 &&
        lib_memory_compare(&before->data.gs, &after.data.gs, sizeof(before->data.gs)) == 0 &&
        x86_core_soft_test_cpu_support_instruction_read(state, address, (void *)((lib_uptr)&image), sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) == LIB_STATUS_OK &&
        image == 0xbe5au;
}

static lib_i32 x86_core_soft_test_cpu_sreg_mov_test_protected(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 load_codes[] = {0xc0u, 0xd8u, 0xd0u, 0xe0u, 0xe8u};
    static const lib_u8 null_codes[] = {0xc0u, 0xd8u, 0xe0u, 0xe8u};
    static const lib_u8 store_limit[] = {0x8cu, 0x06u, 0x10u, 0};
    static const lib_u8 load_limit[] = {0x8eu, 0x1eu, 0x10u, 0};
    lib_u8 form;

    for (form = 0u; form != sizeof(load_codes); ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_status status;
        x86_core_soft_cpu_data_sreg *target;
        lib_u8 access = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile);

        if (!failed) failed |= !x86_core_soft_test_cpu_sreg_mov_boot_protected(&state);
        if (!failed) {
            state.cpu.data.eax = 0xaabb0030u;
            before = state.cpu;
            failed |= !x86_core_soft_test_cpu_sreg_mov_protected_step(&state,
                (lib_u8[]){0x8eu, load_codes[form]}, 2u, &after,
                &diagnostic, &status) || status != LIB_STATUS_OK ||
                diagnostic.first_fault.valid || after.data.eip != 2u ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u);
            target = (x86_core_soft_cpu_data_sreg *)x86_core_soft_test_cpu_sreg_mov_sreg(&after, form == 0u ? 0u :
                form == 1u ? 3u : form == 2u ? 2u : form == 3u ? 4u : 5u);
            failed |= target->selector != 0x30u || target->base != 0x5000u ||
                target->limit != 0xffffu || !target->flagValid ||
                !target->seg.data.writable ||
                x86_core_soft_test_cpu_support_instruction_read(&state, 0x335u, (void *)((lib_uptr)&access), sizeof(access), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
                    LIB_STATUS_OK || access != 0x93u;
        }
        if (failed) return 0;
    }
    for (form = 0u; form != sizeof(null_codes); ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_status status;
        const x86_core_soft_cpu_data_sreg *target;
        lib_u8 index = form == 0u ? 0u : form == 1u ? 3u :
            form == 2u ? 4u : 5u;
        lib_i32 failed = !x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile);

        if (!failed) failed |= !x86_core_soft_test_cpu_sreg_mov_boot_protected(&state);
        if (!failed) {
            state.cpu.data.eax = 0xaabb0000u;
            before = state.cpu;
            failed |= !x86_core_soft_test_cpu_sreg_mov_protected_step(&state,
                (lib_u8[]){0x8eu, null_codes[form]}, 2u, &after,
                &diagnostic, &status) || status != LIB_STATUS_OK ||
                diagnostic.first_fault.valid || after.data.eip != 2u ||
                !x86_core_soft_test_cpu_sreg_mov_gprs_same(&before, &after, 8u);
            target = x86_core_soft_test_cpu_sreg_mov_sreg(&after, index);
            failed |= target->selector != 0u || target->flagValid;
        }
        if (failed) return 0;
    }
    for (form = 0u; form != 4u; ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        lib_u16 image = 0xbe5au;
        lib_u16 selector = form == 0u ? 0u : form == 1u ? 0x18u :
            form == 2u ? 0x20u : 0x2bu;
        lib_u32 address = 0x3010u;
        lib_u8 modrm = form == 0u ? 0xd0u : 0xd8u;
        lib_i32 failed = !x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile);

        if (!failed) failed |= !x86_core_soft_test_cpu_sreg_mov_boot_protected(&state);
        if (!failed) {
            state.cpu.data.eax = 0xaabb0000u | selector;
            before = state.cpu;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, address, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_protected_fault(
                &state, (lib_u8[]){0x8eu, modrm}, 2u, &before, address, image);
        }
        if (failed) return 0;
    }
    for (form = 0u; form != 2u; ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        lib_u16 image = 0xbe5au;
        lib_i32 failed = !x86_core_soft_test_cpu_sreg_mov_prepare(&state, cpu_profile);

        if (!failed) failed |= !x86_core_soft_test_cpu_sreg_mov_boot_protected(&state);
        if (!failed) {
            state.cpu.data.eax = 0xaabb0038u;
            failed |= !x86_core_soft_test_cpu_sreg_mov_protected_step(&state, (lib_u8[]){0x8eu, 0xd8u},
                2u, &before, &(x86_core_base_cpu_diagnostic){0},
                &(lib_status){0});
            before = state.cpu;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x5010u, &image, sizeof(image), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_sreg_mov_protected_fault(
                &state, form == 0u ? load_limit : store_limit, 4u, &before,
                0x5010u, image);
        }
        if (failed) return 0;
    }
    return 1;
}



static lib_bool x86_core_soft_test_cpu_sreg_mov_test_precise_faults(x86_core_base_cpu_profile profile)
{
    static const lib_u8 targets[] = {0u, 2u, 3u, 4u, 5u};
    static const struct {
        lib_u16 selector, error;
        lib_u8 vector;
        lib_bool stack_only;
    } cases[] = {
        {0x18u, 0x18u, 11u, LIB_FALSE},
        {0x2bu, 0x28u, 13u, LIB_FALSE},
        {0x23u, 0x20u, 13u, LIB_FALSE},
        {0x43u, 0x40u, 13u, LIB_FALSE},
        {0x07u, 0x04u, 13u, LIB_FALSE},
        {0x03u, 0u, 13u, LIB_TRUE},
        {0x1bu, 0x18u, 13u, LIB_TRUE}
    };
    const lib_u8 gate[] = {0u, 1u, 8u, 0u, 0u, 0x8eu, 0u, 0u};
    const lib_u8 clear_ldt[] = {0xb8u, 0u, 0u, 0x0fu, 0u, 0xd0u};

    for (lib_size target = 0u; target < sizeof(targets); ++target)
    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
    for (lib_u8 form = 0u; form < 8u; ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before, after, expected;
        lib_u8 code[8] = {0u};
        lib_u8 bytes = 0u;
        lib_u8 descriptors[0x40];
        lib_u32 frame[4] = {0u};
        lib_u16 source = 0u;
        const lib_u8 vector = targets[target] == 2u &&
            cases[index].vector == 11u ? 12u : cases[index].vector;

        if (cases[index].stack_only && targets[target] != 2u) continue;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        if (!x86_core_soft_test_cpu_sreg_mov_boot_protected(&state)) return LIB_FALSE;
        lib_memory_copy(state.memory + 0x2000u, clear_ldt, sizeof(clear_ldt));
        for (lib_u8 step = 0u; step < 2u; ++step)
            x86_core_soft_cpu_execution_refresh(&state.execution);
        if (state.execution.stop_requested || state.fault.valid ||
            state.delivered_exception.valid || state.cpu.data.ldtr.flagValid ||
            state.cpu.data.ldtr.selector != 0u ||
            state.cpu.data.eip != sizeof(clear_ldt)) return LIB_FALSE;
        state.cpu.data.eip = 0u;
        x86_core_soft_cpu_execution_invalidate_prefetch(&state.execution);
        state.cpu.data.idtr = (x86_core_soft_cpu_data_sreg){.flagValid = LIB_TRUE,
            .sregtype = X86_CORE_SOFT_CPU_SREG_IDTR, .base = 0x1000u, .limit = 0x7fu};
        lib_memory_copy(state.memory + 0x1000u + vector * 8u, gate, sizeof(gate));
        state.cpu.data.eax = 0xaabb0000u | cases[index].selector;
        state.cpu.data.eflags = 2u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF;
        lib_memory_copy(state.memory + 0x3010u, &cases[index].selector, 2u);
        if (form & 1u) code[bytes++] = 0x66u;
        if (form & 4u) code[bytes++] = 0x67u;
        code[bytes++] = 0x8eu;
        code[bytes++] = (lib_u8)((targets[target] << 3u) |
            (form & 2u ? (form & 4u ? 5u : 6u) : 0xc0u));
        if (form & 2u) {
            code[bytes++] = 0x10u;
            code[bytes++] = 0u;
            if (form & 4u) bytes += 2u;
        }
        lib_memory_copy(state.memory + 0x2000u, code, bytes);
        lib_memory_copy(descriptors, state.memory + 0x300u, sizeof(descriptors));
        before = state.cpu;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        expected = before;
        expected.data.esp -= sizeof(frame);
        expected.data.eflags &= ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        lib_memory_copy(frame, state.memory + after.data.ss.base + after.data.sp,
            sizeof(frame));
        lib_memory_copy(&source, state.memory + 0x3010u, sizeof(source));
        if (state.execution.stop_requested || state.fault.valid ||
            x86_core_soft_cpu_is_shutdown(&state.execution) ||
            !state.delivered_exception.valid ||
            state.delivered_exception.exception_mask != (1u << vector) ||
            state.delivered_exception.exception_code != cases[index].error ||
            state.delivered_exception.point.eip != 0u ||
            state.delivered_exception.point.cs != before.data.cs.selector ||
            after.data.eip != 0x100u || after.data.cs.selector != 8u ||
            !x86_core_soft_test_cpu_sreg_mov_gprs_same(&expected, &after, 8u) ||
            frame[0] != cases[index].error || frame[1] != 0u || frame[2] != 8u ||
            (frame[3] & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF) != before.data.eflags ||
            source != cases[index].selector ||
            state.execution.interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE ||
            lib_memory_compare(&before.data.ldtr, &after.data.ldtr,
                sizeof(before.data.ldtr)) != 0 ||
            lib_memory_compare(&before.data.tr, &after.data.tr,
                sizeof(before.data.tr)) != 0 ||
            lib_memory_compare(descriptors, state.memory + 0x300u,
                sizeof(descriptors)) != 0) {
            lib_c_fprintf(lib_c_stderr,
                "SREG fault profile=%u target=%u case=%u form=%u vector=%x error=%x ip=%x\n",
                (unsigned)profile, targets[target], (unsigned)index, form,
                state.delivered_exception.exception_mask,
                state.delivered_exception.exception_code, after.data.eip);
            return LIB_FALSE;
        }
        for (lib_size segment = 0u; segment < sizeof(targets); ++segment) {
            if (lib_memory_compare(x86_core_soft_test_cpu_sreg_mov_sreg(&before, targets[segment]),
                x86_core_soft_test_cpu_sreg_mov_sreg(&after, targets[segment]), sizeof(x86_core_soft_cpu_data_sreg)))
                return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_bool precise = LIB_TRUE;

    if (!x86_core_soft_test_cpu_sreg_mov_test_real_forms()) {
        lib_c_printf("SREG-MOV stage=real\n");
        return 1;
    }
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        if (!x86_core_soft_test_cpu_sreg_mov_test_386_extensions(profiles[index])) {
            lib_c_printf("SREG-MOV stage=extensions\n");
            return 1;
        }
        if (!x86_core_soft_test_cpu_sreg_mov_test_rejections_and_attributes(profiles[index])) {
            lib_c_printf("SREG-MOV stage=reject\n");
            return 1;
        }
        if (!x86_core_soft_test_cpu_sreg_mov_test_protected(profiles[index])) {
            lib_c_printf("SREG-MOV stage=protected\n");
            return 1;
        }
        precise &= x86_core_soft_test_cpu_sreg_mov_test_precise_faults(profiles[index]);
    }
    if (!precise) return 1;
    lib_c_printf("SREG-MOV:OK\n");
    lib_c_printf("SREG-MOV-PROFILES:OK\n");
    return 0;
}
