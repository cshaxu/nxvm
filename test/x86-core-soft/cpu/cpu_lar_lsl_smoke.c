#include "lib/types/memory_interface.h"
#include "support/cpu_descriptor_query_fixture.h"
#include "lib/types/file_interface.h"

static lib_i32 x86_core_soft_test_cpu_lar_lsl_run_case(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, lib_u16 selector, lib_u32 eax,
    lib_u8 expected_zf, lib_u32 expected_eax)
{
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.eax = eax;
    fixture.cpu.data.ecx = selector;
    fixture.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code, bytes, &after)) return 0;
    return !!X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ==
            expected_zf && after.data.eax == expected_eax &&
        X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_register_forms(void)
{
    static const lib_u8 lar[] = {0x0fu, 0x02u, 0xc1u, 0xf4u};
    static const lib_u8 lsl[] = {0x0fu, 0x03u, 0xc1u, 0xf4u};
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size profile;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_case(profiles[profile], lar, sizeof(lar), 0x0010u,
                0xa1a10000u, LIB_TRUE, 0xa1a19300u) ||
            !x86_core_soft_test_cpu_lar_lsl_run_case(profiles[profile], lsl, sizeof(lsl), 0x0010u,
                0xa1a10000u, LIB_TRUE, 0xa1a1ffffu) ||
            !x86_core_soft_test_cpu_lar_lsl_run_case(profiles[profile], lar, sizeof(lar), 0x0018u,
                0xa1a10000u, LIB_TRUE, 0xa1a11200u) ||
            !x86_core_soft_test_cpu_lar_lsl_run_case(profiles[profile], lsl, sizeof(lsl), 0x0018u,
                0xa1a10000u, LIB_TRUE, 0xa1a1ffffu) ||
            !x86_core_soft_test_cpu_lar_lsl_run_case(profiles[profile], lsl, sizeof(lsl), 0x0020u,
                0xa1a10000u, LIB_TRUE, 0xa1a1ffffu)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_attributes_and_memory(x86_core_base_cpu_profile profile)
{
    static const lib_u8 lar32[] = {0x66u, 0x0fu, 0x02u, 0xc1u, 0xf4u};
    static const lib_u8 lsl32[] = {0x66u, 0x0fu, 0x03u, 0xc1u, 0xf4u};
    static const lib_u8 lar_memory[] = {
        0x0fu, 0x02u, 0x0eu, 0x00u, 0x01u, 0xf4u
    };
    static const lib_u8 lsl_memory[] = {
        0x0fu, 0x03u, 0x0eu, 0x00u, 0x01u, 0xf4u
    };
    const lib_u16 selector = 0x0010u;
    const lib_u16 page_selector = 0x0020u;
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    if (!x86_core_soft_test_cpu_lar_lsl_run_case(profile, lar32,
            sizeof(lar32), selector, 0xa1a10000u, LIB_TRUE, 0x00009300u) ||
        !x86_core_soft_test_cpu_lar_lsl_run_case(profile, lsl32,
            sizeof(lsl32), selector, 0xa1a10000u, LIB_TRUE, 0x0000ffffu))
        return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.ecx = page_selector;
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, lsl32, sizeof(lsl32), &after) ||
        after.data.eax != 0x0fffffffu) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.ecx = 0x1234u;
    lib_memory_copy(fixture.memory + 0x0100u, &selector, sizeof(selector));
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, lar_memory, sizeof(lar_memory),
            &after) || after.data.ecx != 0x00009300u ||
        !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF)) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.ecx = 0x1234u;
    lib_memory_copy(fixture.memory + 0x0100u, &selector, sizeof(selector));
    return x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, lsl_memory, sizeof(lsl_memory),
        &after) && after.data.ecx == 0x0000ffffu &&
        X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF);
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_bp_ss_source(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {
        0x0fu, 0x03u, 0x4eu, 0x00u, 0xf4u
    };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    /* This is the former real-board bootstrap's loaded SS cache, made
     * explicit here so the instruction's default-SS addressing is CPU-local. */
    fixture.cpu.data.ss.base = 0x3000u;
    fixture.cpu.data.ss.limit = 0xffffu;
    fixture.cpu.data.ss.selector = 0x0010u;
    fixture.cpu.data.ss.flagValid = LIB_TRUE;
    fixture.cpu.data.ss.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
    fixture.cpu.data.ss.seg.data.writable = LIB_TRUE;
    fixture.cpu.data.ecx = 0x1234u;
    fixture.cpu.data.ebp = 0x0100u;
    lib_memory_copy(fixture.memory + 0x3100u, &selector, sizeof(selector));
    return x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code, sizeof(code), &after) &&
        after.data.ecx == 0x0000ffffu && after.data.ebp == 0x00000100u &&
        X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF);
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_sib_source(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {
        0x66u, 0xbcu, 0x00u, 0x01u, 0x00u, 0x00u,
        0x67u, 0x0fu, 0x02u, 0x0cu, 0x24u, 0xf4u
    };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_cpu_support_instruction_fixture fixture;

    if (!x86_core_soft_test_cpu_support_descriptor_query_boot_protected(&fixture,
            profile)) return 0;
    fixture.cpu.data.eip = 0u;
    fixture.cpu.data.flagHalt = LIB_FALSE;
    fixture.cpu.data.ecx = 0x1234u;
    lib_memory_copy(fixture.memory + 0x4100u, &selector, sizeof(selector));
    lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_CODE_ADDRESS, code,
        sizeof(code));
    if (!x86_core_soft_test_cpu_support_descriptor_query_execute(&fixture, 16u) ||
        !fixture.cpu.data.flagHalt || fixture.cpu.data.ecx != 0x00009300u ||
        fixture.cpu.data.esp != 0x00000100u ||
        !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(fixture.cpu.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF)) {
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_sib_and_overrides(x86_core_base_cpu_profile profile)
{
    static const lib_u8 override_codes[][7] = {
        {0x26u,0x0fu,0x02u,0x0eu,0x20u,0x01u,0xf4u},
        {0x64u,0x0fu,0x03u,0x0eu,0x20u,0x01u,0xf4u},
        {0x65u,0x0fu,0x02u,0x0eu,0x20u,0x01u,0xf4u}
    };
    static const lib_u32 bases[] = {0x4000u, 0x5000u, 0x6000u};
    static const lib_u32 expected[] = {
        0x00009300u, 0x0000ffffu, 0x00009300u
    };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;
    lib_size index;

    for (index = 0u; index < sizeof(override_codes) / sizeof(override_codes[0]);
        ++index) {
        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
        x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
        fixture.cpu.data.es.base = bases[index];
        fixture.cpu.data.es.limit = 0xffffu;
        fixture.cpu.data.es.selector = 0x0010u;
        fixture.cpu.data.es.flagValid = LIB_TRUE;
        fixture.cpu.data.es.sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
        fixture.cpu.data.es.seg.data.writable = LIB_TRUE;
        fixture.cpu.data.fs.base = bases[index];
        fixture.cpu.data.fs.limit = 0xffffu;
        fixture.cpu.data.fs.selector = 0x0010u;
        fixture.cpu.data.gs.base = bases[index];
        fixture.cpu.data.gs.limit = 0xffffu;
        fixture.cpu.data.gs.selector = 0x0010u;
        fixture.cpu.data.fs.flagValid = LIB_TRUE;
        fixture.cpu.data.gs.flagValid = LIB_TRUE;
        fixture.cpu.data.ecx = 0x1234u;
        lib_memory_copy(fixture.memory + bases[index] + 0x120u, &selector,
            sizeof(selector));
        if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, override_codes[index],
                sizeof(override_codes[index]), &after) ||
            after.data.ecx != expected[index] ||
            !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_visibility(x86_core_base_cpu_profile profile)
{
    static const lib_u8 lsl[] = {0x0fu, 0x03u, 0xc1u, 0xf4u};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 3u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.ecx = 0x0013u;
    fixture.cpu.data.eax = 0xa1a10000u;
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, lsl, sizeof(lsl), &after)) return 0;
    return !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) &&
        after.data.eax == 0xa1a10000u;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_rejection(x86_core_base_cpu_profile profile)
{
    static const lib_u8 lar[] = {0x0fu, 0x02u, 0xc1u};
    static const lib_u8 lsl[] = {0x0fu, 0x03u, 0xc1u};
    static const lib_u8 lock_lar[] = {0xf0u, 0x0fu, 0x02u, 0xc1u};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80186);
    if (!x86_core_soft_test_cpu_support_descriptor_query_fault(&fixture, lar, sizeof(lar),
            X86_CORE_BASE_VCPUINS_EXCEPT_UD)) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    if (!x86_core_soft_test_cpu_support_descriptor_query_fault(&fixture, lock_lar, sizeof(lock_lar),
            X86_CORE_BASE_VCPUINS_EXCEPT_UD)) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    fixture.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    fixture.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
    return x86_core_soft_test_cpu_support_descriptor_query_fault(&fixture, lsl, sizeof(lsl),
        X86_CORE_BASE_VCPUINS_EXCEPT_UD);
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_source_limit(x86_core_base_cpu_profile profile)
{
    static const lib_u8 codes[][5] = {
        {0x0fu,0x02u,0x0eu,0x10u,0x00u},
        {0x0fu,0x03u,0x0eu,0x10u,0x00u}
    };
    const lib_u16 selector = 0x0010u;
    lib_size index;

    for (index = 0u; index < sizeof(codes) / sizeof(codes[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers before;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
        x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
        fixture.cpu.data.ds.limit = 0x000fu;
        fixture.cpu.data.eax = 0xa1a10000u;
        fixture.cpu.data.ecx = 0x1234u;
        before = fixture.cpu;
        lib_memory_copy(fixture.memory + 0x0010u, &selector, sizeof(selector));
        if (!x86_core_soft_test_cpu_support_descriptor_query_fault(&fixture, codes[index],
                sizeof(codes[index]), X86_CORE_BASE_VCPUINS_EXCEPT_DF) ||
            fixture.cpu.data.eax != before.data.eax ||
            fixture.cpu.data.ecx != before.data.ecx ||
            fixture.cpu.data.eip != before.data.eip ||
            fixture.cpu.data.eflags != before.data.eflags) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_ldt_selector(x86_core_base_cpu_profile profile)
{
    static const lib_u8 ldt_descriptor[] = {
        0xffu,0xffu,0x00u,0x70u,0x00u,0x92u,0x00u,0x00u
    };
    static const lib_u8 ldt_table_descriptor[] = {
        0x0fu,0x00u,0x00u,0x05u,0x00u,0x82u,0x00u,0x00u
    };
    static const lib_u8 codes[][13] = {
        {0xb8u,0x30u,0x00u,0x0fu,0x00u,0xd0u,
         0xb9u,0x0cu,0x00u,0x0fu,0x02u,0xc1u,0xf4u},
        {0xb8u,0x30u,0x00u,0x0fu,0x00u,0xd0u,
         0xb9u,0x0cu,0x00u,0x0fu,0x03u,0xc1u,0xf4u}
    };
    const lib_u32 expected_eax[] = {0x00009200u, 0x0000ffffu};
    lib_size index;

    for (index = 0u; index < sizeof(codes) / sizeof(codes[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;

        if (!x86_core_soft_test_cpu_support_descriptor_query_boot_protected(&fixture,
                profile)) return 0;
        fixture.cpu.data.gdtr.limit = 0x0037u;
        fixture.cpu.data.eip = 0u;
        fixture.cpu.data.flagHalt = LIB_FALSE;
        lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS +
            0x30u, ldt_table_descriptor, sizeof(ldt_table_descriptor));
        lib_memory_copy(fixture.memory + 0x0508u, ldt_descriptor,
            sizeof(ldt_descriptor));
        lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_CODE_ADDRESS,
            codes[index], sizeof(codes[index]));
        if (!x86_core_soft_test_cpu_support_descriptor_query_execute(&fixture, 32u) ||
            !fixture.cpu.data.flagHalt || !fixture.cpu.data.ldtr.flagValid ||
            fixture.cpu.data.ldtr.selector != 0x0030u ||
            fixture.cpu.data.eax != expected_eax[index] ||
            !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(fixture.cpu.data.eflags,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_run_system_type_case(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 type, lib_bool expected_zf)
{
    lib_u8 descriptor[] = {0xffu,0xffu,0,0,0,0,0,0};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    descriptor[5] = (lib_u8)(0x80u | type);
    lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS + 0x10u,
        descriptor, sizeof(descriptor));
    fixture.cpu.data.eax = 0xa1a10000u;
    fixture.cpu.data.ecx = 0x0010u;
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code, 4u, &after) ||
        !!X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) !=
            expected_zf) return 0;
    return expected_zf || after.data.eax == 0xa1a10000u;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_system_type_generations(x86_core_base_cpu_profile profile)
{
    static const lib_u8 lar[] = {0x0fu,0x02u,0xc1u,0xf4u};
    static const lib_u8 lsl[] = {0x0fu,0x03u,0xc1u,0xf4u};
    static const lib_u8 lar_286[] = {1u,2u,3u,4u,5u};
    static const lib_u8 lar_386[] = {9u,11u,12u};
    static const lib_u8 lsl_286[] = {1u,2u,3u};
    static const lib_u8 lsl_386[] = {9u,11u};
    static const lib_u8 invalid[] = {0u,6u,7u,8u,10u,13u,14u,15u};
    lib_size index;

    for (index = 0u; index < sizeof(lar_286); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lar, lar_286[index], LIB_TRUE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lar, lar_286[index], LIB_TRUE)) return 0;
    }
    for (index = 0u; index < sizeof(lar_386); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lar, lar_386[index], LIB_FALSE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lar, lar_386[index], LIB_TRUE)) return 0;
    }
    for (index = 0u; index < sizeof(lsl_286); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lsl, lsl_286[index], LIB_TRUE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lsl, lsl_286[index], LIB_TRUE)) return 0;
    }
    for (index = 0u; index < sizeof(lsl_386); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lsl, lsl_386[index], LIB_FALSE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lsl, lsl_386[index], LIB_TRUE)) return 0;
    }
    for (index = 0u; index < sizeof(invalid); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lar, invalid[index], LIB_FALSE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lar, invalid[index], LIB_FALSE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(X86_CORE_BASE_CPU_PROFILE_80286,
                lsl, invalid[index], LIB_FALSE) ||
            !x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
                lsl, invalid[index], LIB_FALSE)) return 0;
    }
    return x86_core_soft_test_cpu_lar_lsl_run_system_type_case(profile,
        lsl, 4u, LIB_FALSE);
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_type_presence_privilege(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[][7] = {
        {0x0fu,0x02u,0xc1u,0xf4u},
        {0x0fu,0x03u,0xc1u,0xf4u},
        {0x66u,0x0fu,0x02u,0x06u,0x00u,0x01u,0xf4u},
        {0x66u,0x0fu,0x03u,0x06u,0x00u,0x01u,0xf4u}
    };
    static const lib_u8 bytes[] = {4u,4u,7u,7u};
    /* Original PRM LAR/LSL tables: system types admitted by each query. */
    static const lib_u16 system_types[] = {0x1a3eu,0x0a0eu};

    for (lib_u32 index = 0u; index < 16384u; ++index) {
        const lib_u8 type = (lib_u8)(index & 31u);
        const lib_u8 present = (lib_u8)((index >> 5u) & 1u);
        const lib_u8 dpl = (lib_u8)((index >> 6u) & 3u);
        const lib_u8 cpl = (lib_u8)((index >> 8u) & 3u);
        const lib_u8 rpl = (lib_u8)((index >> 10u) & 3u);
        const lib_u8 form = (lib_u8)(index >> 12u);
        const lib_bool conforming = (type & 0x1cu) == 0x1cu;
        const lib_bool valid_type = type >= 16u ||
            (system_types[form & 1u] & (1u << type)) != 0u;
        const lib_bool expected_zf = valid_type &&
            (conforming || (cpl <= dpl && rpl <= dpl));
        const lib_u16 selector = (lib_u16)(0x18u | rpl);
        const lib_u8 access = (lib_u8)((present << 7u) | (dpl << 5u) | type);
        const lib_u8 descriptor[] = {0x45u,0x23u,0u,0u,0u,access,0x81u,0u};
        const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        lib_u32 expected = 0xa1a10000u;
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, cpl);
        x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
        lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS +
            0x18u, descriptor, sizeof(descriptor));
        lib_memory_copy(fixture.memory + 0x100u, &selector, sizeof(selector));
        fixture.cpu.data.eax = expected;
        fixture.cpu.data.ecx = 0xb2b20000u | selector;
        fixture.cpu.data.eflags = flags;
        if (expected_zf) {
            expected = (form & 1u) != 0u ? 0x12345fffu :
                0x00800000u | ((lib_u32)access << 8u);
            if (form < 2u) expected = 0xa1a10000u | (expected & 0xffffu);
        }
        if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code[form], bytes[form], &after) ||
            x86_core_soft_cpu_is_shutdown(&fixture.execution) ||
            after.data.eip != (lib_u32)(bytes[form] - 1u) ||
            after.data.eax != expected || after.data.ecx != (0xb2b20000u | selector) ||
            after.data.eflags != (flags | (expected_zf ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF : 0u)) ||
            fixture.writes != 0u || lib_memory_compare(fixture.memory +
                X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS + 0x18u, descriptor,
                sizeof(descriptor)) != 0) {
            lib_c_fprintf(lib_c_stderr, "LAR-LSL:TYPE profile=%u case=%u\n",
                profile, index);
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_invalid_ldtr_is_negative(void)
{
    static const lib_u8 code[][4] = {
        {0x0fu,0x02u,0xc1u,0xf4u},
        {0x0fu,0x03u,0xc1u,0xf4u}
    };
    static const lib_u8 descriptor[] = {0xffu,0xffu,0,0,0,0x93u,0,0};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_size profile_index;
    lib_size index;

    for (profile_index = 0u; profile_index < sizeof(profiles) /
            sizeof(profiles[0]); ++profile_index) {
        for (index = 0u; index < sizeof(code) / sizeof(code[0]); ++index) {
            x86_core_soft_test_cpu_support_instruction_fixture fixture;
            x86_core_soft_cpu_registers after;

            x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profiles[profile_index]);
            x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
            x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
            fixture.cpu.data.ldtr.flagValid = LIB_FALSE;
            fixture.cpu.data.ldtr.selector = 0x0030u;
            fixture.cpu.data.ldtr.base = 0x0700u;
            fixture.cpu.data.ldtr.limit = 0xffffu;
            fixture.cpu.data.eax = 0xa1a10000u;
            fixture.cpu.data.ecx = 0x000cu;
            lib_memory_copy(fixture.memory + 0x0708u, descriptor,
                sizeof(descriptor));
            if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code[index],
                    sizeof(code[index]), &after) ||
                x86_core_soft_cpu_is_shutdown(&fixture.execution) ||
                X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags,
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) || after.data.eax != 0xa1a10000u) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_descriptor_bytes_unchanged(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[][4] = {
        {0x0fu,0x02u,0xc1u,0xf4u},
        {0x0fu,0x03u,0xc1u,0xf4u}
    };
    static const lib_u8 descriptor[] = {0xffu,0xffu,0,0,0,0x83u,0,0};
    lib_size index;

    for (index = 0u; index < sizeof(code) / sizeof(code[0]); ++index) {
        x86_core_soft_test_cpu_support_instruction_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
        x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
        x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
        fixture.cpu.data.ecx = 0x0010u;
        lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS + 0x10u,
            descriptor, sizeof(descriptor));
        if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code[index], sizeof(code[index]),
                &after) || !X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) || lib_memory_compare(fixture.memory +
                X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS + 0x10u, descriptor,
                sizeof(descriptor)) != 0) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_lar_lsl_test_lar_defined_mask(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {0x66u,0x0fu,0x02u,0xc1u,0xf4u};
    static const lib_u8 descriptor[] = {0xffu,0xffu,0,0,0,0x93u,0xcfu,0};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;
    x86_core_soft_cpu_registers after;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profile);
    x86_core_soft_test_cpu_support_descriptor_query_enter_protected(&fixture, 0u);
    x86_core_soft_test_cpu_support_descriptor_query_install_gdt(&fixture);
    fixture.cpu.data.ecx = 0x0010u;
    lib_memory_copy(fixture.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_GDT_ADDRESS + 0x10u,
        descriptor, sizeof(descriptor));
    if (!x86_core_soft_test_cpu_support_descriptor_query_run(&fixture, code, sizeof(code), &after)) return 0;
    return X86_CORE_SOFT_TEST_CPU_SUPPORT_DESCRIPTOR_QUERY_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) &&
        after.data.eax == 0x00c09300u;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_lar_lsl_test_register_forms() ||
        !x86_core_soft_test_cpu_lar_lsl_test_invalid_ldtr_is_negative()) return 1;
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        if (!x86_core_soft_test_cpu_lar_lsl_test_type_presence_privilege(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_attributes_and_memory(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_bp_ss_source(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_sib_source(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_sib_and_overrides(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_visibility(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_rejection(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_source_limit(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_ldt_selector(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_system_type_generations(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_descriptor_bytes_unchanged(profiles[index]) ||
            !x86_core_soft_test_cpu_lar_lsl_test_lar_defined_mask(profiles[index])) {
            lib_c_fprintf(lib_c_stderr, "LAR-LSL:FAIL profile=%u\n",
                profiles[index]);
            return 1;
        }
    }
    lib_c_printf("%s\n", "LAR-LSL:OK");
    return 0;
}
