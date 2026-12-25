#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "support/cpu_instruction_fixture.h"

static lib_u16 x86_core_soft_test_cpu_pushf_real_flags_image(x86_core_base_cpu_profile profile,
    lib_u16 flags)
{
    if (profile < X86_CORE_BASE_CPU_PROFILE_80286)
        return (lib_u16)((flags & 0x0fd5u) | 0xf002u);
    return (lib_u16)((flags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED) | 0x02u);
}

static lib_u16 x86_core_soft_test_cpu_pushf_real_flags_known_mask(
    x86_core_base_cpu_profile profile)
{
    return profile < X86_CORE_BASE_CPU_PROFILE_80286 ? 0x0fd5u : 0x7fd5u;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_defaults(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 opcodes[] = {0x9cu,0x9du};
    const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | 0x8002u;

    for (lib_size profile = 0u; profile < sizeof(profiles) /
        sizeof(profiles[0]); ++profile) {
        for (lib_size form = 0u; form < sizeof(opcodes); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before;
            x86_core_soft_cpu_registers after = {0};
            lib_u16 image = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT |
                0x8000u;
            lib_u16 observed = 0u;
            lib_u16 mask = x86_core_soft_test_cpu_pushf_real_flags_known_mask(profiles[profile]);

            if (form == 0u && profiles[profile] < X86_CORE_BASE_CPU_PROFILE_80286)
                mask |= 0xf000u;

            x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);
            state.cpu.data.esp = 0x12348000u;
            state.cpu.data.eflags = flags;
            if (form != 0u) lib_memory_copy(state.memory + 0x8000u,
                &image, sizeof(image));
            before = state.cpu;
            if (!x86_core_soft_test_cpu_support_instruction_run_from_zero(&state, &opcodes[form], 1u, &after) ||
                after.data.eip != 1u ||
                after.data.esp != (form == 0u ? 0x12347ffeu :
                    0x12348002u) ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(&before, &after) ||
                !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after)) return 0;
            if (form == 0u) {
                lib_memory_copy(&observed, state.memory + 0x7ffeu,
                    sizeof(observed));
                if ((observed & mask) !=
                    (x86_core_soft_test_cpu_pushf_real_flags_image(profiles[profile],
                        (lib_u16)flags) & mask) ||
                    (profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80386 &&
                        (observed & 0x8000u) != 0u)) return 0;
            } else if ((after.data.eflags & mask) !=
                    (x86_core_soft_test_cpu_pushf_real_flags_image(profiles[profile],
                        profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80286 ?
                            (lib_u16)((image & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL |
                                X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT)) | (flags &
                                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT))) : image)
                        & mask) ||
                (after.data.eflags & 0xffff0000u) !=
                    (flags & 0xffff0000u)) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_pushf_expect_ud(x86_core_base_cpu_profile profile,
    const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;

    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    state.cpu.data.esp = 0x8000u;
    return x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, code, bytes, 6u);
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_attributes(x86_core_base_cpu_profile profile)
{
    static const lib_u8 prefixes[][2] = {
        {0x66u,0u}, {0x67u,0u}, {0x66u,0x67u}
    };
    for (lib_u8 attribute = 0u; attribute != 3u; ++attribute) {
        for (lib_u8 opcode = 0x9cu; opcode <= 0x9du; ++opcode) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers before;
            x86_core_soft_cpu_registers after = {0};
            lib_u8 code[] = {prefixes[attribute][0],opcode,0u};
            lib_u8 bytes = attribute == 2u ? 3u : 2u;
            lib_u8 width = attribute == 0u || attribute == 2u ? 4u : 2u;
            lib_u32 image = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
            lib_u32 observed = 0u;

            if (attribute == 2u) {
                code[1] = prefixes[attribute][1];
                code[2] = opcode;
            }
            x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
            state.cpu.data.esp = 0x12348000u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | 0x02u;
            if (opcode == 0x9du)
                lib_memory_copy(state.memory + 0x8000u, &image, width);
            before = state.cpu;
            if (!x86_core_soft_test_cpu_support_instruction_run_from_zero(&state, code, bytes, &after) ||
                after.data.eip != bytes || after.data.esp !=
                    (opcode == 0x9cu ? 0x12348000u - width :
                        0x12348000u + width) ||
                !x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(&before, &after) ||
                !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after)) return 0;
            if (opcode == 0x9cu) {
                lib_memory_copy(&observed, state.memory +
                    ((0x12348000u - width) & 0xffffu), width);
                if ((width == 4u ? observed !=
                        ((before.data.eflags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED |
                            X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) | 0x02u) :
                        (observed & 0xffffu) !=
                            (((before.data.eflags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED) |
                                0x02u) & 0xffffu)) ||
                    after.data.eflags !=
                        (before.data.eflags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) return 0;
            } else if (after.data.eflags != (width == 4u ?
                ((image & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF |
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM)) | (before.data.eflags &
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM |
                        X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) | 0x02u) :
                ((image & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED | 0xffff0000u)) |
                    (before.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED |
                    0xffff0000u)) | 0x02u))) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_attribute_rejects(void)
{
    static const lib_u8 prefixes[][2] = {
        {0x66u,0u}, {0x67u,0u}, {0x66u,0x67u}
    };
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };

    for (lib_size profile = 0u; profile < sizeof(legacy) /
        sizeof(legacy[0]); ++profile) {
        for (lib_u8 prefix = 0u; prefix != 3u; ++prefix) {
            for (lib_u8 opcode = 0x9cu; opcode <= 0x9du; ++opcode) {
                lib_u8 code[] = {prefixes[prefix][0],opcode,0u};
                lib_u8 bytes = prefix == 2u ? 3u : 2u;

                if (prefix == 2u) {
                    code[1] = prefixes[prefix][1];
                    code[2] = opcode;
                }
                if (!x86_core_soft_test_cpu_pushf_expect_ud(legacy[profile], code, bytes)) return 0;
            }
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_lock(x86_core_base_cpu_profile profile)
{
    static const lib_u8 prefixes[][2] = {
        {0u,0u}, {0x66u,0u}, {0x67u,0u}, {0x66u,0x67u}
    };

    for (lib_u8 attribute = 0u; attribute != 4u; ++attribute) {
        for (lib_u8 opcode = 0x9cu; opcode <= 0x9du; ++opcode) {
            lib_u8 code[] = {0xf0u,opcode,0u,0u};
            lib_u8 bytes = attribute == 0u ? 2u :
                attribute == 3u ? 4u : 3u;

            if (attribute != 0u) {
                code[1] = prefixes[attribute][0];
                code[2] = opcode;
            }
            if (attribute == 3u) {
                code[2] = prefixes[attribute][1];
                code[3] = opcode;
            }
            if (!x86_core_soft_test_cpu_pushf_expect_ud(profile, code,
                bytes)) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_legacy_forms(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][2] = {
        {0x9cu,0u}, {0x66u,0x9cu}, {0x9du,0u}, {0x66u,0x9du}
    };
    const lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;

    for (lib_u8 form = 0u; form != 4u; ++form) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after = {0};
        lib_u32 image = form < 2u ? 0u :
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        lib_u8 bytes = form == 1u || form == 3u ? 2u : 1u;
        lib_u8 width = form == 1u || form == 3u ? 4u : 2u;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
        state.cpu.data.esp = 0x8000u;
        state.cpu.data.eflags = flags;
        if (form >= 2u)
            lib_memory_copy(state.memory + 0x8000u, &image, width);
        if (!x86_core_soft_test_cpu_support_instruction_run_from_zero(&state, forms[form], bytes, &after) ||
            after.data.eip != bytes ||
            after.data.esp != 0x8000u + (form < 2u ?
                (lib_u32)(0u - width) : width)) return 0;
        if (form < 2u) {
            lib_memory_copy(&image, state.memory + (lib_u16)after.data.esp,
                width);
            if (image != (form == 0u ?
                (((flags & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED) | 0x02u) & 0xffffu) :
                ((flags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM |
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF)) | 0x02u))) return 0;
        } else if ((after.data.eflags &
            (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF)) != image ||
            (form == 2u && (after.data.eflags & 0xffff0000u) !=
                (flags & 0xffff0000u)) ||
            (form == 3u && (after.data.eflags &
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF |
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED & ~0x02u))) !=
                (flags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF |
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED & ~0x02u))))) return 0;
    }
    return 1;
}

