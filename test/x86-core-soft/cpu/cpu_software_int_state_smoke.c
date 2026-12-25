#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

typedef struct x86_core_soft_test_cpu_software_int_form {
    lib_u8 vector;
    lib_u8 opcode[2];
    lib_u8 bytes;
    lib_i32 requires_overflow;
} x86_core_soft_test_cpu_software_int_form;

static void x86_core_soft_test_cpu_software_int_state_seed(x86_core_soft_test_cpu_support_instruction_fixture *state, lib_u32 flags)
{
    state->cpu.data.eax = 0xaabbccddu;
    state->cpu.data.ecx = 0x11223344u;
    state->cpu.data.edx = 0x55667788u;
    state->cpu.data.ebx = 0x99aabbccu;
    state->cpu.data.esp = 0x8000u;
    state->cpu.data.ebp = 0x120u;
    state->cpu.data.esi = 0x10u;
    state->cpu.data.edi = 0x20u;
    state->cpu.data.eflags = flags;
}

/* REAL_UD_TERMINAL_CPU_OWNER: these negatives limit IDTR before any exception-frame
 * write. Only the CPU owner may seed that private architectural state. */
static lib_bool x86_core_soft_test_cpu_software_int_state_reject(x86_core_soft_test_cpu_support_instruction_fixture *state,
    x86_core_base_cpu_profile profile, const lib_u8 *code, lib_u8 bytes)
{
    x86_core_soft_cpu_registers before, after;
    lib_u8 stack_before[16], stack_after[16];
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    x86_core_soft_test_cpu_software_int_state_seed(state, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
    state->cpu.data.idtr.limit = 0x17u;
    before = state->cpu;
    lib_memory_copy(stack_before, state->memory + 0x7ff0u, sizeof(stack_before));
    if (profile == X86_CORE_BASE_CPU_PROFILE_80186)
        return x86_core_soft_test_cpu_support_instruction_expect_real_fault(state, code, bytes, 6u);
    const lib_status status = x86_core_soft_test_cpu_support_instruction_run(state, code, bytes, &after);
    lib_memory_copy(stack_after, state->memory + 0x7ff0u, sizeof(stack_after));
    if (profile >= X86_CORE_BASE_CPU_PROFILE_80286)
        return status == LIB_STATUS_OK && x86_core_soft_cpu_is_shutdown(&state->execution) &&
            !state->fault.valid && state->delivered_exception.valid &&
            state->delivered_exception.exception_mask == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN &&
            lib_memory_compare(&before, &after, sizeof(before)) == 0 &&
            lib_memory_compare(stack_before, stack_after, sizeof(stack_before)) == 0;
    return status == LIB_STATUS_INTERNAL_ERROR && state->fault.valid &&
        (state->fault.exception_mask & X86_CORE_BASE_VCPUINS_EXCEPT_UD) != 0u &&
        lib_memory_compare(&before, &after, sizeof(before)) == 0 &&
        lib_memory_compare(stack_before, stack_after, sizeof(stack_before)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_software_int_test_rejections(void)
{
    static const x86_core_soft_test_cpu_software_int_form forms[] = {
        { 0x03u, { 0xccu, 0u }, 1u, 0 },
        { 0x31u, { 0xcdu, 0x31u }, 2u, 0 },
        { 0x04u, { 0xceu, 0u }, 1u, 1 }
    };
    static const lib_u8 prefixes[][2] = {
        { 0x66u, 0u },
        { 0x67u, 0u },
        { 0x66u, 0x67u }
    };
    static const x86_core_base_cpu_profile legacy[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const x86_core_base_cpu_profile modern[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(legacy) / sizeof(legacy[0]);
        ++profile) {
        lib_u8 prefix;

        for (prefix = 0u; prefix != sizeof(prefixes) / sizeof(prefixes[0]);
            ++prefix) {
            lib_u8 form;

            for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
                x86_core_soft_test_cpu_support_instruction_fixture state;
                const lib_u8 prefix_bytes = prefix == 2u ? 2u : 1u;
                lib_u8 code[5] = {0};
                lib_memory_copy(code, prefixes[prefix], prefix_bytes);
                lib_memory_copy(code + prefix_bytes, forms[form].opcode, forms[form].bytes);
                if (!x86_core_soft_test_cpu_software_int_state_reject(&state, legacy[profile], code,
                        prefix_bytes + forms[form].bytes)) return 0;
            }
        }
    }
    for (lib_size cpu = 0u; cpu < sizeof(modern) / sizeof(modern[0]); ++cpu)
    for (profile = 0u; profile != 4u; ++profile) {
        lib_u8 form;

        for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
            x86_core_soft_test_cpu_support_instruction_fixture state;
            const lib_u8 prefix_bytes = profile == 0u ? 0u : profile == 3u ? 2u : 1u;
            lib_u8 code[5] = {0xf0u,0,0,0,0};
            if (profile != 0u) lib_memory_copy(code + 1u, prefixes[profile - 1u], prefix_bytes);
            lib_memory_copy(code + 1u + prefix_bytes, forms[form].opcode, forms[form].bytes);
            if (!x86_core_soft_test_cpu_software_int_state_reject(&state, modern[cpu],
                    code, 1u + prefix_bytes + forms[form].bytes)) return 0;
        }
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_software_int_state_transfer(x86_core_base_cpu_profile profile,
    const x86_core_soft_test_cpu_software_int_form *form, const lib_u8 *prefix, lib_u8 prefix_bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    const lib_u8 width = prefix_bytes != 0u && prefix[0] == 0x66u ? 4u : 2u;
    const lib_u16 offset = 0x100u, segment = 0u;
    lib_u32 frame[3] = {0u,0u,0u};
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_software_int_state_seed(&state, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | 0x8000u);
    lib_memory_copy(state.memory, prefix, prefix_bytes);
    lib_memory_copy(state.memory + prefix_bytes, form->opcode, form->bytes);
    lib_memory_copy(state.memory + form->vector * 4u, &offset, sizeof(offset));
    lib_memory_copy(state.memory + form->vector * 4u + 2u, &segment, sizeof(segment));
    state.memory[offset] = 0xf4u;
    before = state.cpu;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    x86_core_soft_cpu_execution_refresh(&state.execution);
    const x86_core_soft_cpu_registers *after = &state.cpu;
    if (state.execution.stop_requested || state.fault.valid || !after->data.flagHalt ||
        after->data.eip != 0x101u || after->data.esp != before.data.esp - 3u * width)
        return LIB_FALSE;
    for (lib_size item = 0u; item < sizeof(frame) / sizeof(frame[0]); ++item)
        lib_memory_copy(&frame[item], state.memory + after->data.esp + item * width,
            width);
    return frame[0] == prefix_bytes + form->bytes &&
        frame[1] == before.data.cs.selector &&
        (frame[2] & 0x0fd5u) == (before.data.eflags & 0x0fd5u) &&
        (frame[2] & 0x02u) != 0u &&
        (width != 4u || (frame[2] & 0xffff0000u) == 0u) &&
        after->data.eax == before.data.eax && after->data.ecx == before.data.ecx &&
        after->data.edx == before.data.edx && after->data.ebx == before.data.ebx &&
        after->data.ebp == before.data.ebp && after->data.esi == before.data.esi &&
        after->data.edi == before.data.edi &&
        lib_memory_compare(&after->data.es, &before.data.es, sizeof(before.data.es)) == 0 &&
        lib_memory_compare(&after->data.cs, &before.data.cs, sizeof(before.data.cs)) == 0 &&
        lib_memory_compare(&after->data.ss, &before.data.ss, sizeof(before.data.ss)) == 0 &&
        lib_memory_compare(&after->data.ds, &before.data.ds, sizeof(before.data.ds)) == 0 &&
        lib_memory_compare(&after->data.fs, &before.data.fs, sizeof(before.data.fs)) == 0 &&
        lib_memory_compare(&after->data.gs, &before.data.gs, sizeof(before.data.gs)) == 0;
}

static lib_bool x86_core_soft_test_cpu_software_int_state_into_clear(x86_core_base_cpu_profile profile,
    const lib_u8 *prefix, lib_u8 prefix_bytes)
{
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    x86_core_soft_test_cpu_support_instruction_prepare(&state, profile);
    x86_core_soft_test_cpu_software_int_state_seed(&state, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF);
    lib_memory_copy(state.memory, prefix, prefix_bytes);
    state.memory[prefix_bytes] = 0xceu;
    state.memory[prefix_bytes + 1u] = 0xf4u;
    before = state.cpu;
    x86_core_soft_cpu_execution_refresh(&state.execution);
    x86_core_soft_cpu_execution_refresh(&state.execution);
    before.data.eip = prefix_bytes + 2u;
    before.data.flagHalt = LIB_TRUE;
    return !state.execution.stop_requested && !state.fault.valid &&
        lib_memory_compare(&before, &state.cpu, sizeof(before)) == 0;
}

static lib_i32 x86_core_soft_test_cpu_software_int_state_real_forms(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286,
        X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const x86_core_soft_test_cpu_software_int_form forms[] = {
        { 0x03u, { 0xccu, 0u }, 1u, 0 },
        { 0x31u, { 0xcdu, 0x31u }, 2u, 0 },
        { 0x04u, { 0xceu, 0u }, 1u, 1 }
    };
    static const lib_u8 no_prefix[] = { 0u };
    static const lib_u8 prefixes[][2] = {
        { 0x66u, 0u },
        { 0x67u, 0u },
        { 0x66u, 0x67u }
    };
    lib_u8 profile;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        lib_u8 form;

        for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
            if (!x86_core_soft_test_cpu_software_int_state_transfer(profiles[profile], &forms[form],
                    no_prefix, 0u))
                return 0;
        }
        if (!x86_core_soft_test_cpu_software_int_state_into_clear(profiles[profile], no_prefix, 0u))
            return 0;
    }
    for (lib_size cpu = 0u; cpu < sizeof(profiles) / sizeof(profiles[0]); ++cpu) {
        if (profiles[cpu] < X86_CORE_BASE_CPU_PROFILE_80386) continue;
        for (profile = 0u; profile != sizeof(prefixes) / sizeof(prefixes[0]);
            ++profile) {
            lib_u8 form;
            lib_u8 prefix_bytes = profile == 2u ? 2u : 1u;

            for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
                if (!x86_core_soft_test_cpu_software_int_state_transfer(profiles[cpu],
                    &forms[form], prefixes[profile], prefix_bytes))
                    return 0;
            }
            if (!x86_core_soft_test_cpu_software_int_state_into_clear(profiles[cpu],
                prefixes[profile], prefix_bytes))
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    if (!x86_core_soft_test_cpu_software_int_state_real_forms() || !x86_core_soft_test_cpu_software_int_test_rejections()) return 1;
    lib_c_printf("%s\n", "SOFTWARE-INT:CPU-ROLLBACK:OK");
    return 0;
}
