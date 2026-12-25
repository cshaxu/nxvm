#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

static lib_bool x86_core_soft_test_cpu_bswap_forms(void)
{
    for (lib_u8 code32 = 0u; code32 != 2u; ++code32) {
        for (lib_u8 address_prefix = 0u; address_prefix != 2u; ++address_prefix) {
            for (lib_u8 reg = 0u; reg != 8u; ++reg) {
                x86_core_soft_test_cpu_support_instruction_fixture fixture;
                x86_core_soft_cpu_registers expected, after;
                lib_u8 code[4], bytes = 0u;
                x86_core_soft_cpu_instruction_lexeme lexeme;

                x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
                fixture.cpu.data.cs.seg.exec.defsize = code32;
                fixture.cpu.data.eflags = 0x8d7u;
                for (lib_u8 index = 0u; index != 8u; ++index)
                    *x86_core_soft_test_cpu_support_instruction_gpr(&fixture.cpu, index) = 0x12345678u + index;
                if (!code32) code[bytes++] = 0x66u;
                if (address_prefix) code[bytes++] = 0x67u;
                code[bytes++] = 0x0fu;
                code[bytes++] = (lib_u8)(0xc8u + reg);
                expected = fixture.cpu;
                *x86_core_soft_test_cpu_support_instruction_gpr(&expected, reg) =
                    ((0x78u + reg) << 24u) | 0x00563412u;
                expected.data.eip = bytes;
                if (!x86_core_soft_cpu_instruction_lexeme_scan(code, bytes,
                        X86_CORE_BASE_CPU_PROFILE_80486SX, code32, &lexeme) ||
                    lexeme.byte_count != bytes ||
                    x86_core_soft_test_cpu_support_instruction_run(&fixture, code, bytes, &after) != LIB_STATUS_OK ||
                    fixture.instructions.data.except != 0u ||
                    lib_memory_compare(&expected, &after, sizeof(after)) != 0)
                    return LIB_FALSE;
                for (lib_u8 available = 0u; available < bytes; ++available) {
                    if (x86_core_soft_cpu_instruction_lexeme_scan(code, available,
                            X86_CORE_BASE_CPU_PROFILE_80486SX, code32, &lexeme))
                        return LIB_FALSE;
                }
            }
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_bswap_rejected_forms(void)
{
    static const lib_u8 word[] = {0x0fu, 0xc8u};
    static const lib_u8 locked[] = {0xf0u, 0x66u, 0x0fu, 0xc8u};
    static const lib_u8 dword[] = {0x66u, 0x0fu, 0xc8u};
    x86_core_soft_test_cpu_support_instruction_fixture fixture;

    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
    if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&fixture, word, sizeof(word), 6u))
        return LIB_FALSE;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
    if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&fixture, locked, sizeof(locked), 6u))
        return LIB_FALSE;
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&fixture, dword, sizeof(dword), 6u);
}

typedef struct x86_core_soft_test_cpu_bswap_fetch_fixture {
    x86_core_soft_test_cpu_support_instruction_fixture instruction;
    lib_u32 fail_at;
    lib_u32 failures;
} x86_core_soft_test_cpu_bswap_fetch_fixture;

static lib_status x86_core_soft_test_cpu_bswap_fetch(void *opaque, lib_u32 address, void *destination,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_bswap_fetch_fixture *fixture = opaque;

    if (!observe_only &&
        (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
         provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) &&
        address <= fixture->fail_at && (lib_u64)address + bytes > fixture->fail_at) {
        ++fixture->failures;
        return LIB_STATUS_IO_ERROR;
    }
    return x86_core_soft_test_cpu_support_instruction_read(&fixture->instruction, address, destination,
        bytes, provenance, observe_only, reset_fetch, cache_control);
}

static lib_bool x86_core_soft_test_cpu_bswap_failed_fetch(void)
{
    static const x86_core_soft_cpu_bus_provider bus = {
        .read_memory = x86_core_soft_test_cpu_bswap_fetch,
        .write_memory = x86_core_soft_test_cpu_support_instruction_write,
        .interrupt_pending = x86_core_soft_test_cpu_support_instruction_interrupt_pending
    };
    static const lib_u8 code[] = {0x66u, 0x67u, 0x0fu, 0xc8u};

    for (lib_u32 fail_at = 0u; fail_at != sizeof(code); ++fail_at) {
        x86_core_soft_test_cpu_bswap_fetch_fixture fixture;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_instruction_prepare_with_bus(&fixture.instruction,
            X86_CORE_BASE_CPU_PROFILE_80486SX, &bus, &fixture);
        fixture.fail_at = fail_at;
        fixture.failures = 0u;
        fixture.instruction.cpu.data.eax = 0x12345678u;
        (void)x86_core_soft_test_cpu_support_instruction_run(&fixture.instruction, code, sizeof(code), &after);
        if (fixture.failures == 0u || !fixture.instruction.fault.valid ||
            fixture.instruction.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
            after.data.eax != 0x12345678u || after.data.eip != 0u ||
            fixture.instruction.writes != 0u) {
            lib_c_fprintf(lib_c_stderr,
                "BSWAP fetch=%u injected=%u fault=%u mask=%x eax=%x eip=%x writes=%u\n",
                fail_at, fixture.failures, fixture.instruction.fault.valid,
                fixture.instruction.fault.exception_mask, after.data.eax,
                after.data.eip, fixture.instruction.writes);
            return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_bswap_profile_metadata(void)
{
    for (lib_u8 opcode = 0xc8u; opcode != 0xd0u; ++opcode) {
        const x86_core_soft_cpu_instruction_metadata metadata =
            x86_core_soft_cpu_instruction_metadata_get(
                X86_CORE_SOFT_CPU_INSTRUCTION_0F, opcode, 0u);
        const lib_u8 code[] = {0x66u, 0x0fu, opcode};
        x86_core_soft_cpu_instruction_lexeme lexeme;

        if (!metadata.valid || metadata.minimum_cpu !=
                X86_CORE_BASE_CPU_PROFILE_80486SX) return LIB_FALSE;
        for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
            profile <= X86_CORE_BASE_CPU_PROFILE_80386; ++profile) {
            if (x86_core_soft_cpu_instruction_lexeme_scan(code, sizeof(code),
                    profile, LIB_FALSE, &lexeme)) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

int main(void)
{
    if (!x86_core_soft_test_cpu_bswap_forms() || !x86_core_soft_test_cpu_bswap_rejected_forms() ||
        !x86_core_soft_test_cpu_bswap_failed_fetch() || !x86_core_soft_test_cpu_bswap_profile_metadata()) {
        lib_c_fprintf(lib_c_stderr, "CPU-BSWAP:FAIL\n");
        return 1;
    }
    lib_c_printf("CPU-BSWAP:OK\n");
    return 0;
}
