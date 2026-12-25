#include "lib/types/memory_interface.h"
#include "support/cpu_instruction_fixture.h"
#include "lib/types/file_interface.h"

/* REAL_UD_TERMINAL_CPU_OWNER: invalid prefixes stop at the CPU owner. */
#define X86_CORE_SOFT_TEST_CPU_PREFIX_ATTRIBUTES_CMP_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF)

typedef struct x86_core_soft_test_cpu_prefix_attributes_machine {
    x86_core_soft_test_cpu_support_instruction_fixture chip;
} x86_core_soft_test_cpu_prefix_attributes_machine;

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_prepare(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_prefix_attributes_machine *state)
{
    if (state == LIB_NULL) return 0;
    x86_core_soft_test_cpu_support_instruction_prepare(&state->chip, profile);
    return 1;
}

static lib_status x86_core_soft_test_cpu_prefix_attributes_write(x86_core_soft_test_cpu_prefix_attributes_machine *state,
    lib_u32 address, const void *bytes, lib_size byte_count)
{
    if (byte_count > 255u) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_soft_test_cpu_support_instruction_write(&state->chip, address, bytes, (lib_u8)byte_count,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u);
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_preflight_ud(x86_core_soft_test_cpu_prefix_attributes_machine *state)
{
    state->chip.cpu.data.idtr.limit = 0x17u;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_run(x86_core_soft_test_cpu_prefix_attributes_machine *state,
    const lib_u8 *code, lib_size code_size, lib_u32 instructions,
    x86_core_soft_cpu_registers *out_cpu, x86_core_base_cpu_fault_snapshot *out_diagnostic,
    lib_status *out_status)
{
    lib_u32 step;
    lib_u32 address;

    if (state == LIB_NULL || code == LIB_NULL || out_cpu == LIB_NULL ||
        out_diagnostic == LIB_NULL || out_status == LIB_NULL ||
        code_size > 255u) return 0;
    address = state->chip.cpu.data.cs.base + state->chip.cpu.data.eip;
    if (x86_core_soft_test_cpu_prefix_attributes_write(state, address, code, code_size) !=
        LIB_STATUS_OK) return 0;
    for (step = 0u; step != instructions; ++step) {
        if (state->chip.cpu.data.flagHalt || state->chip.execution.stop_requested)
            break;
        x86_core_soft_cpu_execution_refresh(&state->chip.execution);
    }
    *out_cpu = state->chip.cpu;
    *out_diagnostic = state->chip.fault;
    *out_status = state->chip.execution.stop_requested ?
        LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_cpu_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ebx == after->data.ebx &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi &&
        before->data.eip == after->data.eip &&
        before->data.eflags == after->data.eflags &&
        x86_core_soft_test_cpu_support_instruction_segments_same(before, after);
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return before->data.ebx == after->data.ebx &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_gprs_same(const x86_core_soft_cpu_registers *before,
    const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ebx == after->data.ebx &&
        before->data.ecx == after->data.ecx &&
        before->data.edx == after->data.edx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi &&
        before->data.edi == after->data.edi;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_ecx_edi(
    const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return before->data.eax == after->data.eax &&
        before->data.ebx == after->data.ebx &&
        before->data.edx == after->data.edx &&
        before->data.esp == after->data.esp &&
        before->data.ebp == after->data.ebp &&
        before->data.esi == after->data.esi;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_segments(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 prefixes[] = {
        0x26u, 0x2eu, 0x36u, 0x3eu, 0x64u, 0x65u
    };
    const lib_u32 bases[] = {
        0x10000u, 0x11000u, 0x12000u, 0x13000u, 0x14000u, 0x15000u
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(prefixes); ++form) {
        x86_core_soft_test_cpu_prefix_attributes_machine state;
        x86_core_base_cpu_fault_snapshot diagnostic;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u8 source = (lib_u8)(0x40u + form);
        const lib_u8 code[] = {
            prefixes[form], 0x8au, 0x06u, 0x00u, 0x01u
        };
        lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
            cpu_profile, &state);

        if (!failed) {
            state.chip.cpu.data.es.base = bases[0u];
            state.chip.cpu.data.cs.base = bases[1u];
            state.chip.cpu.data.ss.base = bases[2u];
            state.chip.cpu.data.ds.base = bases[3u];
            state.chip.cpu.data.fs.base = bases[4u];
            state.chip.cpu.data.gs.base = bases[5u];
            state.chip.cpu.data.fs.flagValid = LIB_TRUE;
            state.chip.cpu.data.gs.flagValid = LIB_TRUE;
            failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, bases[form] + 0x100u, &source, sizeof(source)) !=
                LIB_STATUS_OK;
            state.chip.cpu.data.eax = 0xaabbcc00u;
            before = state.chip.cpu;
            failed |= !x86_core_soft_test_cpu_prefix_attributes_run(&state, code, sizeof(code), 1u,
                &after, &diagnostic, &status) || status != LIB_STATUS_OK ||
                diagnostic.valid || after.data.eip != sizeof(code) ||
                after.data.eax != (0xaabbcc00u | source) ||
                after.data.eflags != before.data.eflags ||
                !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
                !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
        }

        if (failed) {
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_last_wins(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 code[] = { 0x2eu, 0x36u, 0x8au, 0x06u, 0x00u, 0x01u };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 cs_source = 0x11u;
    lib_u8 ss_source = 0x22u;
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        state.chip.cpu.data.cs.base = 0x11000u;
        state.chip.cpu.data.ss.base = 0x12000u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x11100u,
            &cs_source, sizeof(cs_source)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x12100u, &ss_source,
                sizeof(ss_source)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_prefix_attributes_run(&state, code, sizeof(code), 1u, &after,
                &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.valid || after.data.eip != sizeof(code) ||
            after.data.al != ss_source;
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_attributes_and_lock(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 read_operand32[] = {
        0x66u, 0x8bu, 0x06u, 0x00u, 0x01u
    };
    static const lib_u8 write_operand32[] = {
        0x66u, 0x89u, 0x06u, 0x00u, 0x01u
    };
    static const lib_u8 read_address32[] = { 0x67u, 0x8au, 0x06u };
    static const lib_u8 write_address32[] = { 0x67u, 0x88u, 0x06u };
    static const lib_u8 read32[] = { 0x66u, 0x67u, 0x8bu, 0x06u };
    static const lib_u8 write32[] = { 0x66u, 0x67u, 0x89u, 0x06u };
    static const lib_u8 lock_add[] = { 0xf0u, 0x01u, 0x06u, 0x00u, 0x01u };
    static const lib_u8 lock_read[] = { 0xf0u, 0x8bu, 0x06u, 0x00u, 0x01u };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u32 image = 0x11223344u;
    lib_u32 other_image = 0u;
    lib_u8 byte_image = 0u;
    lib_u8 other_byte = 0u;
    lib_u8 observed_byte = 0u;
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        state.chip.cpu.data.esi = 0x0100u;
        before = state.chip.cpu;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &image,
            sizeof(image)) != LIB_STATUS_OK || !x86_core_soft_test_cpu_prefix_attributes_run(&state,
            read32, sizeof(read32), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(read32) || after.data.eax != image ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        image = 0x55667788u;
        state.chip.cpu.data.eax = 0xaabbccdd;
        before = state.chip.cpu;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &image,
            sizeof(image)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_prefix_attributes_run(&state, read_operand32,
                sizeof(read_operand32), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(read_operand32) ||
            after.data.eax != image ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        image = 0x11223344u;
        state.chip.cpu.data.eax = image;
        before = state.chip.cpu;
        failed |= !x86_core_soft_test_cpu_prefix_attributes_run(&state, write_operand32,
            sizeof(write_operand32), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(write_operand32) ||
            after.data.eax != before.data.eax ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &other_image,
                sizeof(other_image)) != LIB_STATUS_OK || other_image != image;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        byte_image = 0x6du;
        other_byte = 0x2bu;
        /* Retained PE-clear cache, not an implicit 67h segment extension. */
        state.chip.cpu.data.ds.limit = 0xffffffffu;
        state.chip.cpu.data.eax = 0xaabbcc00u;
        state.chip.cpu.data.esi = 0x00010100u;
        before = state.chip.cpu;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x00010100u,
            &byte_image, sizeof(byte_image)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &other_byte,
                sizeof(other_byte)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_prefix_attributes_run(&state, read_address32,
                sizeof(read_address32), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(read_address32) ||
            after.data.eax != 0xaabbcc6du ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x00010100u,
                &observed_byte,
                sizeof(byte_image)) != LIB_STATUS_OK ||
            observed_byte != byte_image ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &observed_byte,
                sizeof(other_byte)) != LIB_STATUS_OK ||
            observed_byte != other_byte;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        byte_image = 0x22u;
        other_byte = 0x33u;
        state.chip.cpu.data.ds.limit = 0xffffffffu;
        state.chip.cpu.data.eax = 0xaabbcc6du;
        state.chip.cpu.data.esi = 0x00010100u;
        before = state.chip.cpu;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x00010100u,
            &byte_image, sizeof(byte_image)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &other_byte,
                sizeof(other_byte)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_prefix_attributes_run(&state, write_address32,
                sizeof(write_address32), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(write_address32) ||
            after.data.eax != before.data.eax ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x00010100u, &byte_image,
                sizeof(byte_image)) != LIB_STATUS_OK || byte_image != 0x6du ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &other_byte,
                sizeof(other_byte)) != LIB_STATUS_OK || other_byte != 0x33u;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        state.chip.cpu.data.esi = 0x0100u;
        image = 0x11223344u;
        state.chip.cpu.data.eax = image;
        before = state.chip.cpu;
        failed |= !x86_core_soft_test_cpu_prefix_attributes_run(&state, write32, sizeof(write32),
            1u, &after, &diagnostic, &status) || status != LIB_STATUS_OK ||
            diagnostic.valid || after.data.eip != sizeof(write32) ||
            after.data.eax != before.data.eax ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &image,
                sizeof(image)) != LIB_STATUS_OK || image != 0x11223344u;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        image = 1u;
        state.chip.cpu.data.eax = 2u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &image,
            sizeof(image)) != LIB_STATUS_OK || !x86_core_soft_test_cpu_prefix_attributes_run(&state,
            lock_add, sizeof(lock_add), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(lock_add) ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &image,
                sizeof(image)) != LIB_STATUS_OK || image != 3u;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        image = 0x55667788u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &image,
            sizeof(image)) != LIB_STATUS_OK;
        before = state.chip.cpu;
        failed |= !x86_core_soft_test_cpu_prefix_attributes_preflight_ud(&state) || !x86_core_soft_test_cpu_prefix_attributes_run(&state, lock_read,
            sizeof(lock_read), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            !x86_core_soft_cpu_is_shutdown(&state.chip.execution) ||
            state.chip.execution.stop_requested ||
            !state.chip.delivered_exception.valid ||
            state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
            !x86_core_soft_test_cpu_prefix_attributes_cpu_same(&before,
                    &after) || x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u,
                        &image, sizeof(image)) !=
                LIB_STATUS_OK || image != 0x55667788u;
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_legacy_attributes(void)
{
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers before, after;
    lib_status status;
    lib_i32 failed = 0;

    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286
    };
    static const lib_u8 forms[][6] = {
        { 0x66u, 0x8bu, 0x06u, 0x00u, 0x01u, 0u },
        { 0x67u, 0x8bu, 0x06u, 0x00u, 0x01u, 0u },
        { 0x66u, 0x67u, 0x8bu, 0x06u, 0u, 0u }
    };
    static const lib_size lengths[] = { 5u, 5u, 4u };
    lib_u8 profile;
    lib_u8 form;

    for (profile = 0u; profile != sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        for (form = 0u; form != sizeof(forms) / sizeof(forms[0]);
            ++form) {
            failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(profiles[profile],
                &state);
            if (!failed) {
                before = state.chip.cpu;
                if (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80186) {
                    if (!x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state.chip,
                            forms[form], (lib_u8)lengths[form], 6u)) return 0;
                    continue;
                }
                failed |= !x86_core_soft_test_cpu_prefix_attributes_preflight_ud(&state) || !x86_core_soft_test_cpu_prefix_attributes_run(&state, forms[form],
                    lengths[form], 1u, &after, &diagnostic, &status) ||
                    (profiles[profile] == X86_CORE_BASE_CPU_PROFILE_80286 ?
                        (status != LIB_STATUS_OK || diagnostic.valid ||
                            !x86_core_soft_cpu_is_shutdown(&state.chip.execution) ||
                            state.chip.execution.stop_requested ||
                            !state.chip.delivered_exception.valid ||
                            state.chip.delivered_exception.exception_mask !=
                                X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) :
                        (status != LIB_STATUS_INTERNAL_ERROR || !diagnostic.valid ||
                            !X86_CORE_SOFT_CPU_BIT_IS_SET(diagnostic.exception_mask,
                                X86_CORE_BASE_VCPUINS_EXCEPT_UD))) ||
                    !x86_core_soft_test_cpu_prefix_attributes_cpu_same(&before, &after);
            }

            if (failed) {
                return 0;
            }
        }
    }
    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_lock_group_legality(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 forms[][7] = {
        { 0xf0u, 0x0fu, 0xa3u, 0x06u, 0x00u, 0x01u, 0u },
        { 0xf0u, 0x0fu, 0xbau, 0x26u, 0x00u, 0x01u, 0u },
        { 0xf0u, 0xf6u, 0x06u, 0x00u, 0x01u, 0x01u, 0u },
        { 0xf0u, 0xf7u, 0x06u, 0x00u, 0x01u, 0x01u, 0u },
        { 0xf0u, 0xfeu, 0x16u, 0x00u, 0x01u, 0u, 0u },
        { 0xf0u, 0xffu, 0x16u, 0x00u, 0x01u, 0u, 0u }
    };
    static const lib_size lengths[] = { 6u, 7u, 6u, 7u, 5u, 5u };
    lib_u8 form;

    for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
        x86_core_soft_test_cpu_prefix_attributes_machine state;
        x86_core_base_cpu_fault_snapshot diagnostic;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u16 image = 0x1234u;
        lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
            cpu_profile, &state);

        if (!failed) {
            before = state.chip.cpu;
            failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u,
                &image, sizeof(image)) != LIB_STATUS_OK ||
                !x86_core_soft_test_cpu_prefix_attributes_preflight_ud(&state) || !x86_core_soft_test_cpu_prefix_attributes_run(&state,
                    forms[form], lengths[form], 1u, &after, &diagnostic,
                    &status) || status != LIB_STATUS_OK || diagnostic.valid ||
                !x86_core_soft_cpu_is_shutdown(&state.chip.execution) ||
                state.chip.execution.stop_requested ||
                !state.chip.delivered_exception.valid ||
                state.chip.delivered_exception.exception_mask != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN ||
                !x86_core_soft_test_cpu_prefix_attributes_cpu_same(&before, &after) ||
                x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &image, sizeof(image)) !=
                    LIB_STATUS_OK || image != 0x1234u;
        }

        if (failed) {
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_lock_group_writes(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 forms[][5] = {
        { 0xf0u, 0xf6u, 0x16u, 0x00u, 0x01u },
        { 0xf0u, 0xf7u, 0x1eu, 0x00u, 0x01u },
        { 0xf0u, 0xffu, 0x06u, 0x00u, 0x01u }
    };
    static const lib_u16 expected[] = {
        0x12cbu, 0xedccu, 0x1235u
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
        x86_core_soft_test_cpu_prefix_attributes_machine state;
        x86_core_base_cpu_fault_snapshot diagnostic;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u16 image = 0x1234u;
        lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
            cpu_profile, &state);

        if (!failed) {
            before = state.chip.cpu;
            failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u,
                &image, sizeof(image)) != LIB_STATUS_OK ||
                !x86_core_soft_test_cpu_prefix_attributes_run(&state, forms[form],
                    sizeof(forms[form]), 1u, &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.valid ||
                after.data.eip != sizeof(forms[form]) ||
                !x86_core_soft_test_cpu_prefix_attributes_gprs_same(&before, &after) ||
                !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
                x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0100u, &image, sizeof(image)) !=
                    LIB_STATUS_OK || image != expected[form];
        }

        if (failed) {
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_repeated_width_prefixes(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 operand_code[] = {
        0x66u, 0x66u, 0xb8u, 0x78u, 0x56u, 0x34u, 0x12u
    };
    static const lib_u8 address_code[] = {
        0x67u, 0x67u, 0x8au, 0x06u
    };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 selected = 0x5au;
    lib_u8 unselected = 0x3cu;
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        before = state.chip.cpu;
        failed |= !x86_core_soft_test_cpu_prefix_attributes_run(&state, operand_code,
            sizeof(operand_code), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(operand_code) ||
            after.data.eax != 0x12345678u ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        state.chip.cpu.data.ds.limit = 0xffffffffu;
        state.chip.cpu.data.eax = 0xaabbcc00u;
        state.chip.cpu.data.esi = 0x00010100u;
        before = state.chip.cpu;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x00010100u,
            &selected, sizeof(selected)) != LIB_STATUS_OK ||
            x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &unselected,
                sizeof(unselected)) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_prefix_attributes_run(&state, address_code,
                sizeof(address_code), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(address_code) ||
            after.data.eax != 0xaabbcc5au ||
            !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_eax(&before, &after) ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_fixed_segment_and_register(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 fixed_segment[] = { 0x26u, 0xa4u };
    static const lib_u8 register_only[] = {
        0x66u, 0x67u, 0xb8u, 0x44u, 0x33u, 0x22u, 0x11u
    };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers before;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 source = 0x4du;
    lib_u8 target = 0u;
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        state.chip.cpu.data.ds.base = 0x10000u;
        state.chip.cpu.data.es.base = 0x11000u;
        state.chip.cpu.data.esi = 0x0100u;
        state.chip.cpu.data.edi = 0x0200u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x11100u, &source,
            sizeof(source)) != LIB_STATUS_OK || x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x11200u, &target, sizeof(target)) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_prefix_attributes_run(&state, fixed_segment,
                sizeof(fixed_segment), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(fixed_segment) || after.data.esi != 0x0101u ||
            after.data.edi != 0x0201u || x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x11200u, &target, sizeof(target)) != LIB_STATUS_OK ||
            target != source;
    }

    if (failed) {
        return 0;
    }

    failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(cpu_profile,
        &state);
    if (!failed) {
        before = state.chip.cpu;
        failed |= !x86_core_soft_test_cpu_prefix_attributes_run(&state, register_only,
            sizeof(register_only), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(register_only) ||
            after.data.eax != 0x11223344u ||
            after.data.ebx != before.data.ebx ||
            after.data.ecx != before.data.ecx ||
            after.data.edx != before.data.edx ||
            after.data.esp != before.data.esp ||
            after.data.ebp != before.data.ebp ||
            after.data.esi != before.data.esi ||
            after.data.edi != before.data.edi ||
            after.data.eflags != before.data.eflags ||
            !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after);
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_rep_movs(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 code[] = { 0xf3u, 0xa4u, 0xf4u };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 source[] = { 0x31u, 0x42u, 0x53u };
    lib_u8 target[] = { 0u, 0u, 0u };
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        state.chip.cpu.data.ds.base = 0x10000u;
        state.chip.cpu.data.es.base = 0x11000u;
        state.chip.cpu.data.esi = 0x0100u;
        state.chip.cpu.data.edi = 0x0200u;
        state.chip.cpu.data.ecx = 0x11220003u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x10100u, source,
            sizeof(source)) != LIB_STATUS_OK || x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x11200u, target, sizeof(target)) !=
                LIB_STATUS_OK || !x86_core_soft_test_cpu_prefix_attributes_run(&state, code,
                    sizeof(code), 4u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(code) || after.data.esi != 0x0103u ||
            after.data.edi != 0x0203u || after.data.ecx != 0x11220000u ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x11200u, target,
                sizeof(target)) != LIB_STATUS_OK ||
            lib_memory_compare(source, target, sizeof(source)) != 0;
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_rep_edges(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 code[] = { 0xf3u, 0xa4u, 0xf4u };
    const lib_u32 counts[] = { 0u, 1u };
    lib_u8 form;

    for (form = 0u; form != sizeof(counts) / sizeof(counts[0]); ++form) {
        x86_core_soft_test_cpu_prefix_attributes_machine state;
        x86_core_base_cpu_fault_snapshot diagnostic;
        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u8 source = 0x5au;
        lib_u8 target = 0xc3u;
        lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
            cpu_profile, &state);

        if (!failed) {
            state.chip.cpu.data.esi = 0x0100u;
            state.chip.cpu.data.edi = 0x0200u;
            state.chip.cpu.data.ecx = 0x33440000u | counts[form];
            failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u,
                &source, sizeof(source)) != LIB_STATUS_OK ||
                x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0200u, &target,
                    sizeof(target)) != LIB_STATUS_OK ||
                !x86_core_soft_test_cpu_prefix_attributes_run(&state, code, sizeof(code),
                    counts[form] + 2u, &after, &diagnostic, &status) ||
                status != LIB_STATUS_OK || diagnostic.valid ||
                after.data.eip != sizeof(code) ||
                after.data.ecx != 0x33440000u ||
                after.data.esi != 0x0100u + counts[form] ||
                after.data.edi != 0x0200u + counts[form] ||
                x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0200u, &target,
                    sizeof(target)) != LIB_STATUS_OK ||
                target != (counts[form] ? source : 0xc3u);
        }

        if (failed) {
            return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_repne_movs(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 code[] = { 0xf2u, 0xa4u };
    x86_core_soft_test_cpu_prefix_attributes_machine state;
    x86_core_base_cpu_fault_snapshot diagnostic;
    x86_core_soft_cpu_registers after;
    lib_status status;
    lib_u8 source = 0x7eu;
    lib_u8 target = 0u;
    lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
        cpu_profile, &state);

    if (!failed) {
        state.chip.cpu.data.esi = 0x0100u;
        state.chip.cpu.data.edi = 0x0200u;
        state.chip.cpu.data.ecx = 0x55660001u;
        failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0100u, &source,
            sizeof(source)) != LIB_STATUS_OK || x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0200u, &target, sizeof(target)) !=
            LIB_STATUS_OK || !x86_core_soft_test_cpu_prefix_attributes_run(&state, code,
                sizeof(code), 1u, &after, &diagnostic, &status) ||
            status != LIB_STATUS_OK || diagnostic.valid ||
            after.data.eip != sizeof(code) || after.data.esi != 0x0101u ||
            after.data.edi != 0x0201u || after.data.ecx != 0x55660000u ||
            x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0200u, &target,
                sizeof(target)) != LIB_STATUS_OK || target != source;
    }

    return !failed;
}

