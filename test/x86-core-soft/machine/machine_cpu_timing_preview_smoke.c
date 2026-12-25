#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/debug_interface.h"

#define X86_CORE_SOFT_TEST_MACHINE_PREVIEW_RESET_PHYSICAL 0x000ffff0u

typedef struct x86_core_soft_test_machine_preview_publication {
    lib_u64 committed;
    lib_u64 cancelled;
    lib_size trace_count;
} x86_core_soft_test_machine_preview_publication;

static x86_core_soft_test_machine_preview_publication x86_core_soft_test_machine_preview_capture_publication(const x86_core_base_machine_context *machine)
{
    return (x86_core_soft_test_machine_preview_publication){
        machine->transaction.committed_count,
        machine->transaction.cancelled_count,
        machine->trace.count
    };
}

static lib_bool x86_core_soft_test_machine_preview_lexeme(x86_core_base_machine_context *machine,
    x86_core_soft_cpu_instruction_lexeme *lexeme)
{
    return x86_core_soft_cpu_execution_preview_lexeme(machine->executor_cpu_execution,
        lexeme);
}

static lib_status x86_core_soft_test_machine_preview_machine_create(
    const x86_core_base_machine_executor_config *config,
    x86_core_base_machine_context **out_machine)
{
    const x86_core_base_machine_memory_alias_config reset_alias = {
        0xffff0000u, 0x000f0000u, 65536u
    };
    lib_status status = x86_core_base_machine_neutral_create(config, out_machine);

    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_install_memory_aliases(*out_machine,
            &reset_alias, 1u, LIB_FALSE);
    if (status != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(*out_machine);
        *out_machine = LIB_NULL;
    }
    return status;
}

static lib_i32 x86_core_soft_test_machine_preview_expect(const lib_u8 *bytes,
    lib_u8 available_bytes, x86_core_base_cpu_profile profile,
    lib_u8 code_32, lib_u8 expected_bytes,
    lib_u8 expected_components)
{
    x86_core_soft_cpu_instruction_lexeme lexeme;

    return x86_core_soft_cpu_instruction_lexeme_scan(bytes, available_bytes,
        profile, code_32, &lexeme) && lexeme.available &&
        lexeme.byte_count == expected_bytes &&
        lexeme.component_count == expected_components;
}

