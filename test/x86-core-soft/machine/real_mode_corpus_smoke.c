#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "x86-core-base/machine/port_interface.h"
#include "support/memory_alias_fixture.h"

/* REAL_UD_DELIVERY_CONTRACT: the corpus installs and observes vector 6. */

#define X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_PHYSICAL 0x000ffff0u
#define X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_WINDOW 16u

typedef struct x86_core_soft_test_machine_corpus_port_event {
    lib_i32 write;
    lib_u16 port;
    lib_u32 value;
} x86_core_soft_test_machine_corpus_port_event;

typedef struct x86_core_soft_test_machine_corpus_port_state {
    x86_core_soft_test_machine_corpus_port_event events[4];
    lib_size event_count;
} x86_core_soft_test_machine_corpus_port_state;

static lib_i32 x86_core_soft_test_machine_corpus_prepare_machine(x86_core_base_machine_context **out_machine,
    const x86_core_base_machine_port_provider *port_provider, void *port_owner)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine,
            X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_PHYSICAL,
            X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_WINDOW) != LIB_STATUS_OK ||
        (port_provider != LIB_NULL && x86_core_base_machine_install_port_provider(
            machine, 0x00e0u, 0x00e1u, port_provider, port_owner) !=
            LIB_STATUS_OK) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    *out_machine = machine;
    return 0;
}

static lib_i32 x86_core_soft_test_machine_corpus_run_to_ud(x86_core_base_machine_context *machine, const lib_u8 *program,
    lib_size program_bytes, x86_core_base_cpu_fault_snapshot *out_fault)
{
    static const lib_u8 reset_jump[] = { 0xeau, 0x00u, 0x00u, 0x00u, 0x00u };
    const x86_core_base_machine_run_budget budget = { 128u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_base_cpu_diagnostic diagnostic;
    if (machine == LIB_NULL || program == LIB_NULL || out_fault == LIB_NULL ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_LINEAR, reset_jump,
        sizeof(reset_jump)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(
        machine, 0u, program, program_bytes) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_INTERNAL_ERROR ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT ||
        x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) != LIB_STATUS_OK ||
        !diagnostic.first_fault.valid || diagnostic.last_delivered_exception.valid ||
        !(((diagnostic.first_fault.exception_mask) & (X86_CORE_BASE_VCPUINS_EXCEPT_UD)) != 0u) ||
        diagnostic.first_fault.point.bytes[0] != 0x66u) return 1;
    *out_fault = diagnostic.first_fault;
    return 0;
}

static lib_i32 x86_core_soft_test_machine_corpus_run_to_halt(x86_core_base_machine_context *machine, const lib_u8 *program,
    lib_size program_bytes)
{
    static const lib_u8 reset_jump[] = { 0xeau, 0x00u, 0x00u, 0x00u, 0x00u };
    const x86_core_base_machine_run_budget budget = { 128u, 0u };
    x86_core_base_machine_run_result result;

    return machine == LIB_NULL || program == LIB_NULL ||
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_CORPUS_RESET_LINEAR, reset_jump,
            sizeof(reset_jump)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0u, program, program_bytes) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
}

