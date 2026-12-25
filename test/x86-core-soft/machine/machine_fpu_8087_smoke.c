#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/fpu/fpu_interface.h"
#include "x86-core-soft/machine/machine.h"

#define X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ONE 0x00000100u
#define X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ZERO 0x00000104u
#define X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_RESULT 0x00000108u
#define X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_CONTROL 0x00000110u

typedef struct x86_core_soft_test_machine_fpu_test_machine {
    x86_core_base_machine_context *machine;
    lib_status reset_status;
} x86_core_soft_test_machine_fpu_test_machine;

static lib_status x86_core_soft_test_machine_fpu_test_set_entry(x86_core_base_machine_context *machine)
{

    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP)
    };
    return x86_core_base_machine_debug_patch_registers(machine, &entry);
}

static lib_i32 x86_core_soft_test_machine_fpu_test_prepare(x86_core_soft_test_machine_fpu_test_machine *state,
    x86_core_base_cpu_profile cpu_profile, x86_core_base_fpu_profile fpu_profile)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = cpu_profile,
        .fpu_profile = fpu_profile
    };

    lib_memory_set(state, 0, sizeof(*state));
    if (x86_core_base_machine_neutral_create(&config, &state->machine) != LIB_STATUS_OK) return 0;
    if (x86_core_base_machine_freeze_execution_providers(state->machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(state->machine) != LIB_STATUS_OK ||
        (state->reset_status = x86_core_soft_test_machine_fpu_test_set_entry(state->machine)) != LIB_STATUS_OK) {
        lib_c_printf("FPU prepare profile=%u reset=%u\n", cpu_profile, state->reset_status);
        x86_core_base_machine_destroy(state->machine);
        state->machine = LIB_NULL;
        return 0;
    }
    return 1;
}