static void x86_core_soft_test_cpu_pushf_prepare_protected(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    state->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    state->cpu.data.cs.flagValid = LIB_TRUE;
    state->cpu.data.cs.selector = 0x08u;
    state->cpu.data.cs.sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    state->cpu.data.cs.base = 0x2000u;
    state->cpu.data.cs.limit = 0xffffu;
    state->cpu.data.cs.seg.executable = LIB_TRUE;
    state->cpu.data.cs.seg.exec.readable = LIB_TRUE;
    state->cpu.data.cs.seg.exec.defsize = LIB_FALSE;
    state->cpu.data.ss.flagValid = LIB_TRUE;
    state->cpu.data.ss.selector = 0x18u;
    state->cpu.data.ss.sregtype = X86_CORE_SOFT_CPU_SREG_STACK;
    state->cpu.data.ss.base = 0x4000u;
    state->cpu.data.ss.limit = 0xffffu;
    state->cpu.data.ss.seg.data.writable = LIB_TRUE;
    state->cpu.data.ss.seg.data.big = LIB_FALSE;
    state->cpu.data.esp = 0x8000u;
}

static lib_status x86_core_soft_test_cpu_pushf_protected_run(x86_core_soft_test_cpu_support_instruction_fixture *state,
    const lib_u8 *code, lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    lib_memory_copy(state->memory + state->cpu.data.cs.base, code, bytes);
    x86_core_soft_cpu_execution_refresh(&state->execution);
    *after = state->cpu;
    return state->execution.stop_requested ? LIB_STATUS_INTERNAL_ERROR :
        LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_protected_iopl(x86_core_base_cpu_profile profile)
{
    static const lib_u8 popfw[] = {0x9du};

    for (lib_u8 pass = 0u; pass != 3u; ++pass) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after = {0};
        const lib_u32 iopl = pass == 2u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL : 0u;
        const lib_u32 image = X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL;
        const lib_u32 expected_if = pass == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        const lib_u32 expected_iopl = pass == 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL : iopl;

        x86_core_soft_test_cpu_pushf_prepare_protected(&state, profile);
        state.cpu.data.cs.dpl = pass == 0u ? 0u : 3u;
        state.cpu.data.ss.dpl = state.cpu.data.cs.dpl;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | iopl;
        lib_memory_copy(state.memory + 0xc000u, &image, 2u);
        if (x86_core_soft_test_cpu_pushf_protected_run(&state, popfw, sizeof(popfw), &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) != expected_if ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL) != expected_iopl ||
            (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) != X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF ||
            after.data.eip != 1u) {
            lib_c_fprintf(lib_c_stderr, "iopl pass=%u flags=%08x eip=%08x fault=%u\n",
                pass, after.data.eflags, after.data.eip,
                state.fault.valid);
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_stack_faults(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][2] = {{0x9cu,0u}, {0x66u,0x9du}};

    for (lib_u8 pass = 0u; pass != 2u; ++pass) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after = {0};
        lib_u32 image = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        lib_u32 observed = 0u;

        x86_core_soft_test_cpu_pushf_prepare_protected(&state, profile);
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
        if (pass) state.cpu.data.ss.limit = 0x7fffu;
        else state.cpu.data.ss.seg.data.writable = LIB_FALSE;
        lib_memory_copy(state.memory + 0xc000u, &image, sizeof(image));
        before = state.cpu;
        if (!pass) {
            if (x86_core_soft_test_cpu_pushf_protected_run(&state, forms[pass], 1u, &after) !=
                    LIB_STATUS_INTERNAL_ERROR || !state.fault.valid ||
                after.data.eip != 0u || after.data.esp != 0x8000u ||
                after.data.eflags != before.data.eflags) return 0;
        } else if (x86_core_soft_test_cpu_pushf_protected_run(&state, forms[pass], 2u, &after) !=
                LIB_STATUS_OK || !x86_core_soft_cpu_is_shutdown(&state.execution) ||
            state.execution.stop_requested || state.fault.valid ||
            !state.delivered_exception.valid ||
            state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
            after.data.eip != 0u || after.data.esp != 0x8000u ||
            after.data.eflags != before.data.eflags) return 0;
        lib_memory_copy(&observed, state.memory + 0xc000u,
            sizeof(observed));
        if (observed != image) return 0;
    }
    return 1;
}