static lib_i32 x86_core_soft_test_machine_preview_test_layouts(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 mov_imm32[] = {
        0x66u, 0xb8u, 0x78u, 0x56u, 0x34u, 0x12u
    };
    static const lib_u8 mov_sib_disp[] = {
        0x67u, 0x8bu, 0x84u, 0x88u, 0x78u, 0x56u, 0x34u, 0x12u
    };
    static const lib_u8 near_jcc[] = {
        0x0fu, 0x84u, 0x78u, 0x56u, 0x34u, 0x12u
    };
    static const lib_u8 group1_alias[] = { 0x82u, 0xc0u, 0xffu };
    static const lib_u8 clts[] = { 0x0fu, 0x06u };
    static const lib_u8 shld_imm8[] = {
        0x0fu, 0xa4u, 0xc1u, 0x05u
    };
    static const lib_u8 rep_movsb[] = { 0xf3u, 0xa4u };
    static const lib_u8 repeated_operand_prefix[] = {
        0x66u, 0x66u, 0xb8u, 0x78u, 0x56u, 0x34u, 0x12u
    };
    static const lib_u8 repeated_address_prefix[] = {
        0x67u, 0x67u, 0x8au, 0x06u
    };

    return x86_core_soft_test_machine_preview_expect(nop, sizeof(nop), X86_CORE_BASE_CPU_PROFILE_8086,
        LIB_FALSE, 1u, 1u) &&
        x86_core_soft_test_machine_preview_expect(mov_imm32, sizeof(mov_imm32),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect(mov_sib_disp, sizeof(mov_sib_disp),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 5u) &&
        x86_core_soft_test_machine_preview_expect(near_jcc, sizeof(near_jcc),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect(group1_alias, sizeof(group1_alias),
            X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect(group1_alias, sizeof(group1_alias),
            X86_CORE_BASE_CPU_PROFILE_80186, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect(group1_alias, sizeof(group1_alias),
            X86_CORE_BASE_CPU_PROFILE_80286, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect(group1_alias, sizeof(group1_alias),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect(clts, sizeof(clts), X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_TRUE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect(shld_imm8, sizeof(shld_imm8),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect(rep_movsb, sizeof(rep_movsb),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect(repeated_operand_prefix, sizeof(repeated_operand_prefix),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 7u, 4u) &&
        x86_core_soft_test_machine_preview_expect(repeated_address_prefix, sizeof(repeated_address_prefix),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_accumulator_xchg_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0x90u; opcode != 0x98u; ++opcode) {
        const lib_u8 primary[] = {opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile], LIB_FALSE,
            1u, 1u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x91u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x97u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_primary_inc_dec_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0x40u; opcode != 0x50u; ++opcode) {
        const lib_u8 primary[] = {opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile], LIB_FALSE,
            1u, 1u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x40u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x48u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_immediate_register_mov_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (opcode = 0xb0u; opcode != 0xb8u; ++opcode) {
            const lib_u8 byte_immediate[] = {opcode, 0xa5u};
            if (!x86_core_soft_test_machine_preview_expect(byte_immediate, sizeof(byte_immediate),
                profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
        }
        for (opcode = 0xb8u; opcode != 0xc0u; ++opcode) {
            const lib_u8 word_immediate[] = {opcode, 0x34u, 0x12u};
            if (!x86_core_soft_test_machine_preview_expect(word_immediate, sizeof(word_immediate),
                profiles[profile], LIB_FALSE, 3u, 2u)) return 0;
        }
    }
    for (opcode = 0xb0u; opcode != 0xb8u; ++opcode) {
        const lib_u8 byte_immediate[] = {0x66u, opcode, 0xa5u};
        if (!x86_core_soft_test_machine_preview_expect(byte_immediate, sizeof(byte_immediate),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u)) return 0;
    }
    for (opcode = 0xb8u; opcode != 0xc0u; ++opcode) {
        const lib_u8 dword_immediate[] = {0x66u, opcode,
            0x78u, 0x56u, 0x34u, 0x12u};
        if (!x86_core_soft_test_machine_preview_expect(dword_immediate, sizeof(dword_immediate),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_preview_test_accumulator_test_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 byte[] = {0xa8u, 0x80u};
    static const lib_u8 word[] = {0xa9u, 0u, 0x80u};
    static const lib_u8 dword[] = {0x66u, 0xa9u, 0u, 0u, 0u, 0x80u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(byte, sizeof(byte), profiles[profile], LIB_FALSE,
            2u, 2u) || !x86_core_soft_test_machine_preview_expect(word, sizeof(word), profiles[profile],
            LIB_FALSE, 3u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect(dword, sizeof(dword), X86_CORE_BASE_CPU_PROFILE_80386,
        LIB_FALSE, 6u, 3u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_scas_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xaeu; opcode != 0xb0u; ++opcode) {
        const lib_u8 primary[] = {opcode};
        const lib_u8 repe[] = {0xf3u, opcode};
        const lib_u8 repne[] = {0xf2u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(repe, sizeof(repe),
            profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(repne, sizeof(repne), profiles[profile],
            LIB_FALSE, 2u, 2u)) return 0;
    }
    for (opcode = 0xaeu; opcode != 0xb0u; ++opcode) {
        const lib_u8 operand[] = {0x66u, opcode};
        const lib_u8 address[] = {0x67u, opcode};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode};
        const lib_u8 repeated[] = {0xf2u, 0x66u, 0x67u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(operand, sizeof(operand),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(address, sizeof(address),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u)) return 0;
    }
    return 1;
}
static lib_i32 x86_core_soft_test_machine_preview_test_lods_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xacu; opcode != 0xaeu; ++opcode) {
        const lib_u8 primary[] = {opcode};
        const lib_u8 repeated[] = {0xf3u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    }
    for (opcode = 0xacu; opcode != 0xaeu; ++opcode) {
        const lib_u8 operand[] = {0x66u, opcode};
        const lib_u8 address[] = {0x67u, opcode};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode};
        const lib_u8 repeated[] = {0xf3u, 0x66u, 0x67u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(operand, sizeof(operand),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(address, sizeof(address),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u)) return 0;
    }
    return 1;
}
static lib_i32 x86_core_soft_test_machine_preview_test_stos_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xaau; opcode != 0xacu; ++opcode) {
        const lib_u8 primary[] = {opcode};
        const lib_u8 repeated[] = {0xf3u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    }
    for (opcode = 0xaau; opcode != 0xacu; ++opcode) {
        const lib_u8 operand[] = {0x66u, opcode};
        const lib_u8 address[] = {0x67u, opcode};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode};
        const lib_u8 repeated[] = {0xf3u, 0x66u, 0x67u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(operand, sizeof(operand),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(address, sizeof(address),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u)) return 0;
    }
    return 1;
}
static lib_i32 x86_core_soft_test_machine_preview_test_cmps_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xa6u; opcode != 0xa8u; ++opcode) {
        const lib_u8 primary[] = {opcode};
        const lib_u8 repe[] = {0xf3u, opcode};
        const lib_u8 repne[] = {0xf2u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(repe, sizeof(repe),
            profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(repne, sizeof(repne), profiles[profile],
            LIB_FALSE, 2u, 2u)) return 0;
    }
    for (opcode = 0xa6u; opcode != 0xa8u; ++opcode) {
        const lib_u8 operand[] = {0x66u, opcode};
        const lib_u8 address[] = {0x67u, opcode};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode};
        const lib_u8 repeated[] = {0xf2u, 0x66u, 0x67u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(operand, sizeof(operand),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(address, sizeof(address),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_preview_test_movs_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xa4u; opcode != 0xa6u; ++opcode) {
        const lib_u8 primary[] = {opcode};
        const lib_u8 repeated[] = {0xf3u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(primary, sizeof(primary), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    }
    for (opcode = 0xa4u; opcode != 0xa6u; ++opcode) {
        const lib_u8 operand[] = {0x66u, opcode};
        const lib_u8 address[] = {0x67u, opcode};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode};
        const lib_u8 repeated[] = {0xf3u, 0x66u, 0x67u, opcode};
        if (!x86_core_soft_test_machine_preview_expect(operand, sizeof(operand),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(address, sizeof(address),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(repeated, sizeof(repeated),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_preview_test_moffs_mov_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0xa0u; opcode != 0xa4u; ++opcode) {
        const lib_u8 moffs16[] = {opcode, 0x34u, 0x12u};
        if (!x86_core_soft_test_machine_preview_expect(moffs16, sizeof(moffs16), profiles[profile],
            LIB_FALSE, 3u, 2u)) return 0;
    }
    for (opcode = 0xa0u; opcode != 0xa4u; ++opcode) {
        const lib_u8 operand16[] = {0x66u, opcode, 0x34u, 0x12u};
        const lib_u8 address32[] = {0x67u, opcode,
            0x78u, 0x56u, 0x34u, 0x12u};
        const lib_u8 combined[] = {0x66u, 0x67u, opcode,
            0x78u, 0x56u, 0x34u, 0x12u};
        if (!x86_core_soft_test_machine_preview_expect(operand16, sizeof(operand16),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(address32, sizeof(address32),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(combined, sizeof(combined),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 7u, 4u)) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_preview_test_enter_leave_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 enter[] = {0xc8u, 4u, 0u, 2u};
    static const lib_u8 leave[] = {0xc9u};
   lib_u8 profile;


    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(enter, sizeof(enter), profiles[profile], LIB_FALSE,
            4u, 2u) || !x86_core_soft_test_machine_preview_expect(leave, sizeof(leave), profiles[profile],
            LIB_FALSE, 1u, 1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xc8u,4u,0u,1u},
        5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xc9u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_far_return_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 ret[] = {0xcbu};
    static const lib_u8 cleanup[] = {0xcau, 4u, 0u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(ret, sizeof(ret), profiles[profile], LIB_FALSE,
            1u, 1u) || !x86_core_soft_test_machine_preview_expect(cleanup, sizeof(cleanup),
            profiles[profile], LIB_FALSE, 3u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xcbu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xcau, 4u, 0u}, 4u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 3u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_near_return_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 ret[] = {0xc3u};
    static const lib_u8 cleanup[] = {0xc2u, 4u, 0u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(ret, sizeof(ret), profiles[profile], LIB_FALSE,
            1u, 1u) || !x86_core_soft_test_machine_preview_expect(cleanup, sizeof(cleanup),
            profiles[profile], LIB_FALSE, 3u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xc3u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xc2u, 4u, 0u}, 4u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 3u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_group2_immediate_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;
    lib_u8 opcode;
    lib_u8 extension;

    for (opcode = 0xc0u; opcode != 0xc2u; ++opcode)
    for (extension = 0u; extension != 8u; ++extension) {
        const lib_u8 code[] = {opcode,
            (lib_u8)((extension << 3u) | 0xc0u), 1u};
        x86_core_soft_cpu_instruction_lexeme lexeme;
        if (x86_core_soft_cpu_instruction_lexeme_scan(code, sizeof(code),
            X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) ||
            lexeme.available) return 0;
        for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
            if (extension == 6u && profiles[profile] != X86_CORE_BASE_CPU_PROFILE_80486SX) {
                if (x86_core_soft_cpu_instruction_lexeme_scan(code, sizeof(code),
                        profiles[profile], LIB_FALSE, &lexeme) || lexeme.available)
                    return 0;
            } else if (!x86_core_soft_test_machine_preview_expect(code, sizeof(code), profiles[profile],
                    LIB_FALSE, 3u, 3u)) return 0;
        }
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xc1u, 0xc0u, 1u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_les_lds_profiles(void)
{
    static const lib_u8 les[] = {0xc4u,0x06u,0u,0x20u};
    static const lib_u8 lds[] = {0xc5u,0x06u,0u,0x20u};
    static const x86_core_base_cpu_profile profiles[] = { X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386 };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(les,4u,profiles[profile],LIB_FALSE,4u,3u) || !x86_core_soft_test_machine_preview_expect(lds,4u,profiles[profile],LIB_FALSE,4u,3u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xc4u,0x06u,0u,0x20u},5u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,5u,4u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_sreg_push_pop_profiles(void)
{
    static const lib_u8 legacy[] = {0x06u,0x07u,0x0eu,0x16u,0x17u,0x1eu,0x1fu}; static const lib_u8 extended[] = {0xa0u,0xa1u,0xa8u,0xa9u}; static const x86_core_base_cpu_profile p[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386}; lib_u8 i,j;
    for(i=0u;i!=sizeof(p)/sizeof(p[0]);++i) for(j=0u;j!=sizeof(legacy);++j) if(!x86_core_soft_test_machine_preview_expect(&legacy[j],1u,p[i],LIB_FALSE,1u,1u)) return 0;
    for(j=0u;j!=sizeof(extended);++j) { if(!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,extended[j]},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)) return 0; } return 1;
}

static lib_i32 x86_core_soft_test_machine_preview_test_lea_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = { X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386 };
    static const lib_u8 lea[] = {0x8du, 0x40u, 0x10u};
    lib_u8 profile;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(lea, sizeof(lea), profiles[profile], LIB_FALSE, 3u, 3u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x8du,0x40u,0x10u},4u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,4u,4u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x8du,0x46u,0x10u},4u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,4u,4u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_loop_jcxz_profiles(void)
{
    static const lib_u8 opcodes[] = {0xe0u, 0xe1u, 0xe2u, 0xe3u};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){opcodes[opcode], 0u},
                2u, profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xe2u, 0u}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0xe3u, 0u}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_direct_flags_profiles(void)
{
    static const lib_u8 opcodes[] = {0xf5u, 0xf8u, 0xf9u, 0xfcu, 0xfdu};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode)
            if (!x86_core_soft_test_machine_preview_expect(&opcodes[opcode], 1u, profiles[profile],
                LIB_FALSE, 1u, 1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xf8u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0xfdu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_modrm_data_move_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 xchg[] = { 0x86u, 0xc1u };
    static const lib_u8 xchg_memory[] = { 0x87u, 0x06u, 0u, 0x20u };
    static const lib_u8 mov[] = { 0x88u, 0xc1u, 0x89u, 0xc1u,
        0x8au, 0xc1u, 0x8bu, 0xc1u };
    static const lib_u8 mov_memory[] = { 0x8bu, 0x06u, 0u, 0x20u };
    static const lib_u8 sreg_store[] = { 0x8cu, 0xc1u };
    static const lib_u8 sreg_load[] = { 0x8eu, 0xd9u };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        if (!x86_core_soft_test_machine_preview_expect(xchg, sizeof(xchg), profiles[profile], LIB_FALSE,
                2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(xchg_memory, sizeof(xchg_memory), profiles[profile],
                LIB_FALSE, 4u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(mov_memory, sizeof(mov_memory), profiles[profile],
                LIB_FALSE, 4u, 3u) ||
            !x86_core_soft_test_machine_preview_expect(sreg_store, sizeof(sreg_store), profiles[profile],
                LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(sreg_load, sizeof(sreg_load), profiles[profile],
                LIB_FALSE, 2u, 2u)) return 0;
        for (opcode = 0u; opcode != sizeof(mov); opcode += 2u)
            if (!x86_core_soft_test_machine_preview_expect(&mov[opcode], 2u, profiles[profile], LIB_FALSE,
                    2u, 2u)) return 0;
    }
    for (opcode = 0x10u; opcode <= 0x13u; ++opcode)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode, 0xc1u},
                3u, X86_CORE_BASE_CPU_PROFILE_80486SX, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode, 0x06u, 0u, 0x20u},
                5u, X86_CORE_BASE_CPU_PROFILE_80486SX, LIB_FALSE, 5u, 4u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu, 0x13u,
        0x05u, 0u, 0x20u, 0u, 0u}, 9u,
        X86_CORE_BASE_CPU_PROFILE_80486SX, LIB_FALSE, 9u, 6u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x87u, 0xc1u},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x87u, 0x46u, 0x10u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x8bu, 0xc1u},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x8bu, 0x46u, 0x10u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x8cu, 0xc1u},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x8eu, 0x5eu, 0x10u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x8cu, 0xe1u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x8eu, 0xe1u}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_rm_immediate_mov_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 mov8_memory[] = {0xc6u, 0x06u, 0u, 0x20u, 0x5au};
    static const lib_u8 mov16_memory[] = {0xc7u, 0x06u, 0u, 0x20u, 0x34u, 0x12u};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        if (!x86_core_soft_test_machine_preview_expect(mov8_memory, sizeof(mov8_memory), profiles[profile],
                LIB_FALSE, 5u, 4u) ||
            !x86_core_soft_test_machine_preview_expect(mov16_memory, sizeof(mov16_memory), profiles[profile],
                LIB_FALSE, 6u, 4u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xc6u, 0xc0u, 0x5au}, 3u,
                profiles[profile], LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xc7u, 0xc0u, 0x34u, 0x12u},
                4u, profiles[profile], LIB_FALSE, 4u, 3u) ||
            x86_core_soft_cpu_instruction_lexeme_scan(
                (const lib_u8[]){0xc6u, 0xc8u, 0x5au}, 3u,
                profiles[profile], LIB_FALSE, &lexeme) || lexeme.available) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xc7u, 0x06u, 0u,
        0x20u, 0x78u, 0x56u, 0x34u, 0x12u}, 9u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0xc7u, 0x46u, 0x10u,
        0x34u, 0x12u}, 6u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 5u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_shared_prefix_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 segment_prefixes[] = {0x26u, 0x2eu, 0x36u, 0x3eu};
    static const lib_u8 repeat_prefixes[] = {0xf2u, 0xf3u};
    static const lib_u8 size_prefixes[] = {0x66u, 0x67u};
    static const lib_u8 locked_add[] = {0xf0u, 0x01u, 0x06u, 0u, 0x20u};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 prefix;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (prefix = 0u; prefix != sizeof(segment_prefixes); ++prefix)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){segment_prefixes[prefix],
                    0x8au, 0x06u, 0u, 0x20u}, 5u, profiles[profile],
                    LIB_FALSE, 5u, 4u)) return 0;
        for (prefix = 0u; prefix != sizeof(repeat_prefixes); ++prefix)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){repeat_prefixes[prefix],
                    0xa4u}, 2u, profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    }
    for (profile = 0u; profile != 3u; ++profile) {
        for (prefix = 0u; prefix != sizeof(size_prefixes); ++prefix)
            if (x86_core_soft_cpu_instruction_lexeme_scan(
                    (const lib_u8[]){size_prefixes[prefix], 0x8bu, 0xc1u},
                    3u, profiles[profile], LIB_FALSE, &lexeme) || lexeme.available)
                return 0;
        if (x86_core_soft_cpu_instruction_lexeme_scan(locked_add, sizeof(locked_add),
                profiles[profile], LIB_FALSE, &lexeme) || lexeme.available) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x64u, 0x8au, 0x06u, 0u, 0x20u},
        5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x65u, 0x8au, 0x06u, 0u, 0x20u},
        5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x8bu, 0xc1u}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x8bu, 0x46u, 0x10u}, 4u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        !x86_core_soft_cpu_instruction_lexeme_scan(locked_add, sizeof(locked_add),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, &lexeme) && !lexeme.available;
}
static lib_i32 x86_core_soft_test_machine_preview_test_primary_alu_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 base[] = {
        0x00u, 0x08u, 0x10u, 0x18u, 0x20u, 0x28u, 0x30u, 0x38u
    };
    lib_u8 profile;
    lib_u8 operation;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (operation = 0u; operation != sizeof(base); ++operation) {
        const lib_u8 opcode = base[operation];
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){opcode, 0xc1u}, 2u,
                profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){(lib_u8)(opcode + 1u),
                0xc1u}, 2u, profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){(lib_u8)(opcode + 2u),
                0xc1u}, 2u, profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){(lib_u8)(opcode + 3u),
                0xc1u}, 2u, profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){(lib_u8)(opcode + 4u),
                0x5au}, 2u, profiles[profile], LIB_FALSE, 2u, 2u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){(lib_u8)(opcode + 5u),
                0x5au, 0u}, 3u, profiles[profile], LIB_FALSE, 3u, 2u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x01u, 0xc8u}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x01u, 0x46u, 0x10u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x05u, 0x5au, 0u,
        0u, 0u}, 6u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x03u, 0x46u,
        0x10u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 5u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_direct_far_control_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 call_far[] = {0x9au, 0x34u, 0x12u, 0x78u, 0x56u};
    static const lib_u8 jump_far[] = {0xeau, 0x34u, 0x12u, 0x78u, 0x56u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(call_far, sizeof(call_far), profiles[profile],
                LIB_FALSE, 5u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(jump_far, sizeof(jump_far), profiles[profile],
                LIB_FALSE, 5u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x9au, 0x78u, 0x56u,
            0x34u, 0x12u, 0xbcu, 0x9au}, 7u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 7u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xeau, 0x78u, 0x56u,
            0x34u, 0x12u, 0xbcu, 0x9au}, 7u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 7u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x9au, 0x34u,
            0x12u, 0x78u, 0x56u}, 6u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xeau, 0x78u,
            0x56u, 0x34u, 0x12u, 0xbcu, 0x9au}, 8u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x9au,
            0x78u, 0x56u, 0x34u, 0x12u, 0xbcu, 0x9au}, 9u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_direct_near_control_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 call_near[] = {0xe8u, 0x34u, 0x12u};
    static const lib_u8 jump_near[] = {0xe9u, 0x34u, 0x12u};
    static const lib_u8 jump_short[] = {0xebu, 0x80u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(call_near, sizeof(call_near), profiles[profile],
                LIB_FALSE, 3u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(jump_near, sizeof(jump_near), profiles[profile],
                LIB_FALSE, 3u, 2u) ||
            !x86_core_soft_test_machine_preview_expect(jump_short, sizeof(jump_short), profiles[profile],
                LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xe8u,
            0x78u, 0x56u, 0x34u, 0x12u}, 6u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xe9u,
            0x78u, 0x56u, 0x34u, 0x12u}, 6u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0xe9u, 0x34u, 0x12u},
            4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xebu, 0x80u}, 3u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0xe8u,
            0x78u, 0x56u, 0x34u, 0x12u}, 7u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 7u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_near_jcc_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable_profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile < sizeof(unavailable_profiles) /
        sizeof(unavailable_profiles[0]); ++profile)
    for (opcode = 0x80u; opcode != 0x90u; ++opcode)
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){
                0x0fu, opcode, 0u, 0u }, 4u, unavailable_profiles[profile],
                LIB_FALSE, &lexeme) || lexeme.available) return 0;
    for (opcode = 0x80u; opcode != 0x90u; ++opcode) {
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode, 0x34u, 0x12u},
                4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode,
                0x78u, 0x56u, 0x34u, 0x12u}, 6u,
                X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 6u, 3u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0x84u,
            0x78u, 0x56u, 0x34u, 0x12u}, 7u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 7u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x0fu, 0x85u,
            0x34u, 0x12u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 5u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu,
            0x8cu, 0x78u, 0x56u, 0x34u, 0x12u}, 8u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 5u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_setcc_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable_profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile < sizeof(unavailable_profiles) /
        sizeof(unavailable_profiles[0]); ++profile)
    for (opcode = 0x90u; opcode != 0xa0u; ++opcode)
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){
                0x0fu, opcode, 0xc0u }, 3u, unavailable_profiles[profile],
                LIB_FALSE, &lexeme) || lexeme.available) return 0;
    for (opcode = 0x90u; opcode != 0xa0u; ++opcode)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode, 0xc0u},
                3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcode, 0x06u,
                0x34u, 0x12u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_FALSE, 5u, 4u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0x94u, 0xc0u},
            4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x0fu, 0x95u, 0x05u,
            0x78u, 0x56u, 0x34u, 0x12u}, 8u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu, 0x9cu,
            0x05u, 0x78u, 0x56u, 0x34u, 0x12u}, 9u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_bit_test_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable_profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 opcodes[] = {0xa3u, 0xabu, 0xb3u, 0xbbu};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 index;
    lib_u8 extension;

    for (profile = 0u; profile < sizeof(unavailable_profiles) /
        sizeof(unavailable_profiles[0]); ++profile)
    for (index = 0u; index < sizeof(opcodes); ++index)
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){
                0x0fu, opcodes[index], 0xc8u }, 3u, unavailable_profiles[profile],
                LIB_FALSE, &lexeme) || lexeme.available) return 0;
    for (index = 0u; index < sizeof(opcodes); ++index)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[index], 0xc8u},
                3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[index], 0x0eu,
                0x34u, 0x12u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_FALSE, 5u, 4u)) return 0;
    for (extension = 0u; extension != 8u; ++extension) {
        const lib_u8 ba[] = {0x0fu, 0xbau,
            (lib_u8)(0xc0u | (extension << 3u)), 0x1fu};
        const lib_u8 valid = extension >= 4u;
        if (valid != (x86_core_soft_cpu_instruction_lexeme_scan(ba, sizeof(ba),
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, &lexeme) && lexeme.available))
            return 0;
        if (valid && !x86_core_soft_test_machine_preview_expect(ba, sizeof(ba), X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 4u, 4u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, 0xbau, 0x2eu,
            0x34u, 0x12u, 0x1fu}, 6u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 6u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0xabu, 0xc8u},
            4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x0fu, 0xbau, 0x2du,
            0x78u, 0x56u, 0x34u, 0x12u, 0x1fu}, 9u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 6u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu, 0xbbu,
            0x05u, 0x78u, 0x56u, 0x34u, 0x12u}, 9u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_double_shift_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 immediate[] = {0xa4u, 0xacu};
    static const lib_u8 cl[] = {0xa5u, 0xadu};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 index;

    for (profile = 0u; profile < sizeof(unavailable) / sizeof(unavailable[0]); ++profile)
    for (index = 0u; index < sizeof(immediate); ++index)
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){
                0x0fu, immediate[index], 0xc8u, 1u }, 4u, unavailable[profile],
                LIB_FALSE, &lexeme) || lexeme.available) return 0;
    for (index = 0u; index < sizeof(immediate); ++index)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, immediate[index],
                0xc8u, 1u}, 4u, X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_FALSE, 4u, 4u) || !x86_core_soft_test_machine_preview_expect((const lib_u8[]){
                0x0fu, immediate[index], 0x0eu, 0x34u, 0x12u, 1u}, 6u,
                X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 6u, 5u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, cl[index], 0xc8u},
                3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x0fu,0xa4u,0xc8u,1u},
            5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x0fu,0xadu,0x05u,
            0x78u,0x56u,0x34u,0x12u}, 8u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 8u, 5u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){
            0x66u,0x67u,0x0fu,0xacu,0x05u,0x78u,0x56u,0x34u,0x12u,1u},
            10u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 10u, 7u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_bit_scan_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 opcodes[] = {0xbcu, 0xbdu};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 index;

    for (profile = 0u; profile < sizeof(unavailable) / sizeof(unavailable[0]); ++profile)
    for (index = 0u; index < sizeof(opcodes); ++index)
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){
                0x0fu, opcodes[index], 0xc8u }, 3u, unavailable[profile],
                LIB_FALSE, &lexeme) || lexeme.available) return 0;
    for (index = 0u; index < sizeof(opcodes); ++index)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[index], 0xc8u},
                3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) ||
            !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[index], 0x0eu,
                0x34u, 0x12u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386,
                LIB_FALSE, 5u, 4u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x0fu,0xbcu,0xc8u},
            4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x0fu,0xbdu,0x05u,
            0x78u,0x56u,0x34u,0x12u}, 8u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 8u, 5u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){
            0x66u,0x67u,0x0fu,0xbcu,0x05u,0x78u,0x56u,0x34u,0x12u},
            9u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_movx_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {X86_CORE_BASE_CPU_PROFILE_80186,X86_CORE_BASE_CPU_PROFILE_80286};
    static const lib_u8 opcodes[] = {0xb6u,0xb7u,0xbeu,0xbfu};
    x86_core_soft_cpu_instruction_lexeme lexeme; lib_u8 profile,index;
    for(profile=0u;profile<sizeof(unavailable)/sizeof(unavailable[0]);++profile)
    for(index=0u;index<sizeof(opcodes);++index)
        if(x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,opcodes[index],0xc8u},3u,unavailable[profile],LIB_FALSE,&lexeme)||lexeme.available)return 0;
    for(index=0u;index<sizeof(opcodes);++index)
        if(!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,opcodes[index],0xc8u},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u)||!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,opcodes[index],0x0eu,0x34u,0x12u},5u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,5u,4u))return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x0fu,0xb7u,0xc8u},4u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,4u,4u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x0fu,0xbeu,0x05u,0x78u,0x56u,0x34u,0x12u},8u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,8u,5u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x67u,0x0fu,0xbfu,0x05u,0x78u,0x56u,0x34u,0x12u},9u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,9u,6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_imul2_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {X86_CORE_BASE_CPU_PROFILE_80186,X86_CORE_BASE_CPU_PROFILE_80286};
    x86_core_soft_cpu_instruction_lexeme lexeme; lib_u8 profile;
    for(profile=0u;profile<sizeof(unavailable)/sizeof(unavailable[0]);++profile)
        if(x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,0xafu,0xc8u},3u,unavailable[profile],LIB_FALSE,&lexeme)||lexeme.available)return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,0xafu,0xc8u},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,0xafu,0x0eu,0x34u,0x12u},5u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,5u,4u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x0fu,0xafu,0xc8u},4u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,4u,4u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x0fu,0xafu,0x05u,0x78u,0x56u,0x34u,0x12u},8u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,8u,5u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x67u,0x0fu,0xafu,0x05u,0x78u,0x56u,0x34u,0x12u},9u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,9u,6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_system_selector_group_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 extension;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (extension = 0u; extension < 6u; ++extension)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, 0x00u,
                    (lib_u8)(0xc0u | (extension << 3u))}, 3u,
                    profiles[profile], LIB_FALSE, 3u, 3u)) return 0;
        for (extension = 6u; extension < 8u; ++extension)
            if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    0x00u, (lib_u8)(extension << 3u)}, 3u,
                    profiles[profile], LIB_FALSE, &lexeme) || lexeme.available ||
                x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    0x00u, (lib_u8)((extension << 3u) | 6u), 0u, 0u}, 5u,
                    profiles[profile], LIB_FALSE, &lexeme) || lexeme.available) return 0;
    }
    return x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
            0x00u, 0xc0u}, 3u, X86_CORE_BASE_CPU_PROFILE_80186, LIB_FALSE,
            &lexeme) == LIB_FALSE && !lexeme.available;
}
static lib_i32 x86_core_soft_test_machine_preview_test_system_group_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 legal_memory[] = {0x0fu, 0x01u, 0x06u, 0u, 0x20u};
    static const lib_u8 legal_register[] = {0x0fu, 0x01u, 0xe0u};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 extension;

    if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu}, 1u,
            X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, 1u, 1u) ||
        x86_core_soft_cpu_instruction_lexeme_scan(legal_memory, sizeof(legal_memory),
            X86_CORE_BASE_CPU_PROFILE_80186, LIB_FALSE, &lexeme) || lexeme.available)
        return 0;
    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(legal_memory, sizeof(legal_memory), profiles[profile],
                LIB_FALSE, 5u, 4u) || !x86_core_soft_test_machine_preview_expect(legal_register,
                sizeof(legal_register), profiles[profile], LIB_FALSE, 3u, 3u) ||
                !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, 0x01u, 0xf0u},
                3u, profiles[profile], LIB_FALSE, 3u, 3u)) return 0;
    for (extension = 5u; extension < 8u; extension += 2u)
        for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
            if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    0x01u, (lib_u8)(extension << 3u)}, 3u,
                    profiles[profile], LIB_FALSE, &lexeme) || lexeme.available ||
                x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    0x01u, (lib_u8)((extension << 3u) | 6u), 0u, 0u}, 5u,
                    profiles[profile], LIB_FALSE, &lexeme) || lexeme.available) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0x01u,
            0x06u, 0u, 0x20u}, 6u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 6u, 5u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,
            0x0fu, 0x01u, 0x05u, 0u, 0x20u, 0u, 0u}, 8u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 5u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_test_mov_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 opcodes[] = {0x24u, 0x26u};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 opcode;
    lib_u8 index;

    for (profile = 0u; profile < sizeof(unavailable) / sizeof(unavailable[0]); ++profile)
        for (opcode = 0u; opcode < sizeof(opcodes); ++opcode)
            if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    opcodes[opcode], 0xf0u}, 3u, unavailable[profile], LIB_TRUE,
                    &lexeme) || lexeme.available) return 0;
    for (opcode = 0u; opcode < sizeof(opcodes); ++opcode) {
        for (index = 6u; index < 8u; ++index)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[opcode],
                    (lib_u8)(0xc0u | (index << 3u))}, 3u,
                    X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 3u, 3u)) return 0;
        for (index = 0u; index < 6u; ++index)
            if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    opcodes[opcode], (lib_u8)(0xc0u | (index << 3u))},
                    3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, &lexeme) ||
                    lexeme.available) return 0;
        if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                opcodes[opcode], 0x06u, 0u, 0x20u}, 5u,
                X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, &lexeme) || lexeme.available)
            return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0x24u,
            0xf0u}, 4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x0fu, 0x26u,
            0xf8u}, 4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 4u, 4u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu, 0x26u,
            0xf0u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE, 5u, 5u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_lss_lfs_lgs_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 opcodes[] = {0xb2u, 0xb4u, 0xb5u};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile < sizeof(unavailable) / sizeof(unavailable[0]); ++profile)
        for (opcode = 0u; opcode < sizeof(opcodes); ++opcode)
            if (x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    opcodes[opcode], 0x06u, 0u, 0x20u}, 5u,
                    unavailable[profile], LIB_FALSE, &lexeme) || lexeme.available)
                return 0;
    for (opcode = 0u; opcode < sizeof(opcodes); ++opcode)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu, opcodes[opcode],
                    0x06u, 0u, 0x20u}, 5u, X86_CORE_BASE_CPU_PROFILE_80386,
                    LIB_FALSE, 5u, 4u) ||
                x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,
                    opcodes[opcode], 0xc0u}, 3u, X86_CORE_BASE_CPU_PROFILE_80386,
                    LIB_FALSE, &lexeme) || lexeme.available)
            return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x0fu, 0xb2u,
            0x06u, 0u, 0x20u}, 6u, X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_FALSE, 6u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x0fu, 0xb4u,
            0x05u, 0x78u, 0x56u, 0x34u, 0x12u}, 8u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 8u, 5u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x0fu, 0xb5u,
            0x05u, 0x78u, 0x56u, 0x34u, 0x12u}, 9u,
            X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 9u, 6u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_debug_mov_profiles(void)
{
    static const x86_core_base_cpu_profile unavailable[]={X86_CORE_BASE_CPU_PROFILE_80186,X86_CORE_BASE_CPU_PROFILE_80286};
    static const lib_u8 opcodes[]={0x21u,0x23u},valid[]={0u,1u,2u,3u,6u,7u};
    x86_core_soft_cpu_instruction_lexeme lexeme;lib_u8 p,o,i;
    for(p=0u;p<sizeof(unavailable)/sizeof(unavailable[0]);++p)for(o=0u;o<sizeof(opcodes);++o)if(x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,opcodes[o],0xc0u},3u,unavailable[p],LIB_FALSE,&lexeme)||lexeme.available)return 0;
    for(o=0u;o<sizeof(opcodes);++o){for(i=0u;i<sizeof(valid);++i)if(!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x0fu,opcodes[o],(lib_u8)(0xc0u|(valid[i]<<3u))},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_TRUE,3u,3u))return 0;for(i=4u;i<6u;++i)if(x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,opcodes[o],(lib_u8)(0xc0u|(i<<3u))},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_TRUE,&lexeme)||lexeme.available)return 0;}
    return !(x86_core_soft_cpu_instruction_lexeme_scan((const lib_u8[]){0x0fu,0x21u,0x00u},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_TRUE,&lexeme)||lexeme.available);
}
static lib_i32 x86_core_soft_test_machine_preview_test_short_jcc_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0x70u; opcode != 0x80u; ++opcode)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){opcode, 0x80u}, 2u,
                profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x74u, 0x80u}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x75u, 0x7fu}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x7cu, 0u}, 4u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_scalar_io_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 immediate[] = { 0xe4u, 0xe5u, 0xe6u, 0xe7u };
    static const lib_u8 dx[] = { 0xecu, 0xedu, 0xeeu, 0xefu };
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (opcode = 0u; opcode != sizeof(immediate); ++opcode)
            if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){immediate[opcode], 0x5au},
                    2u, profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
        for (opcode = 0u; opcode != sizeof(dx); ++opcode)
            if (!x86_core_soft_test_machine_preview_expect(&dx[opcode], 1u, profiles[profile], LIB_FALSE,
                    1u, 1u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xe5u, 0x5au},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xe7u, 0x5au}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xedu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xefu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_string_io_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;
    lib_u8 opcode;

    for (opcode = 0x6cu; opcode != 0x70u; ++opcode)
        if (x86_core_soft_cpu_instruction_lexeme_scan(&opcode, 1u,
                X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) ||
            lexeme.available) return 0;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (opcode = 0x6cu; opcode != 0x70u; ++opcode)
        if (!x86_core_soft_test_machine_preview_expect(&opcode, 1u, profiles[profile], LIB_FALSE,
                1u, 1u) || !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xf3u,
                opcode}, 2u, profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x6du}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x6cu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0x6fu}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xf3u, 0x66u, 0x67u, 0x6du},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_push_immediate_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 push_iw[] = { 0x68u, 0x34u, 0x12u };
    static const lib_u8 push_ib[] = { 0x6au, 0x80u };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    lib_u8 profile;

    if (x86_core_soft_cpu_instruction_lexeme_scan(push_iw, sizeof(push_iw),
            X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) ||
        lexeme.available || x86_core_soft_cpu_instruction_lexeme_scan(push_ib,
            sizeof(push_ib), X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE,
            &lexeme) || lexeme.available) return 0;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(push_iw, sizeof(push_iw), profiles[profile],
                LIB_FALSE, 3u, 2u) || !x86_core_soft_test_machine_preview_expect(push_ib,
                sizeof(push_ib), profiles[profile], LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x68u, 0x78u,
        0x56u, 0x34u, 0x12u}, 6u, X86_CORE_BASE_CPU_PROFILE_80386,
        LIB_FALSE, 6u, 3u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,
        0x6au, 0x80u}, 3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE,
        3u, 3u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0x68u,
        0x34u, 0x12u}, 4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE,
        4u, 3u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u,
        0x6au, 0x80u}, 4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE,
        4u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_gpr_push_pop_profiles(void)
{
    static const x86_core_base_cpu_profile p[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386}; lib_u8 i;
    for (i=0u;i!=sizeof(p)/sizeof(p[0]);++i) if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x50u},1u,p[i],LIB_FALSE,1u,1u)||!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x58u},1u,p[i],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x50u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x58u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_pushf_popf_profiles(void)
{
    static const x86_core_base_cpu_profile p[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386}; lib_u8 i;
    for (i=0u;i!=sizeof(p)/sizeof(p[0]);++i) if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x9cu},1u,p[i],LIB_FALSE,1u,1u)||!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x9du},1u,p[i],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x9cu},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x9du},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_hlt_profiles(void)
{
    static const x86_core_base_cpu_profile p[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386}; lib_u8 i;
    for (i=0u;i!=sizeof(p)/sizeof(p[0]);++i) if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xf4u},1u,p[i],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xf4u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0xf4u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_cli_sti_profiles(void)
{
    static const x86_core_base_cpu_profile p[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386}; lib_u8 i;
    for (i=0u;i!=sizeof(p)/sizeof(p[0]);++i) if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xfau},1u,p[i],LIB_FALSE,1u,1u)||!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xfbu},1u,p[i],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xfau},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0xfbu},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_lahf_sahf_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386};
    lib_u8 profile;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x9fu},1u,profiles[profile],LIB_FALSE,1u,1u) || !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x9eu},1u,profiles[profile],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x9fu},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0x9eu},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_xlat_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386};
    lib_u8 profile;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xd7u},1u,profiles[profile],LIB_FALSE,1u,1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0xd7u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x26u,0xd7u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_decimal_adjust_profiles(void)
{
    static const lib_u8 simple[] = {0x27u,0x2fu,0x37u,0x3fu};
    static const x86_core_base_cpu_profile profiles[] = {X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386};
    lib_u8 profile; lib_u8 opcode;
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        for (opcode = 0u; opcode != sizeof(simple); ++opcode)
            if (!x86_core_soft_test_machine_preview_expect(&simple[opcode],1u,profiles[profile],LIB_FALSE,1u,1u)) return 0;
        if (!x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xd4u,10u},2u,profiles[profile],LIB_FALSE,2u,2u) || !x86_core_soft_test_machine_preview_expect((const lib_u8[]){0xd5u,10u},2u,profiles[profile],LIB_FALSE,2u,2u)) return 0;
    }
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0xd4u,10u},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u,0xd5u,10u},3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_lar_lsl_profiles(void)
{
    static const lib_u8 lar[] = {0x0fu,0x02u,0xc1u};
    static const lib_u8 lsl[] = {0x0fu,0x03u,0xc1u};
    x86_core_soft_cpu_instruction_lexeme lexeme;

    if (x86_core_soft_cpu_instruction_lexeme_scan(lar,3u,
        X86_CORE_BASE_CPU_PROFILE_80186,LIB_FALSE,&lexeme) || lexeme.available)
        return 0;
    return x86_core_soft_test_machine_preview_expect(lar,3u,X86_CORE_BASE_CPU_PROFILE_80286,LIB_FALSE,3u,3u) &&
        x86_core_soft_test_machine_preview_expect(lsl,3u,X86_CORE_BASE_CPU_PROFILE_80286,LIB_FALSE,3u,3u) &&
        x86_core_soft_test_machine_preview_expect(lar,3u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_pusha_popa_profiles(void)
{
    static const lib_u8 pusha[] = {0x60u};
    static const lib_u8 popa[] = {0x61u};
    x86_core_soft_cpu_instruction_lexeme lexeme;

    if (x86_core_soft_cpu_instruction_lexeme_scan(pusha,1u,X86_CORE_BASE_CPU_PROFILE_8086,LIB_FALSE,&lexeme)||lexeme.available||x86_core_soft_cpu_instruction_lexeme_scan(popa,1u,X86_CORE_BASE_CPU_PROFILE_8086,LIB_FALSE,&lexeme)||lexeme.available) return 0;
    return x86_core_soft_test_machine_preview_expect(pusha,1u,X86_CORE_BASE_CPU_PROFILE_80186,LIB_FALSE,1u,1u)&&x86_core_soft_test_machine_preview_expect(popa,1u,X86_CORE_BASE_CPU_PROFILE_80186,LIB_FALSE,1u,1u)&&x86_core_soft_test_machine_preview_expect(pusha,1u,X86_CORE_BASE_CPU_PROFILE_80286,LIB_FALSE,1u,1u)&&x86_core_soft_test_machine_preview_expect(popa,1u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,1u,1u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x60u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x61u},2u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,2u,2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_imul_immediate_profiles(void)
{
    static const lib_u8 iw[] = {0x69u,0xc1u,0xfeu,0xffu};
    static const lib_u8 ib[] = {0x6bu,0xc1u,0xfeu};
    x86_core_soft_cpu_instruction_lexeme lexeme;

    if (x86_core_soft_cpu_instruction_lexeme_scan(iw,sizeof(iw),X86_CORE_BASE_CPU_PROFILE_8086,LIB_FALSE,&lexeme)||lexeme.available||x86_core_soft_cpu_instruction_lexeme_scan(ib,sizeof(ib),X86_CORE_BASE_CPU_PROFILE_8086,LIB_FALSE,&lexeme)||lexeme.available) return 0;
    return x86_core_soft_test_machine_preview_expect(iw,sizeof(iw),X86_CORE_BASE_CPU_PROFILE_80186,LIB_FALSE,4u,3u)&&x86_core_soft_test_machine_preview_expect(ib,sizeof(ib),X86_CORE_BASE_CPU_PROFILE_80186,LIB_FALSE,3u,3u)&&x86_core_soft_test_machine_preview_expect(iw,sizeof(iw),X86_CORE_BASE_CPU_PROFILE_80286,LIB_FALSE,4u,3u)&&x86_core_soft_test_machine_preview_expect(ib,sizeof(ib),X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,3u,3u)&&x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x69u,0xc1u,0xfeu,0xffu,0xffu,0xffu},7u,X86_CORE_BASE_CPU_PROFILE_80386,LIB_FALSE,7u,4u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_bound_profiles(void)
{
    static const lib_u8 bound[] = {0x62u, 0x06u, 0u, 0x20u};
    x86_core_soft_cpu_instruction_lexeme lexeme;

    if (x86_core_soft_cpu_instruction_lexeme_scan(bound, sizeof(bound),
        X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) || lexeme.available)
        return 0;
    return x86_core_soft_test_machine_preview_expect(bound, sizeof(bound), X86_CORE_BASE_CPU_PROFILE_80186,
        LIB_FALSE, 4u, 3u) && x86_core_soft_test_machine_preview_expect(bound, sizeof(bound),
        X86_CORE_BASE_CPU_PROFILE_80286, LIB_FALSE, 4u, 3u) &&
        x86_core_soft_test_machine_preview_expect(bound, sizeof(bound), X86_CORE_BASE_CPU_PROFILE_80386,
        LIB_FALSE, 4u, 3u) && x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u,0x62u,0x06u,0u,0x20u},5u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 5u, 4u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_arpl_profiles(void)
{
    static const lib_u8 arpl[] = {0x63u, 0xc0u};
    x86_core_soft_cpu_instruction_lexeme lexeme;

    if (x86_core_soft_cpu_instruction_lexeme_scan(arpl, sizeof(arpl),
        X86_CORE_BASE_CPU_PROFILE_8086, LIB_FALSE, &lexeme) || lexeme.available ||
        x86_core_soft_cpu_instruction_lexeme_scan(arpl, sizeof(arpl),
        X86_CORE_BASE_CPU_PROFILE_80186, LIB_FALSE, &lexeme) || lexeme.available)
        return 0;
    return x86_core_soft_test_machine_preview_expect(arpl, sizeof(arpl), X86_CORE_BASE_CPU_PROFILE_80286,
        LIB_FALSE, 2u, 2u) && x86_core_soft_test_machine_preview_expect(arpl, sizeof(arpl),
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_iret_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 iret[] = {0xcfu};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(iret, sizeof(iret), profiles[profile],
            LIB_FALSE, 1u, 1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xcfu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0xcfu}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_int3_into_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 int3[] = {0xccu};
    static const lib_u8 into[] = {0xceu};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(int3, sizeof(int3), profiles[profile],
            LIB_FALSE, 1u, 1u) || !x86_core_soft_test_machine_preview_expect(into, sizeof(into),
            profiles[profile], LIB_FALSE, 1u, 1u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xccu}, 2u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 2u, 2u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0xceu}, 3u,
        X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u);
}

static lib_i32 x86_core_soft_test_machine_preview_test_int_immediate_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    static const lib_u8 interrupt[] = {0xcdu, 0x31u};
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_machine_preview_expect(interrupt, sizeof(interrupt), profiles[profile],
            LIB_FALSE, 2u, 2u)) return 0;
    return x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0xcdu, 0x31u},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x67u, 0xcdu, 0x31u},
        3u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 3u, 3u) &&
        x86_core_soft_test_machine_preview_expect((const lib_u8[]){0x66u, 0x67u, 0xcdu, 0x31u},
        4u, X86_CORE_BASE_CPU_PROFILE_80386, LIB_FALSE, 4u, 4u);
}
static lib_i32 x86_core_soft_test_machine_preview_test_group3_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile_index;
    lib_u8 extension;

    for (profile_index = 0u; profile_index != sizeof(profiles) / sizeof(profiles[0]);
        ++profile_index)
    for (extension = 0u; extension != 8u; ++extension) {
        lib_u8 f6[] = { 0xf6u,
            (lib_u8)((extension << 3u) | 0xc0u), 0xa5u };
        lib_u8 f7[] = { 0xf7u,
            (lib_u8)((extension << 3u) | 0xc0u),
            0x78u, 0x56u, 0x34u, 0x12u };
        x86_core_soft_cpu_instruction_lexeme lexeme;
        const lib_u8 operand_bytes = profiles[profile_index] >=
            X86_CORE_BASE_CPU_PROFILE_80386 ? 4u : 2u;
        const lib_u8 code_32 = profiles[profile_index] >=
            X86_CORE_BASE_CPU_PROFILE_80386 ? LIB_TRUE : LIB_FALSE;
        const lib_u8 invalid = extension == 1u &&
            profiles[profile_index] != X86_CORE_BASE_CPU_PROFILE_80486SX;

        if (invalid) {
            if (x86_core_soft_cpu_instruction_lexeme_scan(f6, sizeof(f6),
                profiles[profile_index], code_32, &lexeme) || lexeme.available ||
                x86_core_soft_cpu_instruction_lexeme_scan(f7, sizeof(f7),
                profiles[profile_index], code_32, &lexeme) || lexeme.available)
                return 0;
        } else if (!x86_core_soft_test_machine_preview_expect(f6, sizeof(f6), profiles[profile_index],
            code_32, extension <= 1u ? 3u : 2u,
            extension <= 1u ? 3u : 2u) || !x86_core_soft_test_machine_preview_expect(f7, sizeof(f7),
            profiles[profile_index], code_32, extension <= 1u ?
            (lib_u8)(2u + operand_bytes) : 2u,
            extension <= 1u ? 3u : 2u)) return 0;
    }
    return 1;
}
static lib_i32 x86_core_soft_test_machine_preview_test_group45_profiles(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    lib_u8 profile_index;
    lib_u8 extension;

    for (profile_index = 0u; profile_index != sizeof(profiles) / sizeof(profiles[0]);
        ++profile_index)
    for (extension = 0u; extension != 8u; ++extension) {
        lib_u8 fe[] = { 0xfeu, (lib_u8)((extension << 3u) | 0xc0u) };
        lib_u8 ff_register[] = { 0xffu,
            (lib_u8)((extension << 3u) | 0xc0u) };
        lib_u8 ff_memory[] = { 0xffu,
            (lib_u8)((extension << 3u) | 0x06u), 0u, 0x40u };
        x86_core_soft_cpu_instruction_lexeme lexeme;
        const lib_u8 fe_valid = extension <= 1u;
        const lib_u8 ff_register_valid = extension <= 2u || extension == 4u ||
            extension == 6u;
        const lib_u8 ff_memory_valid = extension <= 6u;

        if (fe_valid != (x86_core_soft_cpu_instruction_lexeme_scan(fe, sizeof(fe),
            profiles[profile_index], LIB_FALSE, &lexeme) && lexeme.available) ||
            ff_register_valid != (x86_core_soft_cpu_instruction_lexeme_scan(ff_register,
            sizeof(ff_register), profiles[profile_index], LIB_FALSE, &lexeme) &&
            lexeme.available) || ff_memory_valid !=
            (x86_core_soft_cpu_instruction_lexeme_scan(ff_memory, sizeof(ff_memory),
            profiles[profile_index], LIB_FALSE, &lexeme) && lexeme.available)) return 0;
        if (fe_valid && !x86_core_soft_test_machine_preview_expect(fe, sizeof(fe), profiles[profile_index],
            LIB_FALSE, 2u, 2u)) return 0;
        if (ff_register_valid && !x86_core_soft_test_machine_preview_expect(ff_register, sizeof(ff_register),
            profiles[profile_index], LIB_FALSE, 2u, 2u)) return 0;
        if (ff_memory_valid && !x86_core_soft_test_machine_preview_expect(ff_memory, sizeof(ff_memory),
            profiles[profile_index], LIB_FALSE, 4u, 3u)) return 0;
    }
    return 1;
}
static lib_i32 x86_core_soft_test_machine_preview_test_unavailable(void)
{
    static const lib_u8 truncated[] = { 0x8bu };
    static const lib_u8 legacy_operand_prefix[] = { 0x66u, 0x90u };
    static const lib_u8 invalid_opcode[] = { 0xd6u };
    static const lib_u8 locked_nop[] = { 0xf0u, 0x90u };
    x86_core_soft_cpu_instruction_lexeme lexeme;

    return !x86_core_soft_cpu_instruction_lexeme_scan(truncated,
            sizeof(truncated), X86_CORE_BASE_CPU_PROFILE_80386, LIB_TRUE,
            &lexeme) && !lexeme.available &&
        !x86_core_soft_cpu_instruction_lexeme_scan(legacy_operand_prefix,
            sizeof(legacy_operand_prefix), X86_CORE_BASE_CPU_PROFILE_80286,
            LIB_FALSE, &lexeme) && !lexeme.available &&
        !x86_core_soft_cpu_instruction_lexeme_scan(invalid_opcode,
            sizeof(invalid_opcode), X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_TRUE, &lexeme) && !lexeme.available &&
        !x86_core_soft_cpu_instruction_lexeme_scan(locked_nop,
            sizeof(locked_nop), X86_CORE_BASE_CPU_PROFILE_80386,
            LIB_TRUE, &lexeme) && !lexeme.available;
}