static lib_i32 x86_core_soft_test_cpu_prefix_attributes_test_mixed_repeat_last_wins(x86_core_base_cpu_profile cpu_profile)
{
    static const lib_u8 forms[][3] = {
        { 0xf2u, 0xf3u, 0xaeu },
        { 0xf3u, 0xf2u, 0xaeu }
    };
    static const lib_u32 budgets[] = { 2u, 1u };
    static const lib_u16 final_cx[] = { 0u, 1u };
    static const lib_u16 final_di[] = { 0x0202u, 0x0201u };
    lib_u8 form;

    for (form = 0u; form != sizeof(forms) / sizeof(forms[0]); ++form) {
        x86_core_soft_test_cpu_prefix_attributes_machine state;
        x86_core_base_cpu_fault_snapshot diagnostic;
        x86_core_soft_cpu_registers before;
        x86_core_soft_cpu_registers after;
        lib_status status;
        lib_u8 image[] = { 0x3cu, 0x3cu };
        lib_u8 observed[] = { 0u, 0u };
        lib_i32 failed = !x86_core_soft_test_cpu_prefix_attributes_prepare(
            cpu_profile, &state);

        if (!failed) {
            state.chip.cpu.data.eax = 0xaabbcc3cu;
            state.chip.cpu.data.edi = 0x77880200u;
            state.chip.cpu.data.ecx = 0x55660002u;
            before = state.chip.cpu;
            failed |= x86_core_soft_test_cpu_prefix_attributes_write(&state, 0x0200u,
                image, sizeof(image)) != LIB_STATUS_OK ||
                !x86_core_soft_test_cpu_prefix_attributes_run(&state, forms[form],
                    sizeof(forms[form]), budgets[form], &after, &diagnostic,
                    &status) || status != LIB_STATUS_OK ||
                diagnostic.valid ||
                after.data.eip != sizeof(forms[form]) ||
                after.data.ecx != (0x55660000u | final_cx[form]) ||
                after.data.edi != (0x77880000u | final_di[form]) ||
                !x86_core_soft_test_cpu_prefix_attributes_gprs_same_except_ecx_edi(&before,
                    &after) ||
                (after.data.eflags & ~X86_CORE_SOFT_TEST_CPU_PREFIX_ATTRIBUTES_CMP_FLAGS) !=
                    (before.data.eflags & ~X86_CORE_SOFT_TEST_CPU_PREFIX_ATTRIBUTES_CMP_FLAGS) ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_PREFIX_ATTRIBUTES_CMP_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF) ||
                !x86_core_soft_test_cpu_support_instruction_segments_same(&before, &after) ||
                x86_core_soft_test_cpu_support_instruction_read_data(&state.chip, 0x0200u, observed,
                    sizeof(observed)) != LIB_STATUS_OK ||
                lib_memory_compare(image, observed, sizeof(image)) != 0;
        }

        if (failed) {
            return 0;
        }
    }
    return 1;
}