static lib_i32 x86_core_soft_test_machine_corpus_test_segment_override(void)
{
    static const lib_u8 program[] = { 0x2eu, 0xa0u, 0x00u, 0x01u, 0x66u };
    static const lib_u8 source = 0xa5u;
    x86_core_base_cpu_fault_snapshot fault;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_corpus_prepare_machine(&machine, LIB_NULL, LIB_NULL);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0x0100u, &source,
            sizeof(source)) != LIB_STATUS_OK ||
            x86_core_soft_test_machine_corpus_run_to_ud(machine, program, sizeof(program), &fault) ||
            (fault.eax & 0xffu) != source;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_corpus_test_rep_direction(void)
{
    static const lib_u8 program[] = {
        0xb8u, 0x00u, 0x00u,
        0x8eu, 0xd8u,
        0x8eu, 0xc0u,
        0xbeu, 0x00u, 0x01u,
        0xbfu, 0x00u, 0x02u,
        0xb9u, 0x03u, 0x00u,
        0xfcu,
        0xf3u, 0xa4u,
        0xfdu,
        0xb0u, 0x7eu,
        0xaau,
        0xb0u, 0x7du,
        0xaau,
        0xf4u
    };
    static const lib_u8 source[] = { 0x11u, 0x22u, 0x33u };
    lib_u8 source_before[3] = { 0u, 0u, 0u };
    lib_u8 source_after[3] = { 0u, 0u, 0u };
    lib_u8 copied[3] = { 0u, 0u, 0u };
    lib_u8 stored = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_corpus_prepare_machine(&machine, LIB_NULL, LIB_NULL);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0x0100u, source,
            sizeof(source)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(machine, 0x0100u, source_before,
            sizeof(source_before)) != LIB_STATUS_OK ||
            source_before[0] != source[0] || source_before[1] != source[1] ||
            source_before[2] != source[2] ||
            x86_core_soft_test_machine_corpus_run_to_halt(machine, program, sizeof(program)) ||
            x86_core_base_machine_memory_read(machine, 0x0200u, copied,
            sizeof(copied)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(machine, 0x0100u, source_after,
            sizeof(source_after)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(machine, 0x0203u, &stored,
            sizeof(stored)) != LIB_STATUS_OK ||
            copied[0] != source[0] || copied[1] != source[1] ||
            copied[2] != 0x7du || stored != 0x7eu ||
            source_after[0] != source[0] || source_after[1] != source[1] ||
            source_after[2] != source[2];
        if (failed) {
            lib_c_fprintf(lib_c_stderr,
                "8086-CORPUS:REP copied=%02x%02x%02x stored=%02x\n",
                copied[0], copied[1], copied[2], stored);
            lib_c_fprintf(lib_c_stderr,
                "8086-CORPUS:REP source=%02x%02x%02x\n",
                source_after[0], source_after[1], source_after[2]);
        }
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_corpus_test_int_iret(void)
{
    static const lib_u8 program[] = {
        0xbcu, 0x00u, 0x10u,
        0xf9u,
        0xcdu, 0x60u,
        0x66u
    };
    static const lib_u8 ivt_entry[] = { 0x00u, 0x02u, 0x00u, 0x00u };
    static const lib_u8 handler[] = { 0xb8u, 0x34u, 0x12u, 0xcfu };
    x86_core_base_cpu_fault_snapshot fault;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_corpus_prepare_machine(&machine, LIB_NULL, LIB_NULL);

    if (!failed) {
        failed |= x86_core_base_machine_memory_write(machine, 0x0180u, ivt_entry,
            sizeof(ivt_entry)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0x0200u, handler,
            sizeof(handler)) != LIB_STATUS_OK ||
            x86_core_soft_test_machine_corpus_run_to_ud(machine, program, sizeof(program), &fault) ||
            (fault.eax & 0xffffu) != 0x1234u ||
            (fault.esp & 0xffffu) != 0x1000u ||
            !(((fault.eflags) & (X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF)) != 0u);
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_corpus_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_corpus_port_state *state = (x86_core_soft_test_machine_corpus_port_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || state->event_count >=
            sizeof(state->events) / sizeof(state->events[0])) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    state->events[state->event_count].write = 0;
    state->events[state->event_count].port = port;
    state->events[state->event_count].value = port == 0x00e0u ? 0x11u : 0x22u;
    *out_value = state->events[state->event_count].value;
    ++state->event_count;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_corpus_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_corpus_port_state *state = (x86_core_soft_test_machine_corpus_port_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || state->event_count >=
            sizeof(state->events) / sizeof(state->events[0])) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    state->events[state->event_count].write = 1;
    state->events[state->event_count].port = port;
    state->events[state->event_count].value = value;
    ++state->event_count;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_corpus_test_port_transactions(void)
{
    static const lib_u8 program[] = {
        0xb0u, 0x5au,
        0xe6u, 0xe0u,
        0xbau, 0xe1u, 0x00u,
        0xeeu,
        0xe4u, 0xe0u,
        0xecu,
        0x66u
    };
    static const x86_core_base_machine_port_provider provider = {
        x86_core_soft_test_machine_corpus_port_read,
        x86_core_soft_test_machine_corpus_port_write
    };
    x86_core_soft_test_machine_corpus_port_state port_state = { { { 0, 0u, 0u } }, 0u };
    x86_core_base_cpu_fault_snapshot fault;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_soft_test_machine_corpus_prepare_machine(&machine, &provider, &port_state);

    if (!failed) {
        failed |= x86_core_soft_test_machine_corpus_run_to_ud(machine, program, sizeof(program), &fault) ||
            port_state.event_count !=
            sizeof(port_state.events) / sizeof(port_state.events[0]) ||
            !port_state.events[0].write || port_state.events[0].port != 0x00e0u ||
            port_state.events[0].value != 0x5au ||
            !port_state.events[1].write || port_state.events[1].port != 0x00e1u ||
            port_state.events[1].value != 0x5au ||
            port_state.events[2].write || port_state.events[2].port != 0x00e0u ||
            port_state.events[2].value != 0x11u ||
            port_state.events[3].write || port_state.events[3].port != 0x00e1u ||
            port_state.events[3].value != 0x22u ||
            (fault.eax & 0xffu) != 0x22u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    if (x86_core_soft_test_machine_corpus_test_segment_override()) {
        lib_c_fprintf(lib_c_stderr, "8086-CORPUS:FAIL case=segment-override\n");
        failed = 1;
    }
    if (x86_core_soft_test_machine_corpus_test_rep_direction()) {
        lib_c_fprintf(lib_c_stderr, "8086-CORPUS:FAIL case=rep-direction\n");
        failed = 1;
    }
    if (x86_core_soft_test_machine_corpus_test_int_iret()) {
        lib_c_fprintf(lib_c_stderr, "8086-CORPUS:FAIL case=int-iret\n");
        failed = 1;
    }
    if (x86_core_soft_test_machine_corpus_test_port_transactions()) {
        lib_c_fprintf(lib_c_stderr, "8086-CORPUS:FAIL case=port-transactions\n");
        failed = 1;
    }
    if (failed) {
        lib_c_fprintf(lib_c_stderr, "8086-CORPUS:FAIL\n");
        return 1;
    }
    lib_c_printf("8086-CORPUS:OK\n");
    return 0;
}
