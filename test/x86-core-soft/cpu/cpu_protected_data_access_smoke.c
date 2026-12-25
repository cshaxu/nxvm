#include "lib/types/memory_interface.h"
#include "support/cpu_protected_fixture.h"
#include "lib/types/file_interface.h"

/* Segment access rules and atomicity live with CPU cached descriptors. */
static lib_bool x86_core_soft_test_cpu_pda_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after,
    lib_bool eax_changes, lib_bool edi_changes)
{
    return (eax_changes || before->data.eax == after->data.eax) &&
        before->data.ecx == after->data.ecx && before->data.edx == after->data.edx &&
        before->data.ebx == after->data.ebx && before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp && before->data.esi == after->data.esi &&
        (edi_changes || before->data.edi == after->data.edi) &&
        before->data.eflags == after->data.eflags &&
        lib_memory_compare(&before->data.es, &after->data.es, sizeof(before->data.es)) == 0 &&
        lib_memory_compare(&before->data.cs, &after->data.cs, sizeof(before->data.cs)) == 0 &&
        lib_memory_compare(&before->data.ss, &after->data.ss, sizeof(before->data.ss)) == 0 &&
        lib_memory_compare(&before->data.ds, &after->data.ds, sizeof(before->data.ds)) == 0 &&
        lib_memory_compare(&before->data.fs, &after->data.fs, sizeof(before->data.fs)) == 0 &&
        lib_memory_compare(&before->data.gs, &after->data.gs, sizeof(before->data.gs)) == 0;
}

static lib_bool x86_core_soft_test_cpu_pda_step(x86_core_soft_test_cpu_support_instruction_fixture *state, const lib_u8 *code,
    lib_u8 bytes, x86_core_soft_cpu_registers *after)
{
    return x86_core_soft_test_cpu_support_instruction_protected_step(state, code, bytes, after);
}

static lib_bool x86_core_soft_test_cpu_pda_default_access(x86_core_base_cpu_profile profile)
{
    static const lib_u8 ds_read[] = {0x8au,0x06u,0x20u,0};
    static const lib_u8 ds_write[] = {0x88u,0x06u,0x21u,0};
    static const lib_u8 ss_read[] = {0x8au,0x46u,0};
    static const lib_u8 stos[] = {0xaau};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u8 value;

    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.eax = 0xaabbcc44u;
    state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x20u] = 0x5au; before = state.cpu;
    if (!x86_core_soft_test_cpu_pda_step(&state, ds_read, sizeof(ds_read), &after) || after.data.eax != 0xaabbcc5au ||
        !x86_core_soft_test_cpu_pda_same(&before, &after, LIB_TRUE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.eax = 0x112233a5u; before = state.cpu;
    if (!x86_core_soft_test_cpu_pda_step(&state, ds_write, sizeof(ds_write), &after) ||
        state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x21u] != 0xa5u ||
        !x86_core_soft_test_cpu_pda_same(&before, &after, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.ebp = 0x30u;
    state.cpu.data.eax = 0x11223344u; state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_STACK_BASE + 0x30u] = 0x6bu;
    before = state.cpu;
    if (!x86_core_soft_test_cpu_pda_step(&state, ss_read, sizeof(ss_read), &after) || after.data.eax != 0x1122336bu ||
        !x86_core_soft_test_cpu_pda_same(&before, &after, LIB_TRUE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.edi = 0x40u;
    state.cpu.data.eax = 0x5566779cu; value = 0u; state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_ES_BASE + 0x40u] = value;
    before = state.cpu;
    return x86_core_soft_test_cpu_pda_step(&state, stos, sizeof(stos), &after) &&
        state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_ES_BASE + 0x40u] == 0x9cu && after.data.edi == 0x41u &&
        x86_core_soft_test_cpu_pda_same(&before, &after, LIB_FALSE, LIB_TRUE);
}

static lib_bool x86_core_soft_test_cpu_pda_modern_attributes(x86_core_base_cpu_profile profile)
{
    static const lib_u8 operand32[] = {0x66u,0x8bu,0x06u,0x20u,0};
    static const lib_u8 address32_ss[] = {0x67u,0x8au,0x45u,0};
    static const lib_u8 lock_read[] = {0xf0u,0x8au,0x06u,0x20u,0};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;
    lib_u32 value = 0x12345678u;

    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile);
    lib_memory_copy(state.memory + X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x20u, &value, sizeof(value)); before = state.cpu;
    if (!x86_core_soft_test_cpu_pda_step(&state, operand32, sizeof(operand32), &after) || after.data.eax != value ||
        !x86_core_soft_test_cpu_pda_same(&before, &after, LIB_TRUE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.ebp = 0x30u;
    state.cpu.data.eax = 0xaabbcc00u; state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_STACK_BASE + 0x30u] = 0x4du;
    before = state.cpu;
    if (!x86_core_soft_test_cpu_pda_step(&state, address32_ss, sizeof(address32_ss), &after) || after.data.eax != 0xaabbcc4du ||
        !x86_core_soft_test_cpu_pda_same(&before, &after, LIB_TRUE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, lock_read, sizeof(lock_read), &before) ||
        !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_pda_legacy_attribute_rejection(void)
{
    static const lib_u8 legacy_prefix[] = {0x66u,0x8au,0x06u,0x20u,0};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;

    x86_core_soft_test_cpu_support_protected_prepare_data(&state, X86_CORE_BASE_CPU_PROFILE_80286); before = state.cpu;
    return x86_core_soft_test_cpu_support_protected_shutdown(&state, legacy_prefix, sizeof(legacy_prefix), &before) &&
        x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE);
}

static lib_bool x86_core_soft_test_cpu_pda_fault_atomicity(x86_core_base_cpu_profile profile)
{
    static const lib_u8 read_ds[] = {0x8au,0x06u,0x20u,0};
    static const lib_u8 read_expand[] = {0x8au,0x06u,0x1fu,0};
    static const lib_u8 write_ds[] = {0x88u,0x06u,0x20u,0};
    static const lib_u8 read_ss[] = {0x8au,0x46u,0};
    static const lib_u8 stos[] = {0xaau};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before;
    lib_u8 sentinel = 0x5au;

    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile);
    state.cpu.data.ds.selector = 0u; state.cpu.data.ds.flagValid = LIB_FALSE; before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, read_ds, sizeof(read_ds), &before) ||
        !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile);
    state.cpu.data.ds.seg.data.writable = LIB_FALSE;
    state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x20u] = sentinel; before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, write_ds, sizeof(write_ds), &before) ||
        state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x20u] != sentinel || !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.ds.limit = 0x1fu; before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, read_ds, sizeof(read_ds), &before) ||
        !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.ds.limit = 0x1fu;
    state.cpu.data.ds.seg.data.expdown = LIB_TRUE; before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, read_expand, sizeof(read_expand), &before) ||
        !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.ss.limit = 0x1fu;
    state.cpu.data.ebp = 0x20u; before = state.cpu;
    if (!x86_core_soft_test_cpu_support_protected_shutdown(&state, read_ss, sizeof(read_ss), &before) ||
        !x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE)) return LIB_FALSE;
    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile); state.cpu.data.es.limit = 0x1fu;
    state.cpu.data.edi = 0x20u; before = state.cpu;
    return x86_core_soft_test_cpu_support_protected_shutdown(&state, stos, sizeof(stos), &before) &&
        x86_core_soft_test_cpu_pda_same(&before, &state.cpu, LIB_FALSE, LIB_FALSE);
}

