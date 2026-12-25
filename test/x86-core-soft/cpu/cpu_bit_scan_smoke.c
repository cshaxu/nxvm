#include "support/cpu_operand_probe_fixture.h"
#include "x86-core-soft/cpu/cpu_timing.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: unsupported-profile #UD is CPU-owned. */
static lib_i32 x86_core_soft_test_cpu_scan_test_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = { 0xbcu, 0xbdu };
    const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    lib_u8 opcode, width, memory, zero;

    for (opcode = 0u; opcode < 2u; ++opcode)
    for (width = 0u; width < 2u; ++width)
    for (memory = 0u; memory < 2u; ++memory)
    for (zero = 0u; zero < 2u; ++zero) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        lib_u8 code[6] = {0};
        lib_size bytes = 0u;
        lib_u32 read = 0u;
        const lib_u32 source = zero ? 0u : (width ? 0x80000120u : 0x00008120u);
        const lib_u32 expected = opcode ? (width ? 31u : 15u) : 5u;
        lib_i32 failed = 0;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        if (memory && width) code[bytes++] = 0x67u;
        if (width) code[bytes++] = 0x66u;
        code[bytes++] = 0x0fu;
        code[bytes++] = opcodes[opcode];
        if (memory) {
            code[bytes++] = 0x0eu;
            if (!width) {
                code[bytes++] = 0x00u;
                code[bytes++] = 0x40u;
            }
        } else code[bytes++] = 0xc8u;

        state.cpu.data.eax = source;
        state.cpu.data.ecx = 0xaabbccddu;
        state.cpu.data.esi = 0x4000u;
        state.cpu.data.eflags = flags;
        if (memory)
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &source,
                width ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) !=
                LIB_STATUS_OK;
        failed |= x86_core_soft_test_cpu_support_instruction_run(&state, code, (lib_u8)bytes, &after) !=
            LIB_STATUS_OK || state.fault.valid;
        if (!zero)
            failed |= (width ? after.data.ecx : (after.data.ecx & 0xffffu)) !=
                expected || X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF);
        else failed |= !X86_CORE_SOFT_CPU_BIT_IS_SET(after.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
            after.data.ecx != 0xaabbccddu;
        if (profile != X86_CORE_BASE_CPU_PROFILE_80486SX) {
            lib_u64 ticks = 0u;
            const lib_u32 scanned = zero ? (width ? 32u : 16u) :
                opcode ? 0u : 5u;

            failed |= !x86_core_soft_cpu_80386_secondary_source_instruction_cost(
                &state.execution, &ticks,
                x86_core_soft_test_cpu_support_instruction_fixture_prefixes(&state.execution)) ||
                ticks != (opcode ? 9u : 11u) + 3u * scanned;
        }
        if (memory)
            failed |= x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &read,
                width ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA,
                LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || read != source;
        if (failed) {
            lib_c_fprintf(lib_c_stderr, "bit scan form %u/%u/%u/%u status fault=%u eip=%u\n",
                (unsigned)opcode, (unsigned)width, (unsigned)memory,
                (unsigned)zero, (unsigned)state.fault.exception_mask,
                (unsigned)after.data.eip);
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_scan_test_profile(void)
{
    static const lib_u8 code[] = { 0x0fu, 0xbcu, 0x0eu, 0x00u, 0x50u };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286
    };
    lib_u8 index;

    for (index = 0u; index < 2u; ++index) {
        x86_core_soft_test_cpu_support_operand_probe_fixture fixture;
        x86_core_soft_test_cpu_support_instruction_fixture *state = &fixture.instruction;

        x86_core_soft_test_cpu_support_operand_probe_prepare(&fixture, profiles[index]);
        state->cpu.data.eax = 0xaabbccddu;
        state->cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(state, code, sizeof(code), 6u) ||
            fixture.operand_reads != 0u || fixture.operand_writes != 0u)
        {
            lib_c_fprintf(lib_c_stderr, "bit scan profile %u fault=%u eip=%u\n",
                (unsigned)index, (unsigned)state->fault.exception_mask,
                (unsigned)state->cpu.data.eip);
            return 0;
        }
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_scan_test_single_bits(x86_core_base_cpu_profile profile)
{
    lib_u8 width, bit, direction, memory, alias;

    for (width = 0u; width < 2u; ++width)
    for (bit = 0u; bit < (width ? 32u : 16u); ++bit)
    for (direction = 0u; direction < 2u; ++direction)
    for (memory = 0u; memory < 2u; ++memory)
    for (alias = 0u; alias < (memory ? 1u : 2u); ++alias) {
        const lib_u32 source = 1u << bit;
        const lib_u32 initial_eax = width ? source : 0xaabb0000u | source;
        const lib_u32 initial_ecx = 0xccdd4411u;
        const lib_u32 initial_destination = alias ? initial_eax : initial_ecx;
        const lib_u32 expected = width ? bit :
            (initial_destination & 0xffff0000u) | bit;
        lib_u8 code[7] = {0};
        lib_u8 bytes = 0u;
        lib_u32 observed = 0u;
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;

        if (width) code[bytes++] = 0x66u;
        code[bytes++] = 0x0fu;
        code[bytes++] = direction ? 0xbdu : 0xbcu;
        code[bytes++] = memory ? 0x0eu : alias ? 0xc0u : 0xc8u;
        if (memory) { code[bytes++] = 0u; code[bytes++] = 0x40u; }
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.eax = initial_eax;
        state.cpu.data.ecx = initial_ecx;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF;
        if (memory && x86_core_soft_test_cpu_support_instruction_write(&state, 0x4000u, &source,
                width ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK)
            return LIB_FALSE;
        if (x86_core_soft_test_cpu_support_instruction_run(&state, code, bytes, &after) != LIB_STATUS_OK ||
                state.fault.valid || after.data.eip != bytes ||
                (alias ? after.data.eax : after.data.ecx) != expected ||
                (alias ? after.data.ecx != initial_ecx : after.data.eax != initial_eax) ||
                (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
                !(after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF)) {
            lib_c_fprintf(lib_c_stderr,
                "single bit width=%u bit=%u reverse=%u memory=%u alias=%u\n",
                (unsigned)(width ? 32u : 16u), (unsigned)bit,
                (unsigned)direction, (unsigned)memory, (unsigned)alias);
            return LIB_FALSE;
        }
        if (memory && (x86_core_soft_test_cpu_support_instruction_read(&state, 0x4000u, &observed,
                width ? 4u : 2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA,
                LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != source))
            return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX,
        X86_CORE_BASE_CPU_PROFILE_AM386SXLV
    };

    if (!x86_core_soft_test_cpu_scan_test_profile()) return 1;
    for (lib_size profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        if (!x86_core_soft_test_cpu_scan_test_forms(profiles[profile]) || !x86_core_soft_test_cpu_scan_test_single_bits(profiles[profile]))
            return 1;
    lib_c_printf("CPU-BIT-SCAN:OK\n");
    return 0;
}
