#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: rejection and shutdown remain distinct. */
static void x86_core_soft_test_cpu_les_lds_seed(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    x86_core_soft_cpu_registers *cpu = &state->cpu;

    cpu->data.eax = 0xaabbccddU;
    cpu->data.ecx = 0x11223344u;
    cpu->data.edx = 0x55667788u;
    cpu->data.ebx = 0x99aabbccU;
    cpu->data.esp = 0x8000u;
    cpu->data.ebp = 0x120u;
    cpu->data.esi = 0x10u;
    cpu->data.edi = 0x20u;
    cpu->data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_read(x86_core_soft_test_cpu_support_instruction_fixture *state, lib_u32 physical,
    void *data, lib_u8 bytes)
{
    return x86_core_soft_test_cpu_support_instruction_read(state, physical, data, bytes,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_real_case(x86_core_base_cpu_profile profile,
    lib_u8 opcode, lib_u8 prefix, lib_u8 segment_prefix)
{
    static const lib_u8 pointer16[] = {0x44u,0x33u,0x34u,0x12u};
    static const lib_u8 pointer32[] = {0x44u,0x33u,0x22u,0x11u,0x34u,0x12u};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 code[9] = {0};
    lib_u8 source[6] = {0};
    lib_u8 observed[6] = {0};
    lib_u8 count = 0u;
    lib_u8 operand32 = prefix == 0x66u || prefix == 0xc6u;
    lib_u8 address32 = prefix == 0x67u || prefix == 0xc6u;
    lib_u32 source_base = 0x10000u;
    lib_u32 physical;
    lib_u32 expected_eax;
    lib_u32 expected_eip;
    lib_i32 failed = 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    if (!failed) {
        x86_core_soft_test_cpu_les_lds_seed(&state);
        state.cpu.data.ds.base = source_base;
        state.cpu.data.cs.base = 0u;
        state.cpu.data.ss.base = source_base + 0x2000u;
        state.cpu.data.es.base = source_base + 0x3000u;
        state.cpu.data.fs.base = source_base + 0x4000u;
        state.cpu.data.gs.base = source_base + 0x5000u;
        if (segment_prefix == 0x2eu)
            source_base = state.cpu.data.cs.base;
        else if (segment_prefix == 0x36u)
            source_base = state.cpu.data.ss.base;
        else if (segment_prefix == 0x26u)
            source_base = state.cpu.data.es.base;
        else if (segment_prefix == 0x64u)
            source_base = state.cpu.data.fs.base;
        else if (segment_prefix == 0x65u)
            source_base = state.cpu.data.gs.base;
        if (segment_prefix != 0u)
            code[count++] = segment_prefix;
        if (operand32)
            code[count++] = 0x66u;
        if (address32)
            code[count++] = 0x67u;
        code[count++] = opcode;
        code[count++] = address32 ? 0x05u : 0x06u;
        code[count++] = 0x00u;
        code[count++] = 0x10u;
        if (address32) {
            code[count++] = 0x00u;
            code[count++] = 0x00u;
        }
        lib_memory_copy(source, operand32 ? pointer32 : pointer16,
            operand32 ? sizeof(pointer32) : sizeof(pointer16));
        physical = source_base + 0x1000u;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, physical, source, operand32 ? sizeof(pointer32) : sizeof(pointer16), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
        before = state.cpu;
        expected_eax = operand32 ? 0x11223344u :
            ((before.data.eax & 0xffff0000u) | 0x3344u);
        expected_eip = count;
        failed |= (status = x86_core_soft_test_cpu_support_instruction_run(&state, code, count, &after)) != LIB_STATUS_OK ||
            state.fault.valid || after.data.eip != expected_eip ||
            after.data.eax != expected_eax ||
            !x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            (opcode == 0xc4u ? after.data.es.selector : after.data.ds.selector) !=
            0x1234u || (opcode == 0xc4u ? after.data.es.base : after.data.ds.base) !=
            0x12340u || (opcode == 0xc4u ? after.data.es.limit : after.data.ds.limit) !=
            0xffffu || !(opcode == 0xc4u ? after.data.es.flagValid :
            after.data.ds.flagValid) || (opcode == 0xc4u ? after.data.es.seg.executable :
            after.data.ds.seg.executable) || !(opcode == 0xc4u ?
            after.data.es.seg.data.writable : after.data.ds.seg.data.writable) ||
            lib_memory_compare(&before.data.cs, &after.data.cs, sizeof(before.data.cs)) != 0 ||
            lib_memory_compare(&before.data.ss, &after.data.ss, sizeof(before.data.ss)) != 0 ||
            lib_memory_compare(opcode == 0xc4u ? &before.data.ds : &before.data.es,
            opcode == 0xc4u ? &after.data.ds : &after.data.es,
            sizeof(x86_core_soft_cpu_data_sreg)) != 0 || !x86_core_soft_test_cpu_les_lds_read(&state, physical, observed,
            operand32 ? sizeof(pointer32) : sizeof(pointer16)) ||
            lib_memory_compare(source, observed, operand32 ? sizeof(pointer32) :
            sizeof(pointer16)) != 0;
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_test_real(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 opcodes[] = {0xc4u,0xc5u};
    lib_u8 profile;
    lib_u8 opcode;
    lib_u8 segment;
    static const lib_u8 prefixes[] = {0u,0x2eu,0x36u,0x26u,0x64u,0x65u};

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode)
            if (!x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], opcodes[opcode], 0u,
                0u))
                return 0;
    }
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        if (profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80386) continue;
        for (segment = 0u; segment != sizeof(prefixes); ++segment)
            if (!x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc4u, 0u,
                prefixes[segment]) || !x86_core_soft_test_cpu_les_lds_real_case(
                profiles[profile], 0xc5u, 0u, prefixes[segment]))
                return 0;
        if (!x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc4u, 0x66u, 0u) ||
            !x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc4u, 0x67u, 0x36u) ||
            !x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc4u, 0xc6u, 0u) ||
            !x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc5u, 0x66u, 0u) ||
            !x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc5u, 0x67u, 0x36u) ||
            !x86_core_soft_test_cpu_les_lds_real_case(profiles[profile], 0xc5u, 0xc6u, 0u))
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    lib_i32 failed = 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    if (!failed) {
        x86_core_soft_test_cpu_les_lds_seed(&state);
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u);
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_test_rejections(void)
{
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 opcodes[] = {0xc4u,0xc5u};
    lib_u8 profile;
    lib_u8 opcode;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]);
        ++profile) {
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
            lib_u8 p66[] = {0x66u,opcodes[opcode],0x06u,0,0x10u};
            lib_u8 p67[] = {0x67u,opcodes[opcode],0x05u,0,0x10u,0,0};
            lib_u8 both[] = {0x66u,0x67u,opcodes[opcode],0x05u,0,0x10u,0,0};
            if (!x86_core_soft_test_cpu_les_lds_expect_ud(legacy[profile], p66, sizeof(p66)) ||
                !x86_core_soft_test_cpu_les_lds_expect_ud(legacy[profile], p67, sizeof(p67)) ||
                !x86_core_soft_test_cpu_les_lds_expect_ud(legacy[profile], both, sizeof(both)))
                return 0;
        }
    }
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
            lib_u8 reg[] = {opcodes[opcode],0xc0u};

            if (!x86_core_soft_test_cpu_les_lds_expect_ud(profiles[profile], reg, sizeof(reg)))
                return 0;
        }
    }
    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        if (profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80386) continue;
        for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
            lib_u8 lock[] = {0xf0u,opcodes[opcode],0x06u,0,0x10u};

            if (!x86_core_soft_test_cpu_les_lds_expect_ud(profiles[profile], lock, sizeof(lock)))
                return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_boot_protected(x86_core_soft_test_cpu_support_instruction_fixture *state)
{
    static const lib_u8 pointer[] = {0x3fu,0u,0u,0x03u,0u,0u};
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0, 0xffu,0xffu,0,0x40u,0,0x92u,0,0,
        0xffu,0xffu,0,0x50u,0,0x12u,0,0, 0xffu,0xffu,0,0x60u,0,0x98u,0,0,
        0xffu,0xffu,0,0x70u,0,0x92u,0,0, 0xffu,0xffu,0,0x80u,0,0x92u,0,0
    };
    static const lib_u8 boot[] = {
        0x0fu,0x01u,0x16u,0,1u, 0xb8u,1u,0,0x0fu,0x01u,0xf0u,
        0xb8u,0x10u,0,0x8eu,0xd8u, 0xb8u,0x18u,0,0x8eu,0xc0u,
        0xb8u,0x10u,0,0x8eu,0xd0u,0xbcu,0,0x80u, 0xeau,0,0,8u,0
    };

    lib_memory_copy(state->memory + 0x100u, pointer, sizeof(pointer));
    lib_memory_copy(state->memory + 0x300u, gdt, sizeof(gdt));
    lib_memory_copy(state->memory, boot, sizeof(boot));
    for (lib_u8 step = 0u; step != 11u; ++step) {
        x86_core_soft_cpu_execution_refresh(&state->execution);
        if (state->execution.stop_requested || state->fault.valid) return 0;
    }
    return state->cpu.data.cs.selector == 8u && state->cpu.data.eip == 0u;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_protected_case(x86_core_base_cpu_profile profile,
    lib_u8 opcode, lib_u16 selector,
    lib_i32 expect_fault, lib_i32 null_selector)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_u8 pointer[] = {0x44u,0x33u,0,0};
    lib_u8 source[4] = {0x44u,0x33u,0,0};
    lib_u8 observed[4] = {0};
    lib_u8 program[4] = {opcode,0x06u,0x10u,0u};
    lib_u8 access = 0u;
    lib_i32 failed = 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

    pointer[2] = (lib_u8)selector;
    pointer[3] = (lib_u8)(selector >> 8u);
    source[2] = pointer[2];
    source[3] = pointer[3];
    if (!failed)
        failed |= !x86_core_soft_test_cpu_les_lds_boot_protected(&state);
    if (!failed) {
        const x86_core_soft_cpu_data_sreg original = opcode == 0xc4u ?
            state.cpu.data.es : state.cpu.data.ds;

        x86_core_soft_test_cpu_les_lds_seed(&state);
        state.cpu.data.cs.base = 0x2000u;
        state.cpu.data.ds.base = 0x3000u;
        state.cpu.data.ds.limit = 0xffffu;
        state.cpu.data.ss.base = 0x3000u;
        state.cpu.data.es = original;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x3010u, pointer, sizeof(pointer), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || x86_core_soft_test_cpu_support_instruction_write(&state, 0x2000u, program, sizeof(program), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
        state.cpu.data.eip = 0u;
        before = state.cpu;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        failed |= state.execution.stop_requested;
        after = state.cpu;
        failed |= !x86_core_soft_test_cpu_les_lds_read(&state, 0x3010u, observed,
            sizeof(observed)) || lib_memory_compare(source, observed,
            sizeof(source)) != 0;
        if (expect_fault) {
            failed |= !x86_core_soft_cpu_is_shutdown(&state.execution) || state.fault.valid ||
                !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != before.data.eip ||
                after.data.eax != before.data.eax ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(&before, &after) ||
                after.data.eflags != before.data.eflags ||
                lib_memory_compare(opcode == 0xc4u ? &before.data.es : &before.data.ds,
                opcode == 0xc4u ? &after.data.es : &after.data.ds,
                sizeof(x86_core_soft_cpu_data_sreg)) != 0 || lib_memory_compare(&before.data.cs,
                &after.data.cs, sizeof(before.data.cs)) != 0 ||
                lib_memory_compare(&before.data.ss, &after.data.ss, sizeof(before.data.ss)) != 0 ||
                lib_memory_compare(opcode == 0xc4u ? &before.data.ds : &before.data.es,
                opcode == 0xc4u ? &after.data.ds : &after.data.es,
                sizeof(x86_core_soft_cpu_data_sreg)) != 0;
        } else if (null_selector) {
            failed |= state.execution.stop_requested ||
                state.fault.valid || after.data.eip != 4u ||
                after.data.eax != 0xaabb3344u ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(&before, &after) ||
                after.data.eflags != before.data.eflags ||
                (opcode == 0xc4u ? after.data.es.selector : after.data.ds.selector) !=
                0u || (opcode == 0xc4u ? after.data.es.flagValid :
                after.data.ds.flagValid) || lib_memory_compare(&before.data.cs,
                &after.data.cs, sizeof(before.data.cs)) != 0 ||
                lib_memory_compare(&before.data.ss, &after.data.ss, sizeof(before.data.ss)) != 0 ||
                lib_memory_compare(opcode == 0xc4u ? &before.data.ds : &before.data.es,
                opcode == 0xc4u ? &after.data.ds : &after.data.es,
                sizeof(x86_core_soft_cpu_data_sreg)) != 0;
        } else {
            failed |= state.execution.stop_requested ||
                state.fault.valid || after.data.eip != 4u ||
                after.data.eax != 0xaabb3344u ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(&before, &after) ||
                after.data.eflags != before.data.eflags ||
                (opcode == 0xc4u ? after.data.es.selector : after.data.ds.selector) !=
                0x18u || !(opcode == 0xc4u ? after.data.es.flagValid :
                after.data.ds.flagValid) || (opcode == 0xc4u ? after.data.es.base :
                after.data.ds.base) != 0x4000u || (opcode == 0xc4u ?
                after.data.es.limit : after.data.ds.limit) != 0xffffu ||
                (opcode == 0xc4u ? after.data.es.dpl : after.data.ds.dpl) != 0u ||
                (opcode == 0xc4u ? after.data.es.seg.executable :
                after.data.ds.seg.executable) || !(opcode == 0xc4u ?
                after.data.es.seg.data.writable : after.data.ds.seg.data.writable) ||
                lib_memory_compare(&before.data.cs, &after.data.cs, sizeof(before.data.cs)) != 0 ||
                lib_memory_compare(&before.data.ss, &after.data.ss, sizeof(before.data.ss)) != 0 ||
                lib_memory_compare(opcode == 0xc4u ? &before.data.ds : &before.data.es,
                opcode == 0xc4u ? &after.data.ds : &after.data.es,
                sizeof(x86_core_soft_cpu_data_sreg)) != 0 || !x86_core_soft_test_cpu_les_lds_read(&state, 0x31du,
                &access, sizeof(access)) || access != 0x93u;
        }
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_test_protected(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {0xc4u,0xc5u};
    lib_u8 opcode;

    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        if (!x86_core_soft_test_cpu_les_lds_protected_case(profile, opcodes[opcode], 0x18u, 0, 0) ||
            !x86_core_soft_test_cpu_les_lds_protected_case(profile, opcodes[opcode], 0u, 0, 1) ||
            !x86_core_soft_test_cpu_les_lds_protected_case(profile, opcodes[opcode], 0x20u, 1, 0) ||
            !x86_core_soft_test_cpu_les_lds_protected_case(profile, opcodes[opcode], 0x28u, 1, 0) ||
            !x86_core_soft_test_cpu_les_lds_protected_case(profile, opcodes[opcode], 0x33u, 1, 0))
            return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_les_lds_test_limit(x86_core_base_cpu_profile profile)
{
    static const lib_u8 opcodes[] = {0xc4u,0xc5u};
    lib_u8 opcode;

    for (opcode = 0u; opcode != sizeof(opcodes); ++opcode) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_u8 code[] = {opcodes[opcode],0x06u,0x10u,0u};
        lib_i32 failed = 0;
        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);

        if (!failed)
            failed |= !x86_core_soft_test_cpu_les_lds_boot_protected(&state);
        if (!failed) {
            x86_core_soft_test_cpu_les_lds_seed(&state);
            state.cpu.data.cs.base = 0x2000u;
            state.cpu.data.ds.base = 0x3000u;
            state.cpu.data.ds.limit = 0x11u;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, 0x2000u, code, sizeof(code), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            state.cpu.data.eip = 0u;
            before = state.cpu;
            x86_core_soft_cpu_execution_refresh(&state.execution);
            failed |= !x86_core_soft_cpu_is_shutdown(&state.execution) || state.execution.stop_requested;
            after = state.cpu;
            failed |= state.fault.valid || !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != before.data.eip ||
                after.data.eax != before.data.eax ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_eax_same(&before, &after) ||
                after.data.eflags != before.data.eflags ||
                lib_memory_compare(opcodes[opcode] == 0xc4u ? &before.data.es :
                &before.data.ds, opcodes[opcode] == 0xc4u ? &after.data.es :
                &after.data.ds, sizeof(x86_core_soft_cpu_data_sreg)) != 0;
        }

        if (failed)
            return 0;
    }
    return 1;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };

    if (!x86_core_soft_test_cpu_les_lds_test_real()) {
        lib_c_printf("LES-LDS-PROFILE stage=real\n");
        return 1;
    }
    if (!x86_core_soft_test_cpu_les_lds_test_rejections()) {
        lib_c_printf("LES-LDS-PROFILE stage=rejections\n");
        return 1;
    }
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]);
        ++index) {
        if (!x86_core_soft_test_cpu_les_lds_test_protected(profiles[index])) {
            lib_c_printf("LES-LDS-PROFILE stage=protected\n");
            return 1;
        }
        if (!x86_core_soft_test_cpu_les_lds_test_limit(profiles[index])) {
            lib_c_printf("LES-LDS-PROFILE stage=limit\n");
            return 1;
        }
    }
    lib_c_printf("LES-LDS:OK\n");
    lib_c_printf("LES-LDS-PROFILES:OK\n");
    return 0;
}