static lib_i32 x86_core_soft_test_machine_preview_test_cpu_fetch_nonpublication(void)
{
    static const lib_u8 program[] = { 0x0fu, 0x84u, 0x78u, 0x56u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_base_machine_observation before = { 0 };
    x86_core_base_machine_observation after = { 0 };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_soft_test_machine_preview_publication publication;
    x86_core_soft_test_machine_preview_publication publication_after;
    lib_i32 failed = x86_core_soft_test_machine_preview_machine_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_PREVIEW_RESET_PHYSICAL, program,
            sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_capture_observation(machine, &before) != LIB_STATUS_OK;

    if (!failed) {
        publication = x86_core_soft_test_machine_preview_capture_publication(machine);
        failed |= !x86_core_soft_test_machine_preview_lexeme(machine, &lexeme) || !lexeme.available ||
            lexeme.byte_count != sizeof(program) || lexeme.component_count != 3u ||
            x86_core_base_machine_capture_observation(machine, &after) != LIB_STATUS_OK ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
        if (!failed) {
            publication_after = x86_core_soft_test_machine_preview_capture_publication(machine);
            failed |= publication_after.committed != publication.committed ||
                publication_after.cancelled != publication.cancelled ||
                publication_after.trace_count != publication.trace_count;
        }
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_preview_test_limited_fetch_nonpublication(void)
{
    static const lib_u8 program[] = { 0x0fu, 0x84u, 0x78u, 0x56u };
    static const lib_u8 incomplete[] = { 0x66u, 0x0fu, 0x84u, 0x78u };
    /* Load a real 16-bit code descriptor at the last four bytes of RAM. */
    static const lib_u8 load_gdt[] = { 0x0fu, 0x01u, 0x16u, 0x00u, 0x03u };
    static const lib_u8 gdtr[] = { 0x0fu, 0u, 0u, 0x04u, 0u, 0u };
    static const lib_u8 gdt[] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
        0xffu, 0xffu, 0xfcu, 0xffu, 0xffu, 0x9au, 0u, 0u
    };
    x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = { [X86_CORE_BASE_CPU_DEBUG_EIP] = 0x0200u }
    };
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_base_cpu_state cpu;
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_base_machine_observation before = { 0 };
    x86_core_base_machine_observation after = { 0 };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_soft_test_machine_preview_publication publication;
    x86_core_soft_test_machine_preview_publication publication_after;
    lib_i32 failed = x86_core_soft_test_machine_preview_machine_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0200u, load_gdt,
            sizeof(load_gdt)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0300u, gdtr,
            sizeof(gdtr)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x0400u, gdt,
            sizeof(gdt)) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result) !=
            LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_CR0,
            1u) != LIB_STATUS_OK;

    entry.mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
        X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP);
    entry.values[X86_CORE_BASE_CPU_DEBUG_CS] = 8u;
    entry.values[X86_CORE_BASE_CPU_DEBUG_EIP] = 0u;
    if (!failed) failed |= x86_core_base_machine_debug_patch_registers(machine, &entry) !=
        LIB_STATUS_OK || x86_core_base_machine_get_cpu_state(machine, &cpu) !=
        LIB_STATUS_OK || cpu.cs_base != 0x00fffffcu || cpu.eip != 0u ||
        x86_core_base_machine_memory_write(machine, 0x00fffffcu, program,
            sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_capture_observation(machine, &before) != LIB_STATUS_OK;

    if (!failed) {
        publication = x86_core_soft_test_machine_preview_capture_publication(machine);
        /* Four real bytes are enough for this complete 16-bit Jcc; no read
         * beyond RAM is necessary just to fill a diagnostic window. */
        failed |= !x86_core_soft_test_machine_preview_lexeme(machine, &lexeme) || !lexeme.available ||
            lexeme.byte_count != sizeof(program) ||
            x86_core_base_machine_capture_observation(machine, &after) != LIB_STATUS_OK ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
        if (!failed) {
            publication_after = x86_core_soft_test_machine_preview_capture_publication(machine);
            failed |= publication_after.committed != publication.committed ||
                publication_after.cancelled != publication.cancelled ||
                publication_after.trace_count != publication.trace_count;
        }
    }
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x00fffffcu,
        incomplete, sizeof(incomplete)) != LIB_STATUS_OK ||
        x86_core_base_machine_capture_observation(machine, &before) != LIB_STATUS_OK;
    if (!failed) {
        publication = x86_core_soft_test_machine_preview_capture_publication(machine);
        failed |= x86_core_soft_test_machine_preview_lexeme(machine, &lexeme) || lexeme.available ||
            x86_core_base_machine_capture_observation(machine, &after) != LIB_STATUS_OK ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0;
        publication_after = x86_core_soft_test_machine_preview_capture_publication(machine);
        failed |= publication_after.committed != publication.committed ||
            publication_after.cancelled != publication.cancelled ||
            publication_after.trace_count != publication.trace_count;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_preview_test_taken_jcc_target(void)
{
    static const lib_u8 program[] = { 0x75u, 0xfeu };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_base_machine_observation before = { 0 };
    x86_core_base_machine_observation after = { 0 };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_state cpu;
    lib_u32 flags = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_preview_machine_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_PREVIEW_RESET_PHYSICAL, program,
            sizeof(program)) != LIB_STATUS_OK;

    if (!failed) {
        if (x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                &flags) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                flags & ~X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            x86_core_base_machine_get_cpu_state(machine, &cpu) != LIB_STATUS_OK ||
            cpu.eip != 0xfff0u) {
            failed = 1;
        } else if (x86_core_base_machine_capture_observation(machine, &before) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_preview_lexeme(
                machine, &lexeme) || !lexeme.available ||
            lexeme.byte_count != 2u || lexeme.component_count != 2u ||
            x86_core_base_machine_capture_observation(machine, &after) != LIB_STATUS_OK ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0) {
            failed = 1;
        }
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_preview_test_taken_near_jcc_target(void)
{
    static const lib_u8 program[] = {
        0x66u, 0x0fu, 0x84u, 0x02u, 0x00u, 0x00u, 0x00u,
        0x90u, 0x90u, 0xf4u
    };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_base_machine_observation before = { 0 };
    x86_core_base_machine_observation after = { 0 };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_state cpu;
    lib_u32 flags = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_preview_machine_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_PREVIEW_RESET_PHYSICAL, program,
            sizeof(program)) != LIB_STATUS_OK;

    if (!failed) {
        if (x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                &flags) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS,
                flags | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 1u ||
            x86_core_base_machine_get_cpu_state(machine, &cpu) != LIB_STATUS_OK ||
            cpu.eip != 0xfff9u) {
            failed = 1;
        } else if (x86_core_base_machine_capture_observation(machine, &before) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_preview_lexeme(
                machine, &lexeme) || !lexeme.available ||
            lexeme.byte_count != 1u || lexeme.component_count != 1u ||
            x86_core_base_machine_capture_observation(machine, &after) != LIB_STATUS_OK ||
            lib_memory_compare(&before, &after, sizeof(before)) != 0) {
            failed = 1;
        }
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}
static lib_i32 x86_core_soft_test_machine_preview_test_cr_mov_mod_quirk(void)
{
    static const lib_u8 programs[][7] = {
        {0x0fu,0x20u,0x05u,0x78u,0x56u,0x34u,0x12u},
        {0x0fu,0x22u,0x05u,0x78u,0x56u,0x34u,0x12u}
    };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .cpu_80386_cr_mov_ignores_mod=LIB_TRUE};
    x86_core_soft_cpu_instruction_lexeme lexeme;
    x86_core_base_machine_context *machine=LIB_NULL; lib_u8 index;
    lib_i32 failed=x86_core_soft_test_machine_preview_machine_create(&config,&machine)!=LIB_STATUS_OK||
        machine==LIB_NULL||
        x86_core_base_machine_freeze_execution_providers(machine)!=LIB_STATUS_OK||
        x86_core_base_machine_reset(machine)!=LIB_STATUS_OK;
    for(index=0u;!failed&&index<2u;++index) {
        failed|=x86_core_soft_cpu_instruction_lexeme_scan(programs[index],7u,
            X86_CORE_BASE_CPU_PROFILE_80386,LIB_TRUE,&lexeme)||
            x86_core_base_machine_memory_write(machine,X86_CORE_SOFT_TEST_MACHINE_PREVIEW_RESET_PHYSICAL,programs[index],7u)!=LIB_STATUS_OK||
            !x86_core_soft_test_machine_preview_lexeme(machine,&lexeme)||
            !lexeme.available||lexeme.byte_count!=3u||lexeme.component_count!=3u;
    }
    x86_core_base_machine_destroy(machine); return failed;
}