static void x86_core_soft_test_cpu_pushf_prepare_vm86(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile, lib_u32 flags)
{
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0,
        0xffu,0xffu,0,0x20u,0,0x9au,0x40u,0,
        0xffu,0xffu,0,0,0,0x92u,0xcfu,0
    };
    const lib_u8 gate[] = {0u,1u,0x08u,0u,0u,0x8eu,0u,0u};
    lib_u8 tss[10] = {0};

    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    tss[5] = 0x90u;
    tss[8] = 0x10u;
    lib_memory_copy(state->memory + 0x300u, gdt, sizeof(gdt));
    lib_memory_copy(state->memory + 0x400u + 0x0du * 8u, gate,
        sizeof(gate));
    lib_memory_copy(state->memory + 0x500u, tss, sizeof(tss));
    state->memory[0x2100u] = 0xf4u;
    state->cpu.data.cr0 |= X86_CORE_BASE_VCPU_CR0_PE;
    state->cpu.data.gdtr.flagValid = LIB_TRUE;
    state->cpu.data.gdtr.sregtype = X86_CORE_SOFT_CPU_SREG_GDTR;
    state->cpu.data.gdtr.base = 0x300u;
    state->cpu.data.gdtr.limit = 31u;
    state->cpu.data.idtr.flagValid = LIB_TRUE;
    state->cpu.data.idtr.sregtype = X86_CORE_SOFT_CPU_SREG_IDTR;
    state->cpu.data.idtr.base = 0x400u;
    state->cpu.data.idtr.limit = 0x6fu;
    state->cpu.data.cs.flagValid = LIB_TRUE;
    state->cpu.data.cs.selector = 0u;
    state->cpu.data.cs.base = 0u;
    state->cpu.data.cs.limit = 0xffffu;
    state->cpu.data.cs.dpl = 3u;
    state->cpu.data.cs.seg.exec.defsize = LIB_FALSE;
    state->cpu.data.ss.flagValid = LIB_TRUE;
    state->cpu.data.ss.selector = 0u;
    state->cpu.data.ss.base = 0u;
    state->cpu.data.ss.limit = 0xffffu;
    state->cpu.data.ss.dpl = 3u;
    state->cpu.data.ss.seg.data.big = LIB_FALSE;
    state->cpu.data.tr.flagValid = LIB_TRUE;
    state->cpu.data.tr.selector = 0x28u;
    state->cpu.data.tr.sregtype = X86_CORE_SOFT_CPU_SREG_TR;
    state->cpu.data.tr.base = 0x500u;
    state->cpu.data.tr.limit = 0x67u;
    state->cpu.data.tr.sys.type = X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY;
    state->cpu.data.esp = 0x8000u;
    state->cpu.data.eflags = flags;
}