static lib_bool x86_core_soft_test_cpu_prefix_attributes_test_classifier(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_DEFAULT, X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_CPU_PROFILE_8088, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386,
        X86_CORE_BASE_CPU_PROFILE_80486SX, X86_CORE_BASE_CPU_PROFILE_V30
    };
    static const lib_u8 common[] = {0x26u, 0x2eu, 0x36u, 0x3eu, 0xf0u, 0xf2u, 0xf3u};

    for (lib_size p = 0u; p < sizeof(profiles) / sizeof(profiles[0]); ++p) {
        for (lib_u32 opcode = 0u; opcode <= 0xffu; ++opcode) {
            lib_bool expected = LIB_FALSE;
            const lib_bool wide = profiles[p] == X86_CORE_BASE_CPU_PROFILE_80386 ||
                profiles[p] == X86_CORE_BASE_CPU_PROFILE_80486SX;

            for (lib_size i = 0u; i < sizeof(common) / sizeof(common[0]); ++i)
                if (opcode == common[i]) expected = LIB_TRUE;
            if (opcode == 0x64u || opcode == 0x65u)
                expected = wide || profiles[p] == X86_CORE_BASE_CPU_PROFILE_V30;
            if (opcode == 0x66u || opcode == 0x67u) expected = wide;
            if (x86_core_soft_cpu_instruction_is_prefix((lib_u8)opcode, profiles[p]) != expected) {
                lib_c_fprintf(lib_c_stderr, "prefix classifier CPU=%u opcode=%02x failed\n",
                    (lib_u32)profiles[p], opcode);
                return LIB_FALSE;
            }
        }
    }
    return LIB_TRUE;
}

