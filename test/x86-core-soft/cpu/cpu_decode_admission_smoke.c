#include "lib/types/memory_interface.h"
#include "support/cpu_bus_fixture.h"
#include "lib/types/file_interface.h"

typedef struct x86_core_soft_test_cpu_decode_fixture {
    x86_core_soft_test_cpu_support_bus_fixture bus;
    lib_u32 fail_address;
    lib_u32 required_reads;
    lib_u32 data_reads;
    lib_u32 operand_reads;
    lib_u32 injected;
    lib_u32 injected_address;
    lib_bool fail_required;
    lib_bool fail_prefetch;
} x86_core_soft_test_cpu_decode_fixture;

static lib_status x86_core_soft_test_cpu_decode_read(void *opaque, lib_u32 address, void *destination,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_decode_fixture *fixture = (x86_core_soft_test_cpu_decode_fixture *)opaque;

    if (!observe_only) {
        if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
            (fixture->fail_prefetch &&
             provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH)) {
            if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH)
                ++fixture->required_reads;
            if (fixture->fail_required && address <= fixture->fail_address &&
                (lib_u64)address + bytes > fixture->fail_address) {
                ++fixture->injected;
                fixture->injected_address = address;
                return LIB_STATUS_IO_ERROR;
            }
        } else if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA) {
            ++fixture->data_reads;
            if (address <= 0x400u && (lib_u64)address + bytes > 0x400u)
                ++fixture->operand_reads;
        }
    }
    return x86_core_soft_test_cpu_support_bus_read(&fixture->bus, address, destination, bytes, provenance,
        observe_only, reset_fetch, cache_control);
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_decode_provider = {
    .read_memory = x86_core_soft_test_cpu_decode_read,
    .write_memory = x86_core_soft_test_cpu_support_bus_write,
    .ports = {x86_core_soft_test_cpu_support_bus_port, x86_core_soft_test_cpu_support_bus_complete},
    .interrupt_pending = x86_core_soft_test_cpu_support_bus_pending,
    .acknowledge_interrupt = x86_core_soft_test_cpu_support_bus_acknowledge,
    .extension_command = x86_core_soft_test_cpu_support_bus_extension,
    .special_cycle = x86_core_soft_test_cpu_support_bus_special_cycle,
    .cancel_special_cycle = x86_core_soft_test_cpu_support_bus_cancel_special_cycle
};

static void x86_core_soft_test_cpu_decode_prepare(x86_core_soft_test_cpu_decode_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    lib_memory_set(fixture, 0, sizeof(*fixture));
    x86_core_soft_test_cpu_support_bus_prepare(&fixture->bus, profile);
    fixture->bus.execution.bus = &x86_core_soft_test_cpu_decode_provider;
    fixture->bus.execution.bus_context = fixture;
    fixture->bus.cpu.data.idtr.limit = 0u;
}

/* These decode cases deliberately leave protected-mode exception delivery
 * unconfigured. The CPU keeps source classification internally, but its
 * observable terminal result is resident shutdown, not a host fault. */
static lib_bool x86_core_soft_test_cpu_decode_expect_shutdown(const x86_core_soft_test_cpu_decode_fixture *fixture, lib_u32 eip)
{
    return x86_core_soft_cpu_is_shutdown(&fixture->bus.execution) &&
        !fixture->bus.execution.stop_requested && fixture->bus.faults == 0u &&
        fixture->bus.instructions.data.except == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        fixture->bus.cpu.data.eip == eip;
}

/* One table covers the complete unchecked-call class and each required suffix
 * byte. Providers distinguish failed fetch from any dependent operand effect. */