static lib_i32 x86_core_soft_test_cpu_pushf_test_vm86(x86_core_base_cpu_profile profile)
{
    static const lib_u8 forms[][2] = {
        {0x9cu,0u}, {0x9du,0u}, {0x66u,0x9cu}, {0x66u,0x9du}
    };

    for (lib_u8 form = 0u; form != 4u; ++form) {
        for (lib_u8 pass = 0u; pass != (form == 2u ? 1u : 4u);
            ++pass) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            x86_core_soft_cpu_registers after = {0};
            lib_u32 flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF |
                (pass == 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL :
                    ((lib_u32)(pass - 1u) << 12u)) |
                (form == 2u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF : 0u);
            const lib_u32 image = X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
                (form == 3u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM : 0u);
            lib_u32 observed = 0u;
            lib_status status;

            x86_core_soft_test_cpu_pushf_prepare_vm86(&state, profile, flags);
            if (form == 1u || form == 3u)
                lib_memory_copy(state.memory + 0x8000u, &image,
                    form == 1u ? 2u : 4u);
            status = x86_core_soft_test_cpu_support_instruction_run(&state, forms[form],
                form >= 2u ? 2u : 1u, &after);
            if (status != LIB_STATUS_OK || state.fault.valid) return 0;
            if (pass != 0u) {
                if (after.data.cs.selector != 0x08u ||
                    after.data.ss.selector != 0x10u ||
                    after.data.eip != 0x100u ||
                    (after.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM) != 0u) return 0;
            } else if (form == 0u &&
                (after.data.esp != 0x7ffeu || after.data.eip != 1u))
                return 0;
            else if (form == 1u &&
                (after.data.esp != 0x8002u || after.data.eip != 1u ||
                (after.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF)) !=
                    image)) return 0;
            else if (form == 2u) {
                lib_memory_copy(&observed, state.memory + 0x7ffcu,
                    sizeof(observed));
                if (after.data.eip != 2u || after.data.esp != 0x7ffcu ||
                    observed != ((flags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM |
                        X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED)) | 0x02u))
                    return 0;
            }
            else if (form == 3u &&
                (after.data.eip != 2u || after.data.esp != 0x8004u ||
                (after.data.eflags & (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL |
                    X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF)) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
                        X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF))) {
                lib_c_printf("VM86 POPFD flags=%x ip=%x sp=%x\n",
                    (unsigned)after.data.eflags, (unsigned)after.data.eip,
                    (unsigned)after.data.esp);
                return 0;
            }
        }
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_pushf_test_286_real_preservation(void)
{
    const lib_u8 code[] = {0x9du};
    const lib_u32 privileged = X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL;
    lib_u8 old_bits, popped_bits;
    lib_bool passed = LIB_TRUE;

    for (old_bits = 0u; old_bits < 8u; ++old_bits)
    for (popped_bits = 0u; popped_bits < 8u; ++popped_bits) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before, after;
        const lib_u16 popped = (lib_u16)(((lib_u32)popped_bits << 12u) | 0x0cd5u);
        lib_u32 expected;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80286);
        state.cpu.data.eflags = ((lib_u32)old_bits << 12u) | 0x02u;
        state.cpu.data.sp = 0x8000u;
        before = state.cpu;
        expected = (before.data.eflags & privileged) | (popped & 0x0fd5u);
        if (x86_core_soft_test_cpu_support_instruction_write(&state, 0x8000u, &popped, sizeof(popped),
                X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_support_instruction_run(&state, code, sizeof(code), &after) != LIB_STATUS_OK ||
            state.fault.valid || (after.data.eflags & 0x7fd5u) != expected ||
            after.data.sp != 0x8002u || after.data.eip != 1u ||
            !x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(&before, &after) || !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after)) {
            lib_c_printf("286 real POPF old=%u popped=%u flags=%x expected=%x\n",
                (unsigned)old_bits, (unsigned)popped_bits,
                (unsigned)after.data.eflags, (unsigned)expected);
            passed = LIB_FALSE;
        }
    }
    return passed;
}