static lib_bool x86_core_soft_test_cpu_prefix_attributes_formula_inputs(void)
{
    const struct {
        lib_u8 code[6];
        lib_u8 length;
        lib_u32 inputs;
    } cases[] = {
        {{0x90u}, 1u, 0u},
        {{0x2eu, 0x90u}, 2u, X86_CORE_BASE_CPU_TIMING_INPUT_SEGMENT_OVERRIDE},
        {{0x66u, 0x67u, 0x90u}, 3u, 0u},
        {{0xf0u, 0x00u, 0x06u, 0x00u, 0x20u}, 5u, X86_CORE_BASE_CPU_TIMING_INPUT_LOCK},
        {{0x2eu, 0xf0u, 0x00u, 0x06u, 0x00u, 0x20u}, 6u,
            X86_CORE_BASE_CPU_TIMING_INPUT_SEGMENT_OVERRIDE | X86_CORE_BASE_CPU_TIMING_INPUT_LOCK}
    };
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX};
    for (lib_size p = 0u; p < sizeof(profiles) / sizeof(profiles[0]); ++p) {
        for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            x86_core_soft_test_cpu_support_instruction_fixture fixture;
            x86_core_soft_cpu_registers after;
            x86_core_soft_test_cpu_support_instruction_prepare(&fixture, profiles[p]);
            if (x86_core_soft_test_cpu_support_instruction_run(&fixture, cases[i].code, cases[i].length,
                    &after) != LIB_STATUS_OK) return LIB_FALSE;
            const x86_core_soft_cpu_timing_result timing = x86_core_soft_cpu_capture_timing(&fixture.execution);
            if ((timing.formula_inputs & (X86_CORE_BASE_CPU_TIMING_INPUT_SEGMENT_OVERRIDE |
                    X86_CORE_BASE_CPU_TIMING_INPUT_LOCK)) != cases[i].inputs) return LIB_FALSE;
        }
    }
    return LIB_TRUE;
}

