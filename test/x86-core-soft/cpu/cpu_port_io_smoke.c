#include "lib/types/memory_interface.h"
#include "support/cpu_port_instruction_fixture.h"
#include "lib/types/file_interface.h"
/* REAL_UD_TERMINAL_CPU_OWNER: scalar port prefixes are CPU-owned. */

static void x86_core_soft_test_cpu_port_io_seed(x86_core_soft_cpu_registers *cpu)
{
    cpu->data.eax = 0xa1a1b2b2u;
    cpu->data.ecx = 0xc3c3d4d4u;
    cpu->data.edx = 0xe5e500e0u;
    cpu->data.ebx = 0xf6f60707u;
    cpu->data.esp = 0x8000u;
    cpu->data.ebp = 0x08080909u;
    cpu->data.esi = 0x10101111u;
    cpu->data.edi = 0x12121313u;
    cpu->data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF;
}

static lib_i32 x86_core_soft_test_cpu_port_io_other_registers_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.ebx == after->data.ebx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi &&
        lib_memory_compare(&before->data.es, &after->data.es,
            sizeof(before->data.es)) == 0 &&
        lib_memory_compare(&before->data.cs, &after->data.cs,
            sizeof(before->data.cs)) == 0 &&
        lib_memory_compare(&before->data.ss, &after->data.ss,
            sizeof(before->data.ss)) == 0 &&
        lib_memory_compare(&before->data.ds, &after->data.ds,
            sizeof(before->data.ds)) == 0 &&
        lib_memory_compare(&before->data.fs, &after->data.fs,
            sizeof(before->data.fs)) == 0 &&
        lib_memory_compare(&before->data.gs, &after->data.gs,
            sizeof(before->data.gs)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_port_io_success(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes, lib_bool input, lib_u8 width,
    lib_u16 port)
{
    x86_core_soft_test_cpu_support_port_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u32 expected;

    x86_core_soft_test_cpu_support_port_prepare(&state, profile);
    x86_core_soft_test_cpu_port_io_seed(&state.instruction.cpu);
    state.input_value = 0x11223344u;
    before = state.instruction.cpu;
    if (x86_core_soft_test_cpu_support_instruction_run(&state.instruction, code, bytes, &after) !=
        LIB_STATUS_OK || state.instruction.fault.valid ||
        after.data.eip != bytes ||
        !x86_core_soft_test_cpu_port_io_other_registers_same(&before, &after) ||
        after.data.eflags != before.data.eflags ||
        state.transfer_count != 1u || state.complete_count != 1u ||
        state.transfers[0].port != port ||
        state.transfers[0].bytes != width ||
        state.transfers[0].write == input) return 0;
    if (input) {
        expected = width == 1u ? (before.data.eax & 0xffffff00u) |
            0x44u : width == 2u ? (before.data.eax & 0xffff0000u) |
            0x3344u : 0x11223344u;
        return after.data.eax == expected;
    }
    expected = width == 1u ? before.data.eax & 0xffu :
        width == 2u ? before.data.eax & 0xffffu : before.data.eax;
    return after.data.eax == before.data.eax &&
        state.transfers[0].value == expected;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_default_forms(void)
{
    static const lib_u8 codes[][2] = {
        {0xe4u,0x5au}, {0xe5u,0x5au}, {0xe6u,0x5au},
        {0xe7u,0x5au}, {0xecu,0u}, {0xedu,0u},
        {0xeeu,0u}, {0xefu,0u}
    };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile, form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile)
        for (form = 0u; form != 8u; ++form)
            if (!x86_core_soft_test_cpu_port_io_success(profiles[profile], codes[form],
                form < 4u ? 2u : 1u, form < 2u || (form >= 4u && form < 6u),
                form % 2u == 0u ? 1u : 2u,
                form < 4u ? 0x005au : 0x00e0u)) return 0;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_attributes(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {
        0xe4u,0xe5u,0xe6u,0xe7u,0xecu,0xedu,0xeeu,0xefu
    };
    lib_u8 attribute, form;

    for (attribute = 0u; attribute != 3u; ++attribute)
        for (form = 0u; form != sizeof(opcodes); ++form) {
            lib_u8 code[4];
            lib_u8 prefix_bytes = attribute == 2u ? 2u : 1u;
            lib_u8 bytes = prefix_bytes + 1u + (form < 4u ? 1u : 0u);
            lib_u8 width = form % 2u == 0u ? 1u :
                attribute == 1u ? 2u : 4u;

            code[0] = attribute == 1u ? 0x67u : 0x66u;
            if (attribute == 2u) code[1] = 0x67u;
            code[prefix_bytes] = opcodes[form];
            if (form < 4u) code[prefix_bytes + 1u] = 0x5au;
            if (!x86_core_soft_test_cpu_port_io_success(profile, code,
                bytes, form < 2u || (form >= 4u && form < 6u), width,
                form < 4u ? 0x005au : 0x00e0u)) return 0;
        }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_provider_failure(void)
{
    static const lib_u8 in_code[] = {0xe4u,0x5au};
    static const lib_u8 out_code[] = {0xe7u,0x5au};
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile, form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]); ++profile)
        for (form = 0u; form != 2u; ++form) {
            x86_core_soft_test_cpu_support_port_instruction_fixture state;
            x86_core_soft_cpu_registers before, after;
            const lib_u8 *code = form == 0u ? in_code : out_code;

            x86_core_soft_test_cpu_support_port_prepare(&state, profiles[profile]);
            x86_core_soft_test_cpu_port_io_seed(&state.instruction.cpu);
            state.fail_status = LIB_STATUS_INVALID_ARGUMENT;
            before = state.instruction.cpu;
            (void)x86_core_soft_test_cpu_support_instruction_run(&state.instruction, code, 2u, &after);
            if (!state.instruction.fault.valid ||
                !(state.instruction.fault.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_CE) ||
                after.data.eip != before.data.eip ||
                after.data.eax != before.data.eax ||
                after.data.eflags != before.data.eflags ||
                !x86_core_soft_test_cpu_port_io_other_registers_same(&before, &after) ||
                state.transfer_count != 0u || state.complete_count != 0u)
                return 0;
        }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_vm86(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {0xe4u,0x5au};
    x86_core_soft_test_cpu_support_port_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_support_port_prepare(&state, profile);
    x86_core_soft_test_cpu_port_io_seed(&state.instruction.cpu);
    state.instruction.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    state.instruction.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    state.instruction.cpu.data.cs.dpl = 3u;
    state.instruction.cpu.data.ss.dpl = 3u;
    before = state.instruction.cpu;
    (void)x86_core_soft_test_cpu_support_instruction_run(&state.instruction, code, sizeof(code), &after);
    return x86_core_soft_cpu_is_shutdown(&state.instruction.execution) &&
        !state.instruction.execution.stop_requested && !state.instruction.fault.valid &&
        state.instruction.delivered_exception.valid &&
        state.instruction.delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
        after.data.eip == before.data.eip &&
        after.data.eax == before.data.eax &&
        after.data.eflags == before.data.eflags &&
        x86_core_soft_test_cpu_port_io_other_registers_same(&before, &after) &&
        state.transfer_count == 0u && state.complete_count == 0u;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_tss_iomap(x86_core_base_cpu_profile profile)
{
    static const lib_u8 code[] = {0xe4u,0xe0u};
    const lib_u16 iomap_base = 0x0080u;
    lib_u8 denied;

    for (denied = 0u; denied != 3u; ++denied) {
        x86_core_soft_test_cpu_support_port_instruction_fixture state;
        x86_core_soft_cpu_registers before, after;
        lib_u8 bitmap = denied == 1u ? 0x01u : 0u;

        x86_core_soft_test_cpu_support_port_prepare(&state, profile);
        x86_core_soft_test_cpu_port_io_seed(&state.instruction.cpu);
        state.instruction.cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
        state.instruction.cpu.data.eflags = denied == 2u ?
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL : X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        state.instruction.cpu.data.cs.dpl = 3u;
        state.instruction.cpu.data.ss.dpl = 3u;
        state.instruction.cpu.data.tr.flagValid = LIB_TRUE;
        state.instruction.cpu.data.tr.selector = 0x0028u;
        state.instruction.cpu.data.tr.base = 0x0600u;
        state.instruction.cpu.data.tr.limit = 0x00ffu;
        state.instruction.cpu.data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY;
        state.input_value = 0x11223344u;
        lib_memory_copy(state.instruction.memory + 0x0666u,
            &iomap_base, sizeof(iomap_base));
        state.instruction.memory[0x069cu] = bitmap;
        before = state.instruction.cpu;
        (void)x86_core_soft_test_cpu_support_instruction_run(&state.instruction, code, sizeof(code),
            &after);
        if (denied == 1u) {
            if (!x86_core_soft_cpu_is_shutdown(&state.instruction.execution) ||
                state.instruction.execution.stop_requested || state.instruction.fault.valid ||
                !state.instruction.delivered_exception.valid ||
                state.instruction.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != before.data.eip ||
                after.data.eax != before.data.eax ||
                state.transfer_count != 0u) return 0;
        }
        else if (state.instruction.fault.valid ||
            after.data.eip != sizeof(code) ||
            after.data.eax != ((before.data.eax & 0xffffff00u) | 0x44u) ||
            state.transfer_count != 1u || state.complete_count != 1u ||
            state.transfers[0].port != 0x00e0u) return 0;
        if (!x86_core_soft_test_cpu_port_io_other_registers_same(&before, &after) ||
            after.data.eflags != before.data.eflags) return 0;
    }
    return 1;
}

/* The 486 reads both permission bytes even for a one-byte port operation. */
static lib_bool x86_core_soft_test_cpu_port_io_permission_window(void)
{
    for (lib_u8 output = 0u; output < 2u; ++output)
    for (lib_u8 width = 0u; width < 3u; ++width)
    for (lib_u8 failure = 0u; failure < 4u; ++failure) {
        x86_core_soft_test_cpu_support_port_instruction_fixture state;
        x86_core_soft_test_cpu_support_instruction_fixture *fixture = &state.instruction;
        const lib_u16 base = 0x69e3u;
        lib_u32 entry;
        lib_u8 code[2], bytes = 0u;
        x86_core_soft_cpu_registers after;

        x86_core_soft_test_cpu_support_port_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80486SX);
        x86_core_soft_test_cpu_support_instruction_prepare_protected_exception(fixture, 3u);
        lib_memory_copy(fixture->memory + 0x470u, fixture->memory + 0x468u, 8u);
        fixture->cpu.data.tr.flagValid = LIB_TRUE;
        fixture->cpu.data.tr.selector = 0x28u;
        fixture->cpu.data.tr.base = 0x600u;
        fixture->cpu.data.tr.limit = failure == 3u ? 0x69ffu : 0xffffu;
        fixture->cpu.data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY;
        fixture->cpu.data.dx = 0xe0u;
        fixture->cpu.data.eax = 0x12345678u;
        state.input_value = 0xaabbccddu;
        lib_memory_copy(fixture->memory + 0x666u, &base, sizeof(base));
        fixture->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PG;
        fixture->cpu.data.cr3 = 0x10000u;
        entry = 0x11007u;
        lib_memory_copy(fixture->memory + 0x10000u, &entry, sizeof(entry));
        for (lib_u32 page = 0u; page < 32u; ++page) {
            entry = page * 4096u + 7u;
            if ((failure == 1u && page == 6u) || (failure == 2u && page == 7u))
                entry &= ~1u;
            lib_memory_copy(fixture->memory + 0x11000u + page * 4u, &entry, sizeof(entry));
        }
        if (width == 2u) code[bytes++] = 0x66u;
        code[bytes++] = (lib_u8)((output ? 0xeeu : 0xecu) + (width != 0u));
        (void)x86_core_soft_test_cpu_support_instruction_run(fixture, code, bytes, &after);
        if (failure != 0u) {
            if (state.transfer_count != 0u || !fixture->delivered_exception.valid ||
                fixture->delivered_exception.exception_mask !=
                    (failure == 3u ? X86_CORE_BASE_VCPUINS_EXCEPT_GP : X86_CORE_BASE_VCPUINS_EXCEPT_PF) ||
                (failure < 3u && after.data.cr2 != (failure == 1u ? 0x6fffu : 0x7000u)))
                return LIB_FALSE;
        } else if (state.transfer_count != 1u || fixture->fault.valid ||
            fixture->execution.stop_requested) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_i32 x86_core_soft_test_cpu_port_io_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_port_instruction_fixture state;

    x86_core_soft_test_cpu_support_port_prepare(&state, profile);
    x86_core_soft_test_cpu_port_io_seed(&state.instruction.cpu);
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state.instruction, code, bytes, 6u) &&
        state.transfer_count == 0u && state.complete_count == 0u;
}

static lib_i32 x86_core_soft_test_cpu_port_io_test_rejections(x86_core_base_cpu_profile modern)
{
    static const lib_u8 opcodes[] = {
        0xe4u,0xe5u,0xe6u,0xe7u,0xecu,0xedu,0xeeu,0xefu
    };
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    lib_u8 profile, form;

    for (profile = 0u; profile != 3u; ++profile)
        for (form = 0u; form != 8u; ++form) {
            lib_u8 attr66[] = {0x66u,opcodes[form],0x5au};
            lib_u8 attr67[] = {0x67u,opcodes[form],0x5au};
            lib_u8 both[] = {0x66u,0x67u,opcodes[form],0x5au};
            lib_u8 bytes = form < 4u ? 3u : 2u;

            if (!x86_core_soft_test_cpu_port_io_expect_ud(legacy[profile], attr66, bytes) ||
                !x86_core_soft_test_cpu_port_io_expect_ud(legacy[profile], attr67, bytes) ||
                !x86_core_soft_test_cpu_port_io_expect_ud(legacy[profile], both,
                    (lib_u8)(bytes + 1u))) return 0;
        }
    for (form = 0u; form != 8u; ++form) {
        lib_u8 lock[] = {0xf0u,opcodes[form],0x5au};
        lib_u8 lock66[] = {0xf0u,0x66u,opcodes[form],0x5au};
        lib_u8 lock67[] = {0xf0u,0x67u,opcodes[form],0x5au};
        lib_u8 both[] = {0xf0u,0x66u,0x67u,opcodes[form],0x5au};
        lib_u8 bytes = form < 4u ? 3u : 2u;

        if (!x86_core_soft_test_cpu_port_io_expect_ud(modern, lock, bytes) ||
            !x86_core_soft_test_cpu_port_io_expect_ud(modern, lock66,
                (lib_u8)(bytes + 1u)) ||
            !x86_core_soft_test_cpu_port_io_expect_ud(modern, lock67,
                (lib_u8)(bytes + 1u)) ||
            !x86_core_soft_test_cpu_port_io_expect_ud(modern, both,
                (lib_u8)(bytes + 2u))) return 0;
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_port_io_sxlv_cycles(void)
{
    static const struct {
        lib_u8 width, odd, parts[3], count;
    } cases[] = {
        {1u, 0u, {1u}, 1u}, {1u, 1u, {1u}, 1u},
        {2u, 0u, {2u}, 1u}, {2u, 1u, {1u, 1u}, 2u},
        {4u, 0u, {2u, 2u}, 2u}, {4u, 1u, {1u, 2u, 1u}, 3u}
    };
    static x86_core_soft_test_cpu_support_port_instruction_fixture state;
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        for (lib_u8 write = 0u; write < 2u; ++write) {
            const lib_u8 width = cases[i].width;
            const lib_u8 opcode = (lib_u8)((write ? 0xeeu : 0xecu) + (width != 1u));
            const lib_u8 code[] = {width == 4u ? 0x66u : opcode, opcode};
            const lib_u16 port = (lib_u16)(0x100u + cases[i].odd);
            const lib_u32 original = 0x12345678u;
            const lib_u32 mask = LIB_UINT32_MAX >> ((4u - width) * 8u);
            for (lib_u8 fail = 0u; fail < cases[i].count; ++fail) {
                x86_core_soft_cpu_registers after;
                lib_u8 offset = 0u;
                lib_u32 read = 0u;
                const lib_u8 accepted = fail ? fail : cases[i].count;
                x86_core_soft_test_cpu_support_port_prepare(&state, X86_CORE_BASE_CPU_PROFILE_AM386SXLV);
                state.instruction.cpu.data.dx = port;
                state.instruction.cpu.data.eax = original;
                state.input_value = 0xffa1b2c3u;
                if (fail) {
                    state.fail_status = LIB_STATUS_IO_ERROR;
                    state.transfers_before_failure = fail;
                }
                x86_core_soft_cpu_execution_context_bind_external_cycle_provider(
                    &state.instruction.execution, x86_core_soft_test_cpu_support_port_cycle_wait, &state);
                const lib_status result = x86_core_soft_test_cpu_support_instruction_run(&state.instruction,
                    code, width == 4u ? 2u : 1u, &after);
                if ((result == LIB_STATUS_OK) != !fail ||
                    state.transfer_count != accepted || state.complete_count != accepted ||
                    state.cycle_begins != accepted + (fail != 0u) ||
                    state.cycle_commits != accepted || state.cycle_cancels != (fail != 0u) ||
                    state.cycle_order_error)
                    return LIB_FALSE;
                for (lib_u8 part = 0u; part < accepted; ++part) {
                    const lib_u8 bytes = cases[i].parts[part];
                    const lib_u32 lane_mask = bytes == 1u ? 0xffu : 0xffffu;
                    const x86_core_soft_test_cpu_support_port_transfer_record *record = &state.transfers[part];
                    if (record->port != port + offset || record->bytes != bytes ||
                        record->write != write || (write && record->value !=
                            ((original >> (offset * 8u)) & lane_mask)))
                        return LIB_FALSE;
                    read |= (state.input_value & lane_mask) << (offset * 8u);
                    offset += bytes;
                }
                if (after.data.eax != (write || fail ? original : (original & ~mask) | read))
                    return LIB_FALSE;
            }
        }
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_port_io_test_default_forms() || !x86_core_soft_test_cpu_port_io_test_provider_failure() ||
        !x86_core_soft_test_cpu_port_io_permission_window()) {
        lib_c_printf("Scalar port I/O CPU default/failure semantics failed\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_port_io_sxlv_cycles()) {
        lib_c_printf("Am386SXLV scalar port cycles failed\n");
        return 1;
    }
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        if (!x86_core_soft_test_cpu_port_io_test_attributes(profiles[index]) ||
            !x86_core_soft_test_cpu_port_io_test_vm86(profiles[index]) ||
            !x86_core_soft_test_cpu_port_io_test_tss_iomap(profiles[index]) ||
            !x86_core_soft_test_cpu_port_io_test_rejections(profiles[index])) {
            lib_c_printf("Scalar port I/O CPU semantics failed profile=%u\n",
                profiles[index]);
            return 1;
        }
    }
    lib_c_printf("PORT-IO:OK\n");
    return 0;
}