static lib_bool x86_core_soft_test_cpu_pushf_test_protected_privilege_matrix(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u8 forms[][2] = {{0x9du,0u}, {0x66u,0x9du}};
    lib_u32 failures[3] = {0u,0u,0u}, cases[3] = {0u,0u,0u};
    lib_size profile;
    lib_u8 form, cpl, old_bits, popped_bits, if_bits;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (form = 0u; form < (profiles[profile] ==
        X86_CORE_BASE_CPU_PROFILE_80286 ? 1u : 2u); ++form)
    for (cpl = 0u; cpl < 4u; ++cpl)
    for (old_bits = 0u; old_bits < 8u; ++old_bits)
    for (popped_bits = 0u; popped_bits < 8u; ++popped_bits)
    for (if_bits = 0u; if_bits < 4u; ++if_bits) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers before, after;
        const lib_u8 width = form == 0u ? 2u : 4u;
        const lib_u32 popped = ((lib_u32)popped_bits << 12u) | 0x0cd5u |
            ((if_bits & 2u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
        lib_u32 expected;

        x86_core_soft_test_cpu_pushf_prepare_protected(&state, profiles[profile]);
        state.cpu.data.cs.dpl = cpl;
        state.cpu.data.cs.selector |= cpl;
        state.cpu.data.ss.dpl = cpl;
        state.cpu.data.ss.selector |= cpl;
        state.cpu.data.eflags = ((lib_u32)old_bits << 12u) | 0x02u |
            ((if_bits & 1u) != 0u ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
        before = state.cpu;
        expected = popped;
        if (cpl != 0u)
            expected = (expected & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL) |
                (before.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
        if (cpl > (old_bits & 3u))
            expected = (expected & ~X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) |
                (before.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF);
        lib_memory_copy(state.memory + 0xc000u, &popped, width);
        ++cases[profile];
        if (x86_core_soft_test_cpu_pushf_protected_run(&state, forms[form], form + 1u, &after) !=
                LIB_STATUS_OK || state.fault.valid ||
            (after.data.eflags & 0x7fd5u) != expected ||
            after.data.sp != 0x8000u + width || after.data.eip != form + 1u ||
            !x86_core_soft_test_cpu_support_instruction_gprs_except_esp_same(&before, &after) || !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after))
            ++failures[profile];
    }
    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile) {
        lib_c_printf("protected POPF profile=%u cases=%u failures=%u\n",
            (unsigned)profiles[profile], (unsigned)cases[profile],
            (unsigned)failures[profile]);
        if (failures[profile] != 0u) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_pushf_test_starting_sp(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186, X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const lib_u16 starts[] = {0u,1u,2u,0xffffu};
    lib_size profile, start;

    for (profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]); ++profile)
    for (start = 0u; start < sizeof(starts) / sizeof(starts[0]); ++start) {
        x86_core_soft_test_cpu_support_instruction_fixture state;
        x86_core_soft_cpu_registers after;
        const lib_u8 opcode = 0x9cu;
        const lib_bool shutdown = profiles[profile] >= X86_CORE_BASE_CPU_PROFILE_80286 &&
            starts[start] == 1u;
        const lib_u16 expected_sp = (lib_u16)(starts[start] - 2u);
        lib_u16 image = 0u;

        x86_core_soft_test_cpu_support_instruction_prepare(&state, profiles[profile]);
        state.cpu.data.sp = starts[start];
        state.cpu.data.eflags = 0x43u;
        state.cpu.data.cs.base = 0x2000u;
        state.memory[0x2000u] = opcode;
        x86_core_soft_cpu_execution_refresh(&state.execution);
        after = state.cpu;
        if (shutdown) {
            if (!x86_core_soft_cpu_is_shutdown(&state.execution) ||
                state.execution.stop_requested ||
                !state.delivered_exception.valid ||
                state.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                after.data.eip != 0u || after.data.sp != starts[start])
                return LIB_FALSE;
        } else {
            lib_memory_copy(&image, state.memory + expected_sp, 1u);
            lib_memory_copy((lib_u8 *)&image + 1u,
                state.memory + (lib_u16)(expected_sp + 1u), 1u);
            if (state.execution.stop_requested || state.fault.valid ||
                after.data.eip != 1u || after.data.sp != expected_sp ||
                image != x86_core_soft_test_cpu_pushf_real_flags_image(profiles[profile], 0x43u)) {
                lib_c_printf("PUSHF SP profile=%u start=%x stop=%u ip=%x sp=%x image=%x\n",
                    (unsigned)profiles[profile], starts[start],
                    state.execution.stop_requested, after.data.eip, after.data.sp, image);
                return LIB_FALSE;
            }
        }
    }
    return LIB_TRUE;
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    if (!x86_core_soft_test_cpu_pushf_test_starting_sp()) return 1;
    lib_bool real_ok = x86_core_soft_test_cpu_pushf_test_286_real_preservation();
    lib_bool protected_ok = x86_core_soft_test_cpu_pushf_test_protected_privilege_matrix();

    if (!real_ok || !protected_ok) return 1;
    if (!x86_core_soft_test_cpu_pushf_test_defaults()) { lib_c_fprintf(lib_c_stderr, "%s", "defaults\n"); return 1; }
    if (!x86_core_soft_test_cpu_pushf_test_attribute_rejects()) return 1;
    for (lib_size profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        if (!x86_core_soft_test_cpu_pushf_test_attributes(profiles[profile]) ||
            !x86_core_soft_test_cpu_pushf_test_lock(profiles[profile]) ||
            !x86_core_soft_test_cpu_pushf_test_legacy_forms(profiles[profile]) ||
            !x86_core_soft_test_cpu_pushf_test_protected_iopl(profiles[profile]) ||
            !x86_core_soft_test_cpu_pushf_test_stack_faults(profiles[profile]) ||
            !x86_core_soft_test_cpu_pushf_test_vm86(profiles[profile])) {
            lib_c_fprintf(lib_c_stderr, "PUSHF/POPF profile=%u\n",
                (unsigned)profiles[profile]);
            return 1;
        }
    }
    lib_c_printf("%s\n", "PUSHF-POPF:OK");
    lib_c_printf("%s\n", "PUSHF-POPF:OK");
    lib_c_printf("%s\n", "PUSHF-POPF-PROFILES:OK");
    lib_c_printf("%s\n", "CPU-PUSHF-POPF:OK");
    return 0;
}
