#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-soft/cpu/cpu_interface.h"

static lib_bool x86_core_soft_test_cpu_valid_cpu_profile(x86_core_base_cpu_profile profile)
{
    return (profile >= X86_CORE_BASE_CPU_PROFILE_8086 &&
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX) ||
        profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
}

static lib_bool x86_core_soft_test_cpu_valid_fpu_profile(x86_core_base_fpu_profile profile)
{
    return profile >= X86_CORE_BASE_FPU_PROFILE_NONE &&
        profile <= X86_CORE_BASE_FPU_PROFILE_80387;
}

static lib_i32 x86_core_soft_test_cpu_verify_metadata(x86_core_soft_cpu_instruction_space space,
    lib_u8 opcode, lib_u8 modrm)
{
    x86_core_soft_cpu_instruction_metadata metadata =
        x86_core_soft_cpu_instruction_metadata_get(space, opcode, modrm);

    return !x86_core_soft_test_cpu_valid_cpu_profile(metadata.minimum_cpu) ||
        !x86_core_soft_test_cpu_valid_fpu_profile(metadata.minimum_fpu);
}

static lib_i32 x86_core_soft_test_cpu_verify_minimum_profiles(void)
{
    x86_core_soft_cpu_instruction_metadata metadata;
    lib_i32 failed = 0;

    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, 0x60u, 0u);
    failed |= !metadata.valid || metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_80186;
    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_0F, 0x80u, 0u);
    failed |= !metadata.valid || metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_80386;
    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE, 0xdbu, 0xe3u);
    failed |= !metadata.valid || metadata.minimum_fpu != X86_CORE_BASE_FPU_PROFILE_8087;
    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, 0xa4u, 0u);
    failed |= !metadata.valid || metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_8086;
    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_0F, 0xa2u, 0u);
    failed |= !metadata.valid ||
        metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_80486SX;

    return failed;
}

lib_i32 main(void)
{
    lib_u32 opcode;
    lib_u32 modrm;
    lib_i32 failed = 0;

    for (opcode = 0u; opcode <= 0xffu; ++opcode) {
        failed |= x86_core_soft_test_cpu_verify_metadata(X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY,
            (lib_u8)opcode, 0u);
        for (modrm = 0u; modrm <= 0xffu; ++modrm) {
            failed |= x86_core_soft_test_cpu_verify_metadata(X86_CORE_SOFT_CPU_INSTRUCTION_0F,
                (lib_u8)opcode, (lib_u8)modrm);
        }
    }
    for (opcode = 0xd8u; opcode <= 0xdfu; ++opcode) {
        for (modrm = 0u; modrm <= 0xffu; ++modrm) {
            x86_core_soft_cpu_instruction_metadata metadata =
                x86_core_soft_cpu_instruction_metadata_get(
                    X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE,
                    (lib_u8)opcode, (lib_u8)modrm);
            failed |= !metadata.valid ||
                metadata.minimum_cpu != X86_CORE_BASE_CPU_PROFILE_8086 ||
                metadata.minimum_fpu != X86_CORE_BASE_FPU_PROFILE_8087;
        }
    }
    for (opcode = 0u; opcode <= 0xffu; ++opcode) {
        x86_core_soft_cpu_instruction_metadata metadata =
            x86_core_soft_cpu_instruction_metadata_get(
                X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE, (lib_u8)opcode, 0u);
        if (opcode < 0xd8u || opcode > 0xdfu) failed |= metadata.valid;
    }
    failed |= x86_core_soft_test_cpu_verify_minimum_profiles();
    if (failed) return 1;
    lib_c_printf("CPU-FPU-METADATA-CLOSURE:OK\n");
    return 0;
}