static lib_bool x86_core_soft_test_cpu_pda_expand_down_success(x86_core_base_cpu_profile profile)
{
    static const lib_u8 read_ds[] = {0x8au,0x06u,0x20u,0};
    x86_core_soft_test_cpu_support_instruction_fixture state;
    x86_core_soft_cpu_registers before, after;

    x86_core_soft_test_cpu_support_protected_prepare_data(&state, profile);
    state.cpu.data.ds.limit = 0x1fu; state.cpu.data.ds.seg.data.expdown = LIB_TRUE;
    state.cpu.data.eax = 0xaabbcc00u; state.memory[X86_CORE_SOFT_TEST_CPU_SUPPORT_PROTECTED_DATA_BASE + 0x20u] = 0x3cu;
    before = state.cpu;
    return x86_core_soft_test_cpu_pda_step(&state, read_ds, sizeof(read_ds), &after) && after.data.eax == 0xaabbcc3cu &&
        x86_core_soft_test_cpu_pda_same(&before, &after, LIB_TRUE, LIB_FALSE);
}

int main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    if (!x86_core_soft_test_cpu_pda_default_access(X86_CORE_BASE_CPU_PROFILE_80286) ||
        !x86_core_soft_test_cpu_pda_legacy_attribute_rejection()) return 1;
    for (lib_size index = 0u; index < sizeof(profiles) / sizeof(profiles[0]); ++index) {
        if (!x86_core_soft_test_cpu_pda_default_access(profiles[index]) || !x86_core_soft_test_cpu_pda_modern_attributes(profiles[index]) ||
            !x86_core_soft_test_cpu_pda_fault_atomicity(profiles[index]) || !x86_core_soft_test_cpu_pda_expand_down_success(profiles[index])) {
            lib_c_fprintf(lib_c_stderr, "CPU-PROTECTED-DATA:profile=%u:FAIL\n", profiles[index]);
            return 1;
        }
    }
    lib_c_printf("%s\n", "PROTECTED-DATA-ACCESS:OK"); lib_c_printf("%s\n", "CPU-PROTECTED-DATA:OK"); return 0;
}