lib_i32 main(void)
{
    static const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_80386, X86_CORE_BASE_CPU_PROFILE_80486SX
    };
    static const struct {
        const char *name;
        lib_i32 (*run)(x86_core_base_cpu_profile);
    } cases[] = {
        {"segment grid",x86_core_soft_test_cpu_prefix_attributes_test_segments},
        {"last-wins",x86_core_soft_test_cpu_prefix_attributes_test_last_wins},
        {"attribute/LOCK",x86_core_soft_test_cpu_prefix_attributes_test_attributes_and_lock},
        {"LOCK group legality",x86_core_soft_test_cpu_prefix_attributes_test_lock_group_legality},
        {"LOCK group writes",x86_core_soft_test_cpu_prefix_attributes_test_lock_group_writes},
        {"repeated width-prefix",x86_core_soft_test_cpu_prefix_attributes_test_repeated_width_prefixes},
        {"fixed-segment/register",x86_core_soft_test_cpu_prefix_attributes_test_fixed_segment_and_register},
        {"REP MOVS",x86_core_soft_test_cpu_prefix_attributes_test_rep_movs},
        {"REP edges",x86_core_soft_test_cpu_prefix_attributes_test_rep_edges},
        {"REPNE MOVS",x86_core_soft_test_cpu_prefix_attributes_test_repne_movs},
        {"mixed repeat-prefix",x86_core_soft_test_cpu_prefix_attributes_test_mixed_repeat_last_wins}
    };

    if (!x86_core_soft_test_cpu_prefix_attributes_test_classifier() || !x86_core_soft_test_cpu_prefix_attributes_test_legacy_attributes() ||
        !x86_core_soft_test_cpu_prefix_attributes_formula_inputs()) return 1;
    for (lib_size profile = 0u; profile < sizeof(profiles) / sizeof(profiles[0]);
        ++profile) {
        for (lib_size index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
            if (!cases[index].run(profiles[profile])) {
                lib_c_fprintf(lib_c_stderr, "prefix %s CPU=%u failed\n",
                    cases[index].name, profiles[profile]);
                return 1;
            }
        }
    }
    lib_c_printf("CPU-PREFIX-ATTRIBUTES:OK\n");
    return 0;
}