lib_i32 main(void)
{
    if (!x86_core_soft_test_machine_preview_test_layouts()) return 2;
    if (!x86_core_soft_test_machine_preview_test_unavailable()) return 3;
    if (!x86_core_soft_test_machine_preview_test_accumulator_xchg_profiles()) return 13;
    if (!x86_core_soft_test_machine_preview_test_primary_inc_dec_profiles()) return 12;
    if (!x86_core_soft_test_machine_preview_test_immediate_register_mov_profiles()) return 14;
    if (!x86_core_soft_test_machine_preview_test_moffs_mov_profiles()) return 15;
    if (!x86_core_soft_test_machine_preview_test_movs_profiles()) return 16;
    if (!x86_core_soft_test_machine_preview_test_cmps_profiles()) return 17;
    if (!x86_core_soft_test_machine_preview_test_stos_profiles()) return 18;
    if (!x86_core_soft_test_machine_preview_test_lods_profiles()) return 19;
    if (!x86_core_soft_test_machine_preview_test_scas_profiles()) return 20;
    if (!x86_core_soft_test_machine_preview_test_accumulator_test_profiles()) return 21;
    if (!x86_core_soft_test_machine_preview_test_group2_immediate_profiles()) return 22;
    if (!x86_core_soft_test_machine_preview_test_near_return_profiles()) return 23;
    if (!x86_core_soft_test_machine_preview_test_far_return_profiles()) return 24;
    if (!x86_core_soft_test_machine_preview_test_enter_leave_profiles()) return 25;
    if (!x86_core_soft_test_machine_preview_test_int_immediate_profiles()) return 26;
    if (!x86_core_soft_test_machine_preview_test_int3_into_profiles()) return 27;
    if (!x86_core_soft_test_machine_preview_test_iret_profiles()) return 28;
    if (!x86_core_soft_test_machine_preview_test_arpl_profiles()) return 29;
    if (!x86_core_soft_test_machine_preview_test_bound_profiles()) return 30;
    if (!x86_core_soft_test_machine_preview_test_imul_immediate_profiles()) return 31;
    if (!x86_core_soft_test_machine_preview_test_pusha_popa_profiles()) return 32;
    if (!x86_core_soft_test_machine_preview_test_lar_lsl_profiles()) return 33;
    if (!x86_core_soft_test_machine_preview_test_decimal_adjust_profiles()) return 35;
    if (!x86_core_soft_test_machine_preview_test_xlat_profiles()) return 36;
    if (!x86_core_soft_test_machine_preview_test_lahf_sahf_profiles()) return 37;
    if (!x86_core_soft_test_machine_preview_test_cli_sti_profiles()) return 38;
    if (!x86_core_soft_test_machine_preview_test_hlt_profiles()) return 39;
    if (!x86_core_soft_test_machine_preview_test_pushf_popf_profiles()) return 40;
    if (!x86_core_soft_test_machine_preview_test_gpr_push_pop_profiles()) return 41;
    if (!x86_core_soft_test_machine_preview_test_sreg_push_pop_profiles()) return 42;
    if (!x86_core_soft_test_machine_preview_test_direct_flags_profiles()) return 43;
    if (!x86_core_soft_test_machine_preview_test_loop_jcxz_profiles()) return 44;
    if (!x86_core_soft_test_machine_preview_test_lea_profiles()) return 45;
    if (!x86_core_soft_test_machine_preview_test_modrm_data_move_profiles()) return 46;
    if (!x86_core_soft_test_machine_preview_test_push_immediate_profiles()) return 47;
    if (!x86_core_soft_test_machine_preview_test_string_io_profiles()) return 48;
    if (!x86_core_soft_test_machine_preview_test_scalar_io_profiles()) return 49;
    if (!x86_core_soft_test_machine_preview_test_short_jcc_profiles()) return 50;
    if (!x86_core_soft_test_machine_preview_test_direct_near_control_profiles()) return 51;
    if (!x86_core_soft_test_machine_preview_test_direct_far_control_profiles()) return 52;
    if (!x86_core_soft_test_machine_preview_test_primary_alu_profiles()) return 53;
    if (!x86_core_soft_test_machine_preview_test_shared_prefix_profiles()) return 54;
    if (!x86_core_soft_test_machine_preview_test_rm_immediate_mov_profiles()) return 55;
    if (!x86_core_soft_test_machine_preview_test_near_jcc_profiles()) return 56;
    if (!x86_core_soft_test_machine_preview_test_setcc_profiles()) return 57;
    if (!x86_core_soft_test_machine_preview_test_bit_test_profiles()) return 58;
    if (!x86_core_soft_test_machine_preview_test_double_shift_profiles()) return 59;
    if (!x86_core_soft_test_machine_preview_test_bit_scan_profiles()) return 60;
    if (!x86_core_soft_test_machine_preview_test_movx_profiles()) return 61;
    if (!x86_core_soft_test_machine_preview_test_imul2_profiles()) return 62;
    if (!x86_core_soft_test_machine_preview_test_debug_mov_profiles()) return 63;
    if (!x86_core_soft_test_machine_preview_test_test_mov_profiles()) return 65;
    if (!x86_core_soft_test_machine_preview_test_system_group_profiles()) return 66;
    if (!x86_core_soft_test_machine_preview_test_system_selector_group_profiles()) return 67;
    if (!x86_core_soft_test_machine_preview_test_lss_lfs_lgs_profiles()) return 64;
    if (!x86_core_soft_test_machine_preview_test_les_lds_profiles()) return 34;
    if (!x86_core_soft_test_machine_preview_test_group3_profiles()) return 10;
    if (!x86_core_soft_test_machine_preview_test_group45_profiles()) return 11;
    if (x86_core_soft_test_machine_preview_test_cpu_fetch_nonpublication()) return 4;
    if (x86_core_soft_test_machine_preview_test_limited_fetch_nonpublication()) return 5;
    if (x86_core_soft_test_machine_preview_test_taken_jcc_target()) return 6;
    if (x86_core_soft_test_machine_preview_test_taken_near_jcc_target()) return 7;
    if (x86_core_soft_test_machine_preview_test_cr_mov_mod_quirk()) return 9;
    lib_c_printf("CPU-TIMING-PREVIEW:OK\n");
    lib_c_printf("GROUP3-PREVIEW-PROFILES:OK\n");
    lib_c_printf("GROUP45-PREVIEW-PROFILES:OK\n");
    lib_c_printf("PRIMARY-INC-DEC-PREVIEW-PROFILES:OK\n");
    lib_c_printf("ACCUMULATOR-XCHG-PREVIEW-PROFILES:OK\n");
    lib_c_printf("IMMEDIATE-REGISTER-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("MOFFS-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("MOVS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("CMPS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("STOS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LODS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SCAS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("ACCUMULATOR-TEST-PREVIEW-PROFILES:OK\n");
    lib_c_printf("GROUP2-IMMEDIATE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("NEAR-RETURN-PREVIEW-PROFILES:OK\n");
    lib_c_printf("FAR-RETURN-PREVIEW-PROFILES:OK\n");
    lib_c_printf("ENTER-LEAVE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("INT-IMMEDIATE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("INT3-INTO-PREVIEW-PROFILES:OK\n");
    lib_c_printf("IRET-PREVIEW-PROFILES:OK\n");
    lib_c_printf("ARPL-PREVIEW-PROFILES:OK\n");
    lib_c_printf("BOUND-PREVIEW-PROFILES:OK\n");
    lib_c_printf("IMUL-IMMEDIATE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("PUSHA-POPA-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LAR-LSL-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LES-LDS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DECIMAL-ADJUST-PREVIEW-PROFILES:OK\n");
    lib_c_printf("XLAT-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LAHF-SAHF-PREVIEW-PROFILES:OK\n");
    lib_c_printf("CLI-STI-PREVIEW-PROFILES:OK\n");
    lib_c_printf("HLT-PREVIEW-PROFILES:OK\n");
    lib_c_printf("PUSHF-POPF-PREVIEW-PROFILES:OK\n");
    lib_c_printf("GPR-PUSH-POP-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SREG-PUSH-POP-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DIRECT-FLAGS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LOOP-JCXZ-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LEA-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SIGN-EXTEND-PREVIEW-PROFILES:OK\n");
    lib_c_printf("XCHG-MODRM-PREVIEW-PROFILES:OK\n");
    lib_c_printf("GPR-MOV-MODRM-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SREG-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("MODRM-DATA-MOVE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("PUSH-IMMEDIATE-PREVIEW-PROFILES:OK\n");
    lib_c_printf("STRING-IO-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SCALAR-IO-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SHORT-JCC-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DIRECT-NEAR-CONTROL-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DIRECT-FAR-CONTROL-PREVIEW-PROFILES:OK\n");
    lib_c_printf("PRIMARY-ALU-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SHARED-PREFIX-PREVIEW-PROFILES:OK\n");
    lib_c_printf("RM-IMMEDIATE-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("NEAR-JCC-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SETCC-PREVIEW-PROFILES:OK\n");
    lib_c_printf("BIT-TEST-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DOUBLE-SHIFT-PREVIEW-PROFILES:OK\n");
    lib_c_printf("BIT-SCAN-PREVIEW-PROFILES:OK\n");
    lib_c_printf("MOVX-PREVIEW-PROFILES:OK\n");
    lib_c_printf("IMUL2-PREVIEW-PROFILES:OK\n");
    lib_c_printf("DEBUG-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("CONTROL-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("LSS-LFS-LGS-PREVIEW-PROFILES:OK\n");
    lib_c_printf("TEST-MOV-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SYSTEM-GROUP-PREVIEW-PROFILES:OK\n");
    lib_c_printf("SYSTEM-SELECTOR-GROUP-PREVIEW-PROFILES:OK\n");
    lib_c_printf("CPU-LEXEME-PROFILE-BOUNDARY:OK\n");
    return 0;
}
