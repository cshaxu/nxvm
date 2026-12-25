#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "support/cpu_instruction_fixture.h"
/* REAL_UD_TERMINAL_CPU_OWNER: original invalid forms stay CPU-owned. */

#define X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY 0x5000u
#define X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF)
#define X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | \
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF)

typedef x86_core_soft_test_cpu_support_instruction_fixture x86_core_soft_test_cpu_inc_dec_machine;

static lib_i32 x86_core_soft_test_cpu_inc_dec_prepare(x86_core_base_cpu_profile profile,
    x86_core_soft_test_cpu_inc_dec_machine *state)
{
    x86_core_soft_test_cpu_support_instruction_prepare(state, profile);
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_test_rm_reg_forms(void)
{
    static const lib_u8 forms[][5] = {
        { 0x84u,0xd1u }, { 0x85u,0xd1u }, { 0x66u,0x85u,0xd1u },
        { 0x84u,0x16u,0u,0x50u }, { 0x85u,0x16u,0u,0x50u },
        { 0x66u,0x85u,0x16u,0u,0x50u }
    };
    static const lib_u8 lengths[] = { 2u,2u,3u,4u,4u,5u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u || form == 3u ? 1u :
            (form == 1u || form == 4u ? 2u : 4u);
        const lib_i32 memory = form >= 3u;
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        lib_u8 pass;

        for (pass = 0u; pass != 2u; ++pass) {
            const lib_u32 destination = mask;
            const lib_u32 source = pass ? 0u : (bytes == 1u ? 0x80u :
                (bytes == 2u ? 0x8000u : 0x80000000u));
            const lib_u32 initial_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
            const lib_u32 expected_flags = pass ?
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) :
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF));
            x86_core_soft_test_cpu_inc_dec_machine state;
            x86_core_soft_cpu_registers after;
            x86_core_base_cpu_diagnostic diagnostic;
            lib_u32 observed = 0u;
            lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

            if (!failed) {
                state.cpu.data.ecx = destination;
                state.cpu.data.edx = source;
                state.cpu.data.eflags = initial_flags;
                if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state,
                    X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &destination, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
                failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                    &diagnostic) || diagnostic.first_fault.valid ||
                    after.data.ecx != destination || after.data.edx != source ||
                    (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) != expected_flags;
                if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state,
                    X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                    observed != (destination & mask);
            }
                        if (failed) return 0;
        }
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_test_rm_reg_attribute_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0x85u,0x16u };
    static const lib_u8 rejected_prefix[] = { 0x66u,0x85u,0xd1u };
    static const lib_u8 accepted_legacy[] = { 0x85u,0xd1u };
    const lib_u32 initial_flags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 destination = 0xffffffffu;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.edx = 0x80000000u;
        state.cpu.data.eflags = initial_flags;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
            &destination, sizeof(destination), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK ||
            !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code, sizeof(address_code), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
            after.data.edx != 0x80000000u ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &destination,
                sizeof(destination), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || destination != 0xffffffffu;
    }
        if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.ecx = 0x1122ffffu;
        state.cpu.data.edx = 0xaabb8000u;
        state.cpu.data.eflags = initial_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
        if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.ecx = 0xaabbffffu;
        state.cpu.data.edx = 0x11228000u;
        state.cpu.data.eflags = initial_flags;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.ecx != 0xaabbffffu || after.data.edx != 0x11228000u ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
    }
        return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_add_rm_reg_forms(void)
{
    static const lib_u8 forms[][5] = {
        { 0x00u,0xd1u }, { 0x01u,0xd1u }, { 0x66u,0x01u,0xd1u },
        { 0x02u,0xd1u }, { 0x03u,0xd1u }, { 0x66u,0x03u,0xd1u },
        { 0x00u,0x16u,0u,0x50u }, { 0x01u,0x16u,0u,0x50u },
        { 0x66u,0x01u,0x16u,0u,0x50u }, { 0x02u,0x16u,0u,0x50u },
        { 0x03u,0x16u,0u,0x50u }, { 0x66u,0x03u,0x16u,0u,0x50u }
    };
    static const lib_u8 lengths[] = { 2u,2u,3u,2u,2u,3u,4u,4u,5u,4u,4u,5u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u || form == 3u || form == 6u || form == 9u ?
            1u : (form == 1u || form == 4u || form == 7u || form == 10u ? 2u : 4u);
        const lib_i32 memory = form >= 6u;
        const lib_i32 reg_destination = !memory && form >= 3u;
        const lib_i32 memory_source = memory && form >= 9u;
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 destination = bytes == 1u ? 0x112233ffu :
            (bytes == 2u ? 0x1122ffffu : mask);
        const lib_u32 expected = destination & ~mask;
        const lib_u32 source = 1u;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.ecx = reg_destination ? source : destination;
            state.cpu.data.edx = (reg_destination || memory_source) ?
                destination : source;
            state.cpu.data.eflags = 0u;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &(lib_u32){ memory_source ? source : destination }, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
            if (memory) {
                failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &observed,
                    bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != (memory_source ? source : 0u);
                if (memory_source) failed |= (after.data.edx & mask) != 0u;
            } else if (reg_destination) {
                failed |= after.data.edx != expected || after.data.ecx != source;
            } else {
                failed |= after.data.ecx != expected || after.data.edx != source;
            }
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_add_immediate_forms(void)
{
    static const lib_u8 forms[][9] = {
        { 0x04u,1u }, { 0x05u,1u,0u }, { 0x66u,0x05u,1u,0u,0u,0u },
        { 0x80u,0xc1u,1u }, { 0x81u,0xc1u,1u,0u },
        { 0x66u,0x81u,0xc1u,1u,0u,0u,0u }, { 0x83u,0xc1u,0xffu },
        { 0x66u,0x83u,0xc1u,0xffu }, { 0x80u,0x06u,0u,0x50u,1u },
        { 0x81u,0x06u,0u,0x50u,1u,0u },
        { 0x66u,0x81u,0x06u,0u,0x50u,1u,0u,0u,0u },
        { 0x83u,0x06u,0u,0x50u,0xffu },
        { 0x66u,0x83u,0x06u,0u,0x50u,0xffu }
    };
    static const lib_u8 lengths[] = { 2u,3u,6u,3u,4u,7u,3u,4u,5u,6u,9u,5u,6u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u || form == 3u || form == 8u ? 1u :
            (form == 1u || form == 4u || form == 6u || form == 9u || form == 11u ? 2u : 4u);
        const lib_i32 memory = form >= 8u;
        const lib_i32 signed_immediate = form == 6u || form == 7u || form == 11u || form == 12u;
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 destination = signed_immediate ? 0u : mask;
        const lib_u32 expected = signed_immediate ? mask : 0u;
        const lib_u32 flags = signed_immediate ?
            (X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) :
            (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = destination;
            state.cpu.data.ecx = destination;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &destination, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) != flags;
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != expected;
            else if (form < 3u) failed |= (after.data.eax & mask) != expected;
            else failed |= (after.data.ecx & mask) != expected;
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_add_signed_overflow(void)
{
    static const lib_u8 forms[][6] = {
        { 0x04u,1u }, { 0x05u,1u,0u }, { 0x66u,0x05u,1u,0u,0u,0u }
    };
    static const lib_u8 lengths[] = { 2u,3u,6u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u ? 1u : (form == 1u ? 2u : 4u);
        const lib_u32 initial = bytes == 1u ? 0x1122337fu :
            (bytes == 2u ? 0x11227fffu : 0x7fffffffu);
        const lib_u32 expected = bytes == 1u ? 0x11223380u :
            (bytes == 2u ? 0x11228000u : 0x80000000u);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = initial;
            state.cpu.data.eflags = 0u;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid || after.data.eax != expected ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                        (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF));
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_add_attribute_and_profile(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0x01u,0x16u };
    static const lib_u8 rejected_prefix[] = { 0x66u,0x01u,0xd1u };
    static const lib_u8 accepted_legacy[] = { 0x01u,0xd1u };
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 destination = 0xffffffffu;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.edx = 1u;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &destination,
            sizeof(destination), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code,
                sizeof(address_code), LIB_FALSE, &after, &diagnostic) ||
            diagnostic.first_fault.valid || after.data.edx != 1u ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &destination,
                sizeof(destination), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || destination != 0u;
    }
        if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.ecx = 0x1122ffffu;
        state.cpu.data.edx = 1u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected_prefix,
            sizeof(rejected_prefix), 6u);
    }
        if (failed) return 0;

    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.ecx = 0xaabbffffu;
        state.cpu.data.edx = 1u;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, accepted_legacy, sizeof(accepted_legacy), LIB_FALSE,
            &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.ecx != 0xaabb0000u || after.data.edx != 1u ||
            (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
    }
        return !failed;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_adc_forms(void)
{
    static const lib_u8 forms[][9] = {
        { 0x10u,0xd1u }, { 0x11u,0xd1u }, { 0x66u,0x11u,0xd1u },
        { 0x12u,0xd1u }, { 0x13u,0xd1u }, { 0x66u,0x13u,0xd1u },
        { 0x10u,0x16u,0u,0x50u }, { 0x11u,0x16u,0u,0x50u },
        { 0x66u,0x11u,0x16u,0u,0x50u }, { 0x12u,0x16u,0u,0x50u },
        { 0x13u,0x16u,0u,0x50u }, { 0x66u,0x13u,0x16u,0u,0x50u },
        { 0x14u,0u }, { 0x15u,0u,0u }, { 0x66u,0x15u,0u,0u,0u,0u },
        { 0x80u,0xd1u,0u }, { 0x81u,0xd1u,0u,0u },
        { 0x66u,0x81u,0xd1u,0u,0u,0u,0u }, { 0x83u,0xd1u,0u },
        { 0x66u,0x83u,0xd1u,0u }, { 0x80u,0x16u,0u,0x50u,0u },
        { 0x81u,0x16u,0u,0x50u,0u,0u },
        { 0x66u,0x81u,0x16u,0u,0x50u,0u,0u },
        { 0x83u,0x16u,0u,0x50u,0u }, { 0x66u,0x83u,0x16u,0u,0x50u,0u }
    };
    static const lib_u8 lengths[] = { 2u,2u,3u,2u,2u,3u,4u,4u,5u,4u,4u,5u,
        2u,3u,6u,3u,4u,7u,3u,4u,5u,6u,9u,5u,6u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = (form == 0u || form == 3u || form == 6u ||
            form == 9u || form == 12u || form == 15u || form == 20u) ? 1u :
            ((form == 1u || form == 4u || form == 7u || form == 10u ||
              form == 13u || form == 16u || form == 18u || form == 21u ||
              form == 23u) ? 2u : 4u);
        const lib_i32 memory = (form >= 6u && form < 12u) || form >= 20u;
        const lib_i32 register_destination = (form >= 3u && form < 6u) ||
            (form >= 9u && form < 12u);
        const lib_i32 memory_source = form >= 9u && form < 12u;
        const lib_i32 accumulator = form >= 12u && form < 15u;
        const lib_i32 immediate = form >= 12u;
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        const lib_u32 destination = bytes == 1u ? 0x112233ffu :
            (bytes == 2u ? 0x1122ffffu : mask);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = destination;
            state.cpu.data.ecx = register_destination ? 0u : destination;
            state.cpu.data.edx = (register_destination || memory_source) ?
                destination : 0u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            if (memory) {
                const lib_u32 memory_value = memory_source ? 0u : destination;
                failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                    &memory_value, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            }
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
            if (memory) failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || observed != (memory_source ? 0u : 0u);
            else if (accumulator) failed |= (after.data.eax & mask) != 0u;
            else if (immediate || !register_destination) failed |= (after.data.ecx & mask) != 0u;
            else failed |= (after.data.edx & mask) != 0u;
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_adc_signed_overflow(void)
{
    static const lib_u8 forms[][6] = {
        { 0x14u,0u }, { 0x15u,0u,0u }, { 0x66u,0x15u,0u,0u,0u,0u }
    };
    static const lib_u8 lengths[] = { 2u,3u,6u };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = form == 0u ? 1u : (form == 1u ? 2u : 4u);
        const lib_u32 initial = bytes == 1u ? 0x1122337fu :
            (bytes == 2u ? 0x11227fffu : 0x7fffffffu);
        const lib_u32 expected = bytes == 1u ? 0x11223380u :
            (bytes == 2u ? 0x11228000u : 0x80000000u);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = initial;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid || after.data.eax != expected ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                        (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF));
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_adc_attribute_profile_fault(void)
{
    static const lib_u8 address_code[] = { 0x67u,0x66u,0x11u,0x16u };
    static const lib_u8 rejected[] = { 0x66u,0x11u,0xd1u };
    static const lib_u8 legacy[] = { 0x11u,0xd1u };
    x86_core_soft_test_cpu_inc_dec_machine state;
    x86_core_soft_cpu_registers after;
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u32 value = 0xffffffffu;
    lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

    if (!failed) {
        state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
        state.cpu.data.edx = 0u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value,
            sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code,
                sizeof(address_code), LIB_FALSE, &after, &diagnostic) || diagnostic.first_fault.valid ||
            after.data.edx != 0u || (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF) ||
            x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value,
                sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK || value != 0u;
    }
        if (failed) return 0;
    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);
    if (!failed) {
        state.cpu.data.ecx = 0x1122ffffu;
        state.cpu.data.edx = 0u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected,
            sizeof(rejected), 6u);
    }
        if (failed) return 0;
    failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);
    if (!failed) {
        state.cpu.data.ecx = 0xaabbffffu;
        state.cpu.data.edx = 0u;
        state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, legacy, sizeof(legacy), LIB_FALSE, &after, &diagnostic) ||
            diagnostic.first_fault.valid || after.data.ecx != 0xaabb0000u;
    }
        if (failed) return 0;
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_sbb_forms(void)
{
    static const lib_u8 forms[][9] = {
        { 0x18u, 0xd1u },
        { 0x19u, 0xd1u },
        { 0x66u, 0x19u, 0xd1u },
        { 0x1au, 0xd1u },
        { 0x1bu, 0xd1u },
        { 0x66u, 0x1bu, 0xd1u },
        { 0x18u, 0x16u, 0u, 0x50u },
        { 0x19u, 0x16u, 0u, 0x50u },
        { 0x66u, 0x19u, 0x16u, 0u, 0x50u },
        { 0x1au, 0x16u, 0u, 0x50u },
        { 0x1bu, 0x16u, 0u, 0x50u },
        { 0x66u, 0x1bu, 0x16u, 0u, 0x50u },
        { 0x1cu, 0u },
        { 0x1du, 0u, 0u },
        { 0x66u, 0x1du, 0u, 0u, 0u, 0u },
        { 0x80u, 0xd9u, 0u },
        { 0x81u, 0xd9u, 0u, 0u },
        { 0x66u, 0x81u, 0xd9u, 0u, 0u, 0u, 0u },
        { 0x83u, 0xd9u, 0u },
        { 0x66u, 0x83u, 0xd9u, 0u },
        { 0x80u, 0x1eu, 0u, 0x50u, 0u },
        { 0x81u, 0x1eu, 0u, 0x50u, 0u, 0u },
        { 0x66u, 0x81u, 0x1eu, 0u, 0x50u, 0u, 0u },
        { 0x83u, 0x1eu, 0u, 0x50u, 0u },
        { 0x66u, 0x83u, 0x1eu, 0u, 0x50u, 0u }
    };
    static const lib_u8 lengths[] = {
        2u, 2u, 3u, 2u, 2u, 3u, 4u, 4u, 5u, 4u, 4u, 5u,
        2u, 3u, 6u, 3u, 4u, 7u, 3u, 4u, 5u, 6u, 9u, 5u, 6u
    };
    lib_u8 form;

    for (form = 0u; form != sizeof(lengths); ++form) {
        const lib_u8 bytes = (form == 0u || form == 3u || form == 6u ||
            form == 9u || form == 12u || form == 15u || form == 20u) ? 1u :
            ((form == 1u || form == 4u || form == 7u || form == 10u ||
              form == 13u || form == 16u || form == 18u || form == 21u ||
              form == 23u) ? 2u : 4u);
        const lib_i32 memory = (form >= 6u && form < 12u) || form >= 20u;
        const lib_i32 register_destination = (form >= 3u && form < 6u) ||
            (form >= 9u && form < 12u);
        const lib_i32 memory_source = form >= 9u && form < 12u;
        const lib_i32 accumulator = form >= 12u && form < 15u;
        const lib_i32 immediate = form >= 12u;
        const lib_u32 mask = bytes == 1u ? 0xffu :
            (bytes == 2u ? 0xffffu : 0xffffffffu);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 observed = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);
        if (!failed) {
            state.cpu.data.eax = 0u;
            state.cpu.data.ecx = 0u;
            state.cpu.data.edx = 0u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            if (memory) {
                const lib_u32 value = 0u;
                failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                    &value, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK;
            }
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, forms[form], lengths[form], LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
            if (memory) {
                failed |= x86_core_soft_test_cpu_support_instruction_read(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY,
                    &observed, bytes, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                    observed != (memory_source ? 0u : mask);
            } else if (accumulator) {
                failed |= (after.data.eax & mask) != mask;
            } else if (immediate || !register_destination) {
                failed |= (after.data.ecx & mask) != mask;
            } else {
                failed |= (after.data.edx & mask) != mask;
            }
            if (!memory && !accumulator && !immediate && register_destination) {
                failed |= after.data.ecx != 0u;
            }
            if (!memory && !accumulator && !immediate && !register_destination) {
                failed |= after.data.edx != 0u;
            }
            if (memory && !memory_source) {
                failed |= after.data.edx != 0u;
            }
        }
                if (failed) return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_cpu_inc_dec_test_sbb_boundaries(void)
{
    static const lib_u8 overflow[][6] = {
        { 0x1cu, 0u },
        { 0x1du, 0u, 0u },
        { 0x66u, 0x1du, 0u, 0u, 0u, 0u }
    };
    static const lib_u8 overflow_lengths[] = { 2u, 3u, 6u };
    static const lib_u8 sign_extended_immediate[][4] = {
        { 0x80u, 0xd9u, 0xffu },
        { 0x83u, 0xd9u, 0xffu },
        { 0x66u, 0x83u, 0xd9u, 0xffu }
    };
    static const lib_u8 sign_extended_immediate_lengths[] = { 3u, 3u, 4u };
    static const lib_u8 address_code[] = { 0x67u, 0x66u, 0x19u, 0x16u };
    static const lib_u8 rejected[] = { 0x66u, 0x19u, 0xd1u };
    static const lib_u8 legacy[] = { 0x19u, 0xd1u };
    lib_u8 form;

    for (form = 0u; form != sizeof(overflow_lengths); ++form) {
        const lib_u8 bytes = form == 0u ? 1u : (form == 1u ? 2u : 4u);
        const lib_u32 initial = bytes == 1u ? 0x11223380u :
            (bytes == 2u ? 0x11228000u : 0x80000000u);
        const lib_u32 expected = bytes == 1u ? 0x1122337fu :
            (bytes == 2u ? 0x11227fffu : 0x7fffffffu);
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.eax = initial;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, overflow[form], overflow_lengths[form], LIB_FALSE,
                &after, &diagnostic) || diagnostic.first_fault.valid ||
                after.data.eax != expected || (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF |
                        (bytes == 1u ? 0u : X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF));
        }
                if (failed) return 0;
    }
    for (form = 0u; form != sizeof(sign_extended_immediate_lengths); ++form) {
        const lib_u32 initial = form == 2u ? 0u : 0xaabb0000u;
        const lib_u32 expected = form == 2u ? 1u : 0xaabb0001u;
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.ecx = initial;
            state.cpu.data.edx = 0x55667788u;
            state.cpu.data.eflags = 0u;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, sign_extended_immediate[form],
                sign_extended_immediate_lengths[form], LIB_FALSE, &after, &diagnostic) ||
                diagnostic.first_fault.valid || after.data.ecx != expected ||
                after.data.edx != 0x55667788u ||
                (after.data.eflags & X86_CORE_SOFT_TEST_CPU_ADD_DEFINED_FLAGS) !=
                    (X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF);
        }
                if (failed) return 0;
    }
    {
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_u32 value = 0u;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80386, &state);

        if (!failed) {
            state.cpu.data.esi = X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY;
            state.cpu.data.edx = 0u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            failed |= x86_core_soft_test_cpu_support_instruction_write(&state, X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value,
                sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u) != LIB_STATUS_OK || !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, address_code,
                    sizeof(address_code), LIB_FALSE, &after, &diagnostic) ||
                diagnostic.first_fault.valid || x86_core_soft_test_cpu_support_instruction_read(&state,
                    X86_CORE_SOFT_TEST_CPU_INC_DEC_MEMORY, &value, sizeof(value), X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
                value != 0xffffffffu;
        }
                if (failed) return 0;
    }
    {
        x86_core_soft_test_cpu_inc_dec_machine state;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80286, &state);

        if (!failed) {
            state.cpu.data.ecx = 0x11220000u;
            state.cpu.data.edx = 0u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            failed |= !x86_core_soft_test_cpu_support_instruction_expect_real_fault(&state, rejected,
                sizeof(rejected), 6u);
        }
                if (failed) return 0;
    }
    {
        x86_core_soft_test_cpu_inc_dec_machine state;
        x86_core_soft_cpu_registers after;
        x86_core_base_cpu_diagnostic diagnostic;
        lib_i32 failed = !x86_core_soft_test_cpu_inc_dec_prepare(X86_CORE_BASE_CPU_PROFILE_80186, &state);

        if (!failed) {
            state.cpu.data.ecx = 0xaabb0000u;
            state.cpu.data.edx = 0u;
            state.cpu.data.eflags = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
            failed |= !x86_core_soft_test_cpu_support_instruction_inc_dec_run(&state, legacy, sizeof(legacy), LIB_FALSE, &after,
                &diagnostic) || diagnostic.first_fault.valid ||
                after.data.ecx != 0xaabbffffu || after.data.edx != 0u;
        }
                if (failed) return 0;
    }
    return 1;
}
int main(void)
{
    if (!x86_core_soft_test_cpu_inc_dec_test_test_rm_reg_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_test_rm_reg_attribute_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_add_rm_reg_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_add_immediate_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_add_signed_overflow() ||
        !x86_core_soft_test_cpu_inc_dec_test_add_attribute_and_profile() ||
        !x86_core_soft_test_cpu_inc_dec_test_adc_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_adc_signed_overflow() ||
        !x86_core_soft_test_cpu_inc_dec_test_adc_attribute_profile_fault() ||
        !x86_core_soft_test_cpu_inc_dec_test_sbb_forms() ||
        !x86_core_soft_test_cpu_inc_dec_test_sbb_boundaries()) {
        lib_c_fprintf(lib_c_stderr, "%s", "CPU-TEST-ADD-ADC-SBB:FAIL\n");
        return 1;
    }
    lib_c_printf("%s\n", "TEST-RM-REG:OK");
    lib_c_printf("%s\n", "ADD:OK");
    lib_c_printf("%s\n", "ADC:OK");
    lib_c_printf("%s\n", "SBB:OK");
    lib_c_printf("%s\n", "CPU-TEST-ADD-ADC-SBB:OK");
    return 0;
}