static lib_i32 x86_core_soft_test_machine_fpu_test_write(x86_core_soft_test_machine_fpu_test_machine *state, lib_u32 physical,
    const void *data, lib_size size)
{
    return x86_core_base_machine_memory_write(state->machine, physical, data, size) ==
        LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_fpu_test_run(x86_core_soft_test_machine_fpu_test_machine *state, lib_u64 instructions,
    lib_status expected_status, x86_core_base_cpu_diagnostic *out_diagnostic)
{
    x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result = {0};

    if (x86_core_base_machine_run(state->machine, budget, &result) != expected_status) {
        lib_c_printf("FPU run reason=%u detail=%u pc=%x\n", result.reason,
            result.detail, result.linear_pc);
        return 0;
    }
    return out_diagnostic == LIB_NULL || x86_core_base_machine_get_cpu_diagnostic(
        state->machine, out_diagnostic) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_arithmetic_and_fninit(void)
{
    static const lib_u8 program[] = {
        0xd9u, 0x06u, 0x00u, 0x01u, /* FLD dword [0100] */
        0xd9u, 0x06u, 0x04u, 0x01u, /* FLD dword [0104] */
        0xd8u, 0xc1u,             /* FADD ST(0), ST(1) */
        0xd9u, 0x1eu, 0x08u, 0x01u, /* FSTP dword [0108] */
        0x9bu, 0xf4u
    };
    const lib_u32 first = 0x3fc00000u;  /* 1.5 */
    const lib_u32 second = 0x40100000u; /* 2.25 */
    const lib_u32 expected = 0x40700000u; /* 3.75 */
    x86_core_soft_test_machine_fpu_test_machine state;
    x86_core_base_fpu_state fpu_state;
    lib_u32 observed = 0u;
    lib_i32 failed = !x86_core_soft_test_machine_fpu_test_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_FPU_PROFILE_8087);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0u, program, sizeof(program));
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ONE, &first, sizeof(first));
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ZERO, &second, sizeof(second));
        failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 6u, LIB_STATUS_OK, LIB_NULL);
        failed |= x86_core_base_machine_memory_read(state.machine, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_RESULT,
            &observed, sizeof(observed)) != LIB_STATUS_OK || observed != expected;
        failed |= x86_core_base_machine_get_fpu_state(state.machine, &fpu_state) !=
            LIB_STATUS_OK || fpu_state.control_word != 0x037fu ||
            (fpu_state.status_word & 0x00ffu) != 0u ||
            fpu_state.pending_unmasked_exception ||
            fpu_state.tags[fpu_state.top] != X86_CORE_BASE_FPU_TAG_VALID;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_stack_fault_and_reset(void)
{
    static const lib_u8 fld[] = { 0xd9u, 0x06u, 0x00u, 0x01u };
    static const lib_u8 fninit[] = { 0xdbu, 0xe3u };
    const lib_u32 one = 0x3f800000u;
    x86_core_soft_test_machine_fpu_test_machine state;
    x86_core_base_fpu_state fpu_state;
    lib_i32 failed = !x86_core_soft_test_machine_fpu_test_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_FPU_PROFILE_8087);

    if (!failed) {
        for (lib_u8 index = 0u; index < 9u; ++index) {
            failed |= !x86_core_soft_test_machine_fpu_test_write(&state, (lib_u32)index * 4u, fld, sizeof(fld));
        }
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ONE, &one, sizeof(one));
        failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 9u, LIB_STATUS_OK, LIB_NULL);
        failed |= x86_core_base_machine_get_fpu_state(state.machine, &fpu_state) !=
            LIB_STATUS_OK || (fpu_state.status_word & 0x0041u) != 0x0041u;
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 36u, fninit, sizeof(fninit));
        failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 1u, LIB_STATUS_OK, LIB_NULL);
        failed |= x86_core_base_machine_get_fpu_state(state.machine, &fpu_state) !=
            LIB_STATUS_OK || fpu_state.status_word != 0u ||
            fpu_state.control_word != 0x037fu ||
            fpu_state.tags[0] != X86_CORE_BASE_FPU_TAG_EMPTY;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_unmasked_fwait(void)
{
    static const lib_u8 program[] = {
        0xd9u, 0x2eu, 0x10u, 0x01u, /* FLDCW word [0110] */
        0xd9u, 0x06u, 0x04u, 0x01u, /* FLD dword [0104] */
        0xd9u, 0x06u, 0x00u, 0x01u, /* FLD dword [0100] */
        0xd8u, 0xf1u,             /* FDIV ST(0), ST(1) */
        0x9bu
    };
    const lib_u32 one = 0x3f800000u;
    const lib_u32 zero = 0u;
    const lib_u16 unmask_zero_divide = 0x037bu;
    static const lib_u8 handler[] = { 0xf4u };
    const lib_u16 handler_offset = 0x0200u;
    const lib_u16 handler_segment = 0u;
    lib_u16 frame[3] = { 0u, 0u, 0u };
    x86_core_soft_test_machine_fpu_test_machine state;
    x86_core_base_cpu_diagnostic diagnostic;
    x86_core_base_cpu_debug_cpu_snapshot cpu;
    x86_core_base_fpu_state fpu_state;
    lib_i32 failed = !x86_core_soft_test_machine_fpu_test_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8086,
        X86_CORE_BASE_FPU_PROFILE_8087);

    if (!failed) {
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0u, program, sizeof(program));
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ONE, &one, sizeof(one));
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ZERO, &zero, sizeof(zero));
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_CONTROL, &unmask_zero_divide,
            sizeof(unmask_zero_divide));
        failed |= x86_core_base_machine_debug_write_register(state.machine,
            X86_CORE_BASE_CPU_DEBUG_ESP, 0x00008000u) != LIB_STATUS_OK;
        failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0x0040u, &handler_offset,
            sizeof(handler_offset)) || !x86_core_soft_test_machine_fpu_test_write(&state, 0x0042u,
            &handler_segment, sizeof(handler_segment)) || !x86_core_soft_test_machine_fpu_test_write(
            &state, handler_offset, handler, sizeof(handler));
        failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 5u, LIB_STATUS_OK, &diagnostic);
        if (!failed) failed |= diagnostic.first_fault.valid ||
            !diagnostic.last_delivered_exception.valid || !(((diagnostic.last_delivered_exception.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_MF)) != 0u) ||
            x86_core_base_machine_debug_capture_cpu_snapshot(state.machine,
                X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, &cpu) != LIB_STATUS_OK ||
            cpu.eip != handler_offset || cpu.esp != 0x00007ffau ||
            x86_core_base_machine_debug_read_linear(state.machine, 0x00007ffau,
                frame, sizeof(frame)) != LIB_STATUS_OK ||
            frame[0] != 14u || frame[1] != 0u;
        failed |= x86_core_base_machine_get_fpu_state(state.machine, &fpu_state) !=
            LIB_STATUS_OK || (fpu_state.status_word & 0x0084u) != 0x0084u ||
            !fpu_state.pending_unmasked_exception;
    }
    x86_core_base_machine_destroy(state.machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_profile_gates(void)
{
    static const lib_u8 fninit[] = { 0xdbu, 0xe3u };
    static const lib_u8 unsupported_m32[] = { 0xd9u, 0x06u, 0x00u, 0x01u };
    const lib_u32 nan = 0x7fc00000u;
    const x86_core_base_cpu_profile profiles[] = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_CPU_PROFILE_80186,
        X86_CORE_BASE_CPU_PROFILE_80286, X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_soft_fpu_operation_metadata metadata;
    lib_i32 failed = 0;

    metadata = x86_core_soft_fpu_operation_metadata_get(0xd9u, 0x06u);
    failed |= !metadata.valid ||
        metadata.minimum_fpu != X86_CORE_BASE_FPU_PROFILE_8087 ||
        metadata.operation != X86_CORE_SOFT_FPU_OPERATION_FLD_M32;
    for (lib_u8 index = 0u; index < 2u; ++index) {
        x86_core_soft_test_machine_fpu_test_machine state;
        failed |= !x86_core_soft_test_machine_fpu_test_prepare(&state, profiles[index],
            X86_CORE_BASE_FPU_PROFILE_8087);
        if (state.machine != LIB_NULL) {
            failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0u, fninit, sizeof(fninit));
            failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 1u, LIB_STATUS_OK, LIB_NULL);
        }
        x86_core_base_machine_destroy(state.machine);
    }
    {
        x86_core_soft_test_machine_fpu_test_machine state;
        failed |= !x86_core_soft_test_machine_fpu_test_prepare(&state, X86_CORE_BASE_CPU_PROFILE_80386,
            X86_CORE_BASE_FPU_PROFILE_80287);
        if (state.machine != LIB_NULL) {
            failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0u, fninit, sizeof(fninit));
            failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 1u, LIB_STATUS_OK, LIB_NULL) ||
                x86_core_soft_fpu_ticks_until_completion(state.machine->fpu,
                    &(lib_u64){0}) != LIB_STATUS_OK;
        }
        x86_core_base_machine_destroy(state.machine);
    }
    {
        x86_core_soft_test_machine_fpu_test_machine state;
        failed |= !x86_core_soft_test_machine_fpu_test_prepare(&state, X86_CORE_BASE_CPU_PROFILE_8086,
            X86_CORE_BASE_FPU_PROFILE_8087);
        if (state.machine != LIB_NULL) {
            failed |= !x86_core_soft_test_machine_fpu_test_write(&state, 0u, unsupported_m32,
                sizeof(unsupported_m32));
            failed |= !x86_core_soft_test_machine_fpu_test_write(&state, X86_CORE_SOFT_TEST_MACHINE_FPU_TEST_ONE, &nan, sizeof(nan));
            failed |= !x86_core_soft_test_machine_fpu_test_run(&state, 1u, LIB_STATUS_OK, LIB_NULL) ||
                x86_core_soft_fpu_ticks_until_completion(state.machine->fpu,
                    &(lib_u64){0}) != LIB_STATUS_OK;
        }
        x86_core_base_machine_destroy(state.machine);
    }
    return failed;
}

lib_i32 main(void)
{
    const lib_i32 arithmetic = x86_core_soft_test_machine_arithmetic_and_fninit();
    const lib_i32 stack = x86_core_soft_test_machine_stack_fault_and_reset();
    const lib_i32 wait = x86_core_soft_test_machine_unmasked_fwait();
    const lib_i32 profiles = x86_core_soft_test_machine_profile_gates();

    if (arithmetic || stack || wait || profiles) {
        lib_c_printf("FPU-8087 arithmetic=%d stack=%d wait=%d profiles=%d\n",
            arithmetic, stack, wait, profiles);
        return 1;
    }
    lib_c_printf("FPU-8087:OK\n");
    return 0;
}