static lib_i32 x86_core_soft_test_cpu_decode_failed_suffixes(void)
{
    static const struct {
        const char *name;
        lib_u8 code[7];
        lib_u8 bytes;
        lib_bool requires_386;
    } cases[] = {
        { "TEST", {0x85u,0x06u,0x00u,0x04u}, 4u, LIB_FALSE },
        { "XCHG", {0x87u,0x06u,0x00u,0x04u}, 4u, LIB_FALSE },
        { "MOV-store", {0x89u,0x06u,0x00u,0x04u}, 4u, LIB_FALSE },
        { "MOV-load", {0x8bu,0x06u,0x00u,0x04u}, 4u, LIB_FALSE },
        { "LEA", {0x8du,0x06u,0x00u,0x04u}, 4u, LIB_FALSE },
        { "CALL-far", {0x9au,0x00u,0x02u,0x00u,0x00u}, 5u, LIB_FALSE },
        { "RET", {0xc2u,0x02u,0x00u}, 3u, LIB_FALSE },
        { "RETF", {0xcau,0x02u,0x00u}, 3u, LIB_FALSE },
        { "INT", {0xcdu,0x20u}, 2u, LIB_FALSE },
        { "AAM", {0xd4u,0x0au}, 2u, LIB_FALSE },
        { "AAD", {0xd5u,0x0au}, 2u, LIB_FALSE },
        { "JCXZ", {0xe3u,0x02u}, 2u, LIB_FALSE },
        { "JMP", {0xe9u,0x02u,0x00u}, 3u, LIB_FALSE },
        { "JZ-short", {0x74u,0x02u}, 2u, LIB_FALSE },
        { "JNZ-short", {0x75u,0x02u}, 2u, LIB_FALSE },
        { "LOOPNZ", {0xe0u,0x02u}, 2u, LIB_FALSE },
        { "LOOPZ", {0xe1u,0x02u}, 2u, LIB_FALSE },
        { "LOOP", {0xe2u,0x02u}, 2u, LIB_FALSE },
        { "CALL-near", {0xe8u,0x02u,0x00u}, 3u, LIB_FALSE },
        { "JZ-near16", {0x0fu,0x84u,0x02u,0x00u}, 4u, LIB_TRUE },
        { "JNZ-near16", {0x0fu,0x85u,0x02u,0x00u}, 4u, LIB_TRUE },
        { "JZ-near32", {0x66u,0x0fu,0x84u,0x02u,0,0,0}, 7u, LIB_TRUE },
        { "JNZ-near32", {0x66u,0x0fu,0x85u,0x02u,0,0,0}, 7u, LIB_TRUE },
        { "CALL-near32", {0x66u,0xe8u,0x02u,0,0,0}, 6u, LIB_TRUE },
        { "JMP-near32", {0x66u,0xe9u,0x02u,0,0,0}, 6u, LIB_TRUE },
        { "JECXZ", {0x67u,0xe3u,0x02u}, 3u, LIB_TRUE },
        { "SETZ-memory", {0x0fu,0x94u,0x06u,0x00u,0x04u}, 5u, LIB_TRUE }
    };

    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
            if (cases[index].requires_386 &&
                profile < X86_CORE_BASE_CPU_PROFILE_80386) continue;
            for (lib_u8 fail_byte = 1u; fail_byte < cases[index].bytes; ++fail_byte) {
                x86_core_soft_test_cpu_decode_fixture fixture;
                x86_core_soft_cpu_registers before;

                x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
                fixture.bus.execution.prefetch_capacity = 1u;
                fixture.fail_required = LIB_TRUE;
                fixture.fail_address = fixture.bus.cpu.data.eip + fail_byte;
                lib_memory_copy(fixture.bus.memory + fixture.bus.cpu.data.eip,
                    cases[index].code, cases[index].bytes);
                before = fixture.bus.cpu;
                x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                if (fixture.injected != 1u || fixture.data_reads != 0u ||
                    fixture.bus.writes != 0u || fixture.bus.completions != 0u ||
                    fixture.bus.faults != 1u ||
                    fixture.bus.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                    fixture.bus.fault.exception_code != fixture.injected_address ||
                    fixture.bus.fault.point.eip != before.data.eip ||
                    lib_memory_compare(&before, &fixture.bus.cpu, sizeof(before))) {
                    lib_c_printf("decode suffix: %s profile=%u byte=%u\n",
                        cases[index].name, (lib_u32)profile, (lib_u32)fail_byte);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_family_lengths(void)
{
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        lib_u8 legal_bytes = profile == X86_CORE_BASE_CPU_PROFILE_80286 ? 10u :
            profile >= X86_CORE_BASE_CPU_PROFILE_80386 ? 15u : 32u;

        for (lib_u8 over = 0u; over != 2u; ++over) {
            for (lib_u8 cached = 0u; cached != 2u; ++cached) {
                x86_core_soft_test_cpu_decode_fixture fixture;
                lib_u8 bytes = legal_bytes + over;
                lib_u32 start;
                lib_bool rejected = over && profile >= X86_CORE_BASE_CPU_PROFILE_80286;

                x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
                start = fixture.bus.cpu.data.eip;
                if (!cached) fixture.bus.execution.prefetch_capacity = 1u;
                lib_memory_set(fixture.bus.memory + start, 0x26u, bytes - 1u);
                fixture.bus.memory[start + bytes - 1u] = 0x90u;
                x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                if ((rejected && !x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, start)) ||
                    (!rejected && (fixture.bus.instructions.data.except != 0u ||
                        fixture.bus.faults != 0u || fixture.bus.cpu.data.eip != start + bytes))) {
                    lib_c_printf("decode length: profile=%u bytes=%u cached=%u mask=%u\n",
                        (lib_u32)profile, (lib_u32)bytes, (lib_u32)cached,
                        fixture.bus.instructions.data.except);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_endpoint_publication(void)
{
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        x86_core_soft_test_cpu_decode_fixture fixture;
        lib_u32 next = profile >= X86_CORE_BASE_CPU_PROFILE_80286 ? 0x10000u : 0u;

        x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
        fixture.bus.cpu.data.eip = 0xffffu;
        fixture.bus.memory[0x7ffu] = 0x90u;
        /* NOP must not validate a pointer that it never dereferences. */
        fixture.bus.cpu.data.ss.limit = 0u;
        x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        if (fixture.bus.faults || fixture.bus.cpu.data.eip != next) return 1;
        if (profile >= X86_CORE_BASE_CPU_PROFILE_80286) {
            x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
            if (!x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, next)) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_component_lengths(void)
{
    static const struct {
        lib_u8 code[9];
        lib_u8 bytes;
        lib_bool later;
    } cases[] = {
        {{0xb8u,0x34u,0x12u}, 3u, LIB_FALSE},
        {{0x8bu,0x06u,0x00u,0x04u}, 4u, LIB_FALSE},
        {{0x66u,0xb8u,0x34u,0x12u,0x78u,0x56u}, 6u, LIB_TRUE},
        {{0x67u,0x8bu,0x84u,0x25u,0x00u,0x04u,0x00u,0x00u}, 8u, LIB_TRUE},
        {{0x66u,0x67u,0x8bu,0x84u,0x25u,0x00u,0x04u,0x00u,0x00u}, 9u, LIB_TRUE}
    };

    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80286;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        lib_u8 limit = profile == X86_CORE_BASE_CPU_PROFILE_80286 ? 10u : 15u;

        for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
            if (cases[index].later && profile < X86_CORE_BASE_CPU_PROFILE_80386)
                continue;
            for (lib_u8 over = 0u; over != 2u; ++over) {
                x86_core_soft_test_cpu_decode_fixture fixture;
                lib_u8 prefixes = limit + over - cases[index].bytes;
                lib_bool rejected = over != 0u;
                lib_u32 start;

                x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
                start = fixture.bus.cpu.data.eip;
                lib_memory_set(fixture.bus.memory + start, 0x26u, prefixes);
                lib_memory_copy(fixture.bus.memory + start + prefixes,
                    cases[index].code, cases[index].bytes);
                x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                if ((rejected && (!x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, start) ||
                    fixture.data_reads || fixture.bus.writes)) ||
                    (!rejected && (fixture.bus.instructions.data.except != 0u ||
                        fixture.bus.cpu.data.eip != start + limit))) return 1;
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_wrapped_immediate(void)
{
    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_8086;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        x86_core_soft_test_cpu_decode_fixture fixture;

        x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
        fixture.bus.cpu.data.eip = 0xffffu;
        fixture.bus.memory[0x7ffu] = 0xb8u;
        fixture.bus.memory[0u] = 0x34u;
        fixture.bus.memory[1u] = 0x12u;
        x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
        if (profile < X86_CORE_BASE_CPU_PROFILE_80286) {
            if (fixture.bus.faults || fixture.bus.cpu.data.eip != 2u ||
                fixture.bus.cpu.data.ax != 0x1234u ||
                fixture.bus.instructions.data.oplen != 3u ||
                lib_memory_compare(fixture.bus.instructions.data.opcodes,
                    (const lib_u8[]){0xb8u,0x34u,0x12u}, 3u)) return 1;
        } else if (!x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, 0xffffu) ||
            fixture.bus.cpu.data.ax != 0x3210u) return 1;
    }
    return 0;
}

typedef struct x86_core_soft_test_cpu_decode_paging_fixture {
    x86_core_soft_test_cpu_decode_fixture decode;
    lib_u8 memory[0x5000];
    lib_u32 runtime_page_one_reads;
} x86_core_soft_test_cpu_decode_paging_fixture;

static lib_status x86_core_soft_test_cpu_decode_paging_read(void *opaque, lib_u32 address,
    void *destination, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_decode_paging_fixture *fixture = (x86_core_soft_test_cpu_decode_paging_fixture *)opaque;

    (void)reset_fetch;
    if ((lib_u64)address + bytes > sizeof(fixture->memory))
        return LIB_STATUS_IO_ERROR;
    if (!observe_only && (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
        provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) && address >= 0x4000u)
        ++fixture->runtime_page_one_reads;
    lib_memory_copy(destination, fixture->memory + address, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_cpu_decode_paging_write(void *opaque, lib_u32 address,
    const void *source, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_decode_paging_fixture *fixture = (x86_core_soft_test_cpu_decode_paging_fixture *)opaque;

    (void)provenance;
    if ((lib_u64)address + bytes > sizeof(fixture->memory))
        return LIB_STATUS_IO_ERROR;
    lib_memory_copy(fixture->memory + address, source, bytes);
    return LIB_STATUS_OK;
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_decode_paging_provider = {
    .read_memory = x86_core_soft_test_cpu_decode_paging_read,
    .write_memory = x86_core_soft_test_cpu_decode_paging_write,
    .ports = {x86_core_soft_test_cpu_support_bus_port, x86_core_soft_test_cpu_support_bus_complete},
    .interrupt_pending = x86_core_soft_test_cpu_support_bus_pending,
    .acknowledge_interrupt = x86_core_soft_test_cpu_support_bus_acknowledge,
    .extension_command = x86_core_soft_test_cpu_support_bus_extension,
    .special_cycle = x86_core_soft_test_cpu_support_bus_special_cycle,
    .cancel_special_cycle = x86_core_soft_test_cpu_support_bus_cancel_special_cycle
};

static lib_i32 x86_core_soft_test_cpu_decode_page_boundary(void)
{
    for (lib_u8 immediate = 0u; immediate != 2u; ++immediate) {
        for (lib_u8 mapped = 0u; mapped != 2u; ++mapped) {
            x86_core_soft_test_cpu_decode_paging_fixture fixture;
            x86_core_soft_cpu_instruction_lexeme lexeme;
            lib_u32 pde = 0x2007u;
            lib_u32 ptes[] = {0x3007u, mapped ? 0x4007u : 0u};
            x86_core_soft_cpu_registers before;
            lib_u8 before_tables[0x1008];

            lib_memory_set(&fixture, 0, sizeof(fixture));
            x86_core_soft_test_cpu_decode_prepare(&fixture.decode, X86_CORE_BASE_CPU_PROFILE_80386);
            fixture.decode.bus.execution.bus = &x86_core_soft_test_cpu_decode_paging_provider;
            fixture.decode.bus.execution.bus_context = &fixture;
            fixture.decode.bus.cpu.data.cr0 = X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_PG;
            fixture.decode.bus.cpu.data.cr3 = 0x1000u;
            fixture.decode.bus.cpu.data.eip = 0xfffu;
            lib_memory_copy(fixture.memory + 0x1000u, &pde, sizeof(pde));
            lib_memory_copy(fixture.memory + 0x2000u, ptes, sizeof(ptes));
            fixture.memory[0x3fffu] = immediate ? 0xb8u : 0x90u;
            fixture.memory[0x4000u] = 0x34u;
            fixture.memory[0x4001u] = 0x12u;
            before = fixture.decode.bus.cpu;
            lib_memory_copy(before_tables, fixture.memory + 0x1000u, sizeof(before_tables));
            if (x86_core_soft_cpu_execution_preview_lexeme(&fixture.decode.bus.execution,
                    &lexeme) != (!immediate || mapped) ||
                lib_memory_compare(&before, &fixture.decode.bus.cpu, sizeof(before)) ||
                lib_memory_compare(before_tables, fixture.memory + 0x1000u,
                    sizeof(before_tables))) return 1;
            x86_core_soft_cpu_execution_refresh(&fixture.decode.bus.execution);
            if (immediate && !mapped) {
                if (!x86_core_soft_test_cpu_decode_expect_shutdown(&fixture.decode, 0xfffu) ||
                    fixture.decode.bus.cpu.data.cr2 != 0x1000u ||
                    fixture.decode.bus.cpu.data.eip != 0xfffu) return 1;
            } else if (fixture.decode.bus.faults ||
                fixture.decode.bus.cpu.data.eip != (immediate ? 0x1002u : 0x1000u) ||
                fixture.runtime_page_one_reads != (immediate ? 1u : 0u) ||
                (immediate && fixture.decode.bus.cpu.data.ax != 0x1234u)) return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_privileged_operands(void)
{
    static const lib_u8 forms[][5] = {
        {0x0fu,0x00u,0x16u,0x00u,0x04u}, /* LLDT */
        {0x0fu,0x00u,0x1eu,0x00u,0x04u}, /* LTR */
        {0x0fu,0x01u,0x16u,0x00u,0x04u}, /* LGDT */
        {0x0fu,0x01u,0x1eu,0x00u,0x04u}  /* LIDT */
    };

    for (x86_core_base_cpu_profile profile = X86_CORE_BASE_CPU_PROFILE_80286;
        profile <= X86_CORE_BASE_CPU_PROFILE_80486SX; ++profile) {
        for (lib_size index = 0u; index < sizeof(forms) / sizeof(forms[0]); ++index) {
            for (lib_u8 mode = 0u; mode <
                (profile >= X86_CORE_BASE_CPU_PROFILE_80386 ? 3u : 1u); ++mode) {
                x86_core_soft_test_cpu_decode_fixture fixture;
                lib_u32 start;
                lib_u32 entry;

                x86_core_soft_test_cpu_decode_prepare(&fixture, profile);
                entry = fixture.bus.cpu.data.eip;
                fixture.bus.cpu.data.cr0 = X86_CORE_BASE_VCPU_CR0_PE;
                if (mode == 2u) fixture.bus.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
                else {
                    fixture.bus.cpu.data.cs.selector = 0x0bu;
                    fixture.bus.cpu.data.cs.dpl = 3u;
                    fixture.bus.cpu.data.ds.selector = 0x13u;
                    fixture.bus.cpu.data.ds.dpl = 3u;
                }
                start = fixture.bus.cpu.data.eip;
                if (mode == 1u) {
                    fixture.bus.cpu.data.cs.seg.exec.defsize = LIB_TRUE;
                    fixture.bus.memory[start++] = 0x67u;
                }
                lib_memory_copy(fixture.bus.memory + start,
                    forms[index], sizeof(forms[index]));
                x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
                /* The deliberately invalid IDT rejects delivery. Operand reads
                    * must be absent before CPU-owned resident shutdown. */
                if ((mode != 2u && fixture.data_reads != 0u) || fixture.operand_reads != 0u ||
                    !x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, entry) ||
                    fixture.bus.cpu.data.ldtr.selector != 0u ||
                    fixture.bus.cpu.data.tr.selector != 0u) {
                    lib_c_printf("privileged: profile=%u mode=%u form=%u reads=%u mask=%X\n",
                        (lib_u32)profile, (lib_u32)mode, (lib_u32)index,
                        fixture.data_reads, fixture.bus.instructions.data.except);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_sx_feature_fetch_failures(void)
{
    static const struct {
        const char *name;
        lib_u8 code[4];
        lib_u8 bytes;
        lib_bool memory;
    } forms[] = {
        {"CLI", {0xfau}, 1u, LIB_FALSE}, {"STI", {0xfbu}, 1u, LIB_FALSE},
        {"PUSHF", {0x9cu}, 1u, LIB_FALSE}, {"POPF", {0x9du}, 1u, LIB_FALSE},
        {"IRET", {0xcfu}, 1u, LIB_FALSE}, {"INT", {0xcdu, 0x21u}, 2u, LIB_FALSE},
        {"INT1", {0xf1u}, 1u, LIB_FALSE},
        {"AAM", {0xd4u, 10u}, 2u, LIB_FALSE},
        {"AAM-zero", {0xd4u, 0u}, 2u, LIB_FALSE},
        {"AAD", {0xd5u, 10u}, 2u, LIB_FALSE},
        {"AAD-zero", {0xd5u, 0u}, 2u, LIB_FALSE},
        {"UMOV-store-byte", {0x0fu, 0x10u, 0xc0u}, 3u, LIB_FALSE},
        {"UMOV-store-word", {0x0fu, 0x11u, 0xc0u}, 3u, LIB_FALSE},
        {"UMOV-load-byte", {0x0fu, 0x12u, 0xc0u}, 3u, LIB_FALSE},
        {"UMOV-load-word", {0x0fu, 0x13u, 0xc0u}, 3u, LIB_FALSE},
        {"UMOV-store-byte-memory", {0x0fu, 0x10u}, 2u, LIB_TRUE},
        {"UMOV-store-word-memory", {0x0fu, 0x11u}, 2u, LIB_TRUE},
        {"UMOV-load-byte-memory", {0x0fu, 0x12u}, 2u, LIB_TRUE},
        {"UMOV-load-word-memory", {0x0fu, 0x13u}, 2u, LIB_TRUE},
        {"WAIT", {0x9bu}, 1u, LIB_FALSE}, {"CPUID", {0x0fu, 0xa2u}, 2u, LIB_FALSE},
        {"read-CR4", {0x0fu, 0x20u, 0xe0u}, 3u, LIB_FALSE},
        {"write-CR4", {0x0fu, 0x22u, 0xe0u}, 3u, LIB_FALSE},
        {"read-DR", {0x0fu, 0x21u, 0xc0u}, 3u, LIB_FALSE},
        {"write-DR", {0x0fu, 0x23u, 0xc0u}, 3u, LIB_FALSE},
        {"ESC-D8", {0xd8u, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-D9", {0xd9u, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DA", {0xdau, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DB", {0xdbu, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DC", {0xdcu, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DD", {0xddu, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DE", {0xdeu, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-DF", {0xdfu, 0xc0u}, 2u, LIB_FALSE},
        {"ESC-memory", {0xd8u}, 1u, LIB_TRUE}
    };

    for (lib_u8 mode = 0u; mode < 6u; ++mode)
    for (lib_size form = 0u; form < sizeof(forms) / sizeof(forms[0]); ++form)
    for (lib_u8 code32 = 0u; code32 < 2u; ++code32)
    for (lib_u8 prefixes = 0u; prefixes < 4u; ++prefixes)
    for (lib_u8 controls = 0u; controls < 16u; ++controls) {
        lib_u8 code[9], bytes = 0u;

        if (prefixes & 1u) code[bytes++] = 0x66u;
        if (prefixes & 2u) code[bytes++] = 0x67u;
        lib_memory_copy(code + bytes, forms[form].code, forms[form].bytes);
        bytes += forms[form].bytes;
        if (forms[form].memory) {
            const lib_bool address32 = code32 != ((prefixes & 2u) != 0u);

            code[bytes++] = address32 ? 0x05u : 0x06u;
            code[bytes++] = 0u;
            code[bytes++] = 4u;
            if (address32) { code[bytes++] = 0u; code[bytes++] = 0u; }
        }
        for (lib_u8 fail_byte = 0u; fail_byte < bytes; ++fail_byte) {
            x86_core_soft_test_cpu_decode_fixture fixture;
            x86_core_soft_cpu_registers before;

            x86_core_soft_test_cpu_decode_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80486SX);
            fixture.bus.execution.prefetch_capacity = 1u;
            if (mode != 0u) {
                const lib_u8 cpl = mode == 5u ? 3u : (lib_u8)(mode - 1u);
                fixture.bus.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
                fixture.bus.cpu.data.cs.selector = (lib_u16)(8u | cpl);
                fixture.bus.cpu.data.cs.dpl = cpl;
                if (mode == 5u) fixture.bus.cpu.data.eflags |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
            }
            fixture.bus.cpu.data.cs.seg.exec.defsize = code32;
            fixture.bus.cpu.data.cr4 = X86_CORE_SOFT_CPU_VCPU_CR4_VME;
            fixture.bus.cpu.data.dr7 = 0x2400u;
            fixture.bus.cpu.data.cr0 |= ((controls & 1u) ? X86_CORE_BASE_VCPU_CR0_EM : 0u) |
                ((controls & 2u) ? X86_CORE_BASE_VCPU_CR0_TS : 0u) |
                ((controls & 4u) ? X86_CORE_BASE_VCPU_CR0_MP : 0u) |
                ((controls & 8u) ? X86_CORE_BASE_VCPU_CR0_NE : 0u);
            fixture.fail_required = LIB_TRUE;
            fixture.fail_address = fixture.bus.cpu.data.eip + fail_byte;
            fixture.fail_prefetch = LIB_TRUE;
            lib_memory_copy(fixture.bus.memory + fixture.bus.cpu.data.eip, code, bytes);
            before = fixture.bus.cpu;
            x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
            /* MOV CR/DR rejects nonzero CPL at its known opcode, before
             * requesting ModRM. That suffix is not a required fetch. */
            if (mode >= 2u && forms[form].code[0] == 0x0fu &&
                forms[form].code[1] >= 0x20u && forms[form].code[1] <= 0x23u &&
                fail_byte == bytes - 1u) {
                if (fixture.injected != 0u || fixture.data_reads != 0u ||
                    fixture.bus.writes != 0u || fixture.bus.completions != 0u ||
                    !x86_core_soft_test_cpu_decode_expect_shutdown(&fixture, before.data.eip) ||
                    lib_memory_compare(&before, &fixture.bus.cpu, sizeof(before)) != 0)
                    return 1;
                continue;
            }
            if (fixture.injected == 0u || fixture.data_reads != 0u ||
                fixture.bus.writes != 0u || fixture.bus.completions != 0u ||
                fixture.bus.failed || fixture.bus.delivered_exceptions != 0u ||
                fixture.bus.faults != 1u ||
                fixture.bus.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
                fixture.bus.fault.point.eip != before.data.eip ||
                lib_memory_compare(&before, &fixture.bus.cpu, sizeof(before)) != 0) {
                lib_c_printf("SX feature fetch: %s mode=%u code32=%u prefix=%u controls=%u byte=%u\n",
                    forms[form].name, (lib_u32)mode, (lib_u32)code32, (lib_u32)prefixes,
                    (lib_u32)controls, (lib_u32)fail_byte);
                lib_c_printf("injected=%u reads=%u writes=%u delivered=%u faults=%u mask=%x pc=%x dr6=%x dr7=%x\n",
                    fixture.injected, fixture.data_reads, fixture.bus.writes,
                    fixture.bus.delivered_exceptions, fixture.bus.faults,
                    fixture.bus.fault.exception_mask, fixture.bus.cpu.data.eip,
                    fixture.bus.cpu.data.dr6, fixture.bus.cpu.data.dr7);
                return 1;
            }
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_cpu_decode_initial_fetch_failure(void)
{
    x86_core_soft_test_cpu_decode_fixture fixture;
    x86_core_soft_cpu_registers before;

    x86_core_soft_test_cpu_decode_prepare(&fixture, X86_CORE_BASE_CPU_PROFILE_80386);
    fixture.bus.fail_transfer = LIB_TRUE;
    fixture.bus.cpu.data.dr0 = fixture.bus.cpu.data.eip;
    fixture.bus.cpu.data.dr7 = 1u;
    before = fixture.bus.cpu;
    x86_core_soft_cpu_execution_refresh(&fixture.bus.execution);
    return fixture.bus.faults != 1u ||
        fixture.bus.fault.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_CE ||
        fixture.required_reads != 0u || fixture.data_reads != 0u ||
        lib_memory_compare(&before, &fixture.bus.cpu, sizeof(before));
}

lib_i32 main(void)
{
    static const struct {
        const char *name;
        lib_i32 (*run)(void);
    } cases[] = {
        {"failed-suffixes", x86_core_soft_test_cpu_decode_failed_suffixes},
        {"family-lengths", x86_core_soft_test_cpu_decode_family_lengths},
        {"endpoint-publication", x86_core_soft_test_cpu_decode_endpoint_publication},
        {"component-lengths", x86_core_soft_test_cpu_decode_component_lengths},
        {"wrapped-immediate", x86_core_soft_test_cpu_decode_wrapped_immediate},
        {"page-boundary", x86_core_soft_test_cpu_decode_page_boundary},
        {"privileged-operands", x86_core_soft_test_cpu_decode_privileged_operands},
        {"sx-feature-fetch-failures", x86_core_soft_test_cpu_decode_sx_feature_fetch_failures},
        {"initial-fetch-failure", x86_core_soft_test_cpu_decode_initial_fetch_failure}
    };

    for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        if (cases[index].run()) {
            lib_c_printf("CPU-DECODE-ADMISSION:%s:FAILED\n", cases[index].name);
            return 1;
        }
    }
    lib_c_printf("%s\n", "CPU-DECODE-ADMISSION:OK");
    return 0;
}
