#include "debug_fixture.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-soft/cpu/cpu_interface.h"
#include "support/exception_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_TIMING_80286_RESET_LINEAR 0x00fffff0u
#define X86_CORE_SOFT_TEST_MACHINE_TIMING_80286_RESET_PHYSICAL 0x000ffff0u

typedef struct x86_core_soft_test_machine_timing_80286_state {
    lib_u32 reads;
    lib_u32 writes;
    lib_u64 advanced_ticks;
} x86_core_soft_test_machine_timing_80286_state;

static lib_status x86_core_soft_test_machine_timing_80286_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_timing_80286_state *state = (x86_core_soft_test_machine_timing_80286_state *)owner;

    if (state == LIB_NULL || out_value == LIB_NULL || port != 0x00e0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++state->reads;
    *out_value = 0x5au;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_timing_80286_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_timing_80286_state *state = (x86_core_soft_test_machine_timing_80286_state *)owner;

    (void)access_bytes;
    if (state == LIB_NULL || port != 0x00e0u || value > 0xffffu)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++state->writes;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_port_provider x86_core_soft_test_machine_timing_80286_ports = {
    x86_core_soft_test_machine_timing_80286_read, x86_core_soft_test_machine_timing_80286_write
};

static void x86_core_soft_test_machine_timing_80286_reset(void *opaque)
{
    x86_core_soft_test_machine_timing_80286_state *state = (x86_core_soft_test_machine_timing_80286_state *)opaque;
    if (state != LIB_NULL) state->advanced_ticks = 0u;
}

static void x86_core_soft_test_machine_timing_80286_advance(void *opaque, lib_u64 ticks)
{
    x86_core_soft_test_machine_timing_80286_state *state = (x86_core_soft_test_machine_timing_80286_state *)opaque;
    if (state != LIB_NULL) state->advanced_ticks += ticks;
}

static const x86_core_base_machine_execution_provider x86_core_soft_test_machine_timing_80286_execution = {
    x86_core_soft_test_machine_timing_80286_reset, x86_core_soft_test_machine_timing_80286_advance
};

static lib_i32 x86_core_soft_test_machine_timing_80286_capture(x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_cpu_snapshot *snapshot)
{
    return x86_core_base_machine_debug_capture_cpu_snapshot(machine,
        X86_CORE_BASE_CPU_SNAPSHOT_CURRENT, snapshot) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_entry(x86_core_base_machine_context *machine, lib_u32 eip)
{
    const x86_core_base_cpu_debug_register_patch patch = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_DS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_ES) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_SS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_EIP] = eip}
    };
    return x86_core_base_machine_debug_patch_registers(machine, &patch) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_resume(x86_core_base_machine_context *machine, lib_u32 eip)
{
    return x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP,
        eip) == LIB_STATUS_OK;
}

/* Architectural setup consumes the same timeline; the measured row starts later. */
static lib_i32 x86_core_soft_test_machine_timing_80286_setup_instruction(x86_core_base_machine_context *machine,
    const lib_u8 *code, lib_size bytes, lib_u64 instructions)
{
    x86_core_base_cpu_debug_cpu_snapshot before;
    lib_u8 saved[8];
    x86_core_base_machine_run_result result;
    lib_u32 address;

    if (bytes > sizeof(saved) || !x86_core_soft_test_machine_timing_80286_capture(machine, &before))
        return 0;
    address = before.cs.base + before.eip;
    return x86_core_base_machine_memory_read(machine, address, saved, bytes) ==
        LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, address, code,
            bytes) == LIB_STATUS_OK && x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){instructions,0u}, &result) ==
            LIB_STATUS_OK && result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        result.executed == instructions && x86_core_base_machine_memory_write(machine,
            address, saved, bytes) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EIP,
            before.eip) == LIB_STATUS_OK &&
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            before.eax) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_load_table(x86_core_base_machine_context *machine, lib_bool idt)
{
    const lib_u8 pointer[] = {0x57u,0x13u,0u,0x34u,0x12u,0u};
    const lib_u8 code[] = {0x0fu,0x01u,idt ? 0x1eu : 0x16u,0u,0x17u};
    return x86_core_base_machine_memory_write(machine, 0x1700u, pointer,
        sizeof(pointer)) == LIB_STATUS_OK &&
        x86_core_soft_test_machine_timing_80286_setup_instruction(machine, code, sizeof(code), 1u);
}

static lib_i32 x86_core_soft_test_machine_timing_80286_load_system_selector(x86_core_base_machine_context *machine, lib_bool task)
{
    x86_core_base_cpu_debug_cpu_snapshot before;
    const lib_u16 selector = task ? 8u : 0x10u;
    const lib_u8 descriptor[] = {task ? 0x2bu : 0x0fu,0u,0u,
        task ? 0x60u : 0x50u,0u,task ? 0x81u : 0x82u,0u,0u};
    const lib_u8 code[] = {0xb8u,(lib_u8)selector,0u,0x0fu,0u,
        task ? 0xd8u : 0xd0u};
    lib_u8 saved[8];
    lib_u32 address;

    if (!x86_core_soft_test_machine_timing_80286_capture(machine, &before)) return 0;
    address = before.gdtr.base + selector;
    return x86_core_base_machine_memory_read(machine, address, saved, sizeof(saved)) ==
        LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, address, descriptor,
            sizeof(descriptor)) == LIB_STATUS_OK &&
        x86_core_soft_test_machine_timing_80286_setup_instruction(machine, code, sizeof(code), 2u) &&
        x86_core_base_machine_memory_write(machine, address, saved, sizeof(saved)) ==
            LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_prepare(x86_core_base_machine_context **out_machine,
    x86_core_soft_test_machine_timing_80286_state *state)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80286,
        .ticks_per_instruction = 29u,
        .instruction_timing = { 29u, 7u, 31u, 37u, 41u, 43u }
    };
    const x86_core_base_machine_memory_alias_config alias = {
        X86_CORE_SOFT_TEST_MACHINE_TIMING_80286_RESET_LINEAR, X86_CORE_SOFT_TEST_MACHINE_TIMING_80286_RESET_PHYSICAL, 16u
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || state == LIB_NULL ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        machine == LIB_NULL || x86_core_base_machine_install_memory_aliases(machine, &alias, 1u, LIB_FALSE) !=
            LIB_STATUS_OK || x86_core_base_machine_install_port_provider(machine,
            0x00e0u, 0x00e0u, &x86_core_soft_test_machine_timing_80286_ports, state) != LIB_STATUS_OK ||
        x86_core_soft_test_machine_support_exception_block_vector(machine, 6u, state) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(machine, &x86_core_soft_test_machine_timing_80286_execution, state) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 0;
    }
    *out_machine = machine;
    return 1;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_load(x86_core_base_machine_context *machine,
    const lib_u8 *program, lib_size bytes)
{
    return x86_core_base_machine_reset(machine) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_TIMING_80286_RESET_LINEAR,
            program, bytes) == LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_run(x86_core_base_machine_context *machine, x86_core_soft_test_machine_timing_80286_state *state,
    lib_u64 instructions, lib_u64 ticks)
{
    const x86_core_base_machine_run_budget budget = { instructions, 0u };
    x86_core_base_machine_run_result result = {0};
    const lib_u64 elapsed = machine->elapsed_ticks;
    const lib_u64 advanced = state->advanced_ticks;

    const lib_status status = x86_core_base_machine_run(machine, budget, &result);
    const lib_bool passed = status == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        result.executed == instructions && result.ticks == ticks &&
        result.elapsed_ticks == elapsed + ticks && state->advanced_ticks == advanced + ticks;
    if (!passed) lib_c_fprintf(lib_c_stderr,
        "286 row: status=%u reason=%u instructions=%llu/%llu ticks=%llu/%llu elapsed=%llu/%llu observer=%llu/%llu\n",
        (unsigned)status, (unsigned)result.reason,
        (unsigned long long)result.executed, (unsigned long long)instructions,
        (unsigned long long)result.ticks, (unsigned long long)ticks,
        (unsigned long long)result.elapsed_ticks, (unsigned long long)(elapsed + ticks),
        (unsigned long long)state->advanced_ticks, (unsigned long long)(advanced + ticks));
    return passed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_case(const lib_u8 *program, lib_size bytes,
    lib_u64 ticks)
{
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_load(machine, program, bytes) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, ticks);

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_xlat(void)
{
    static const lib_u8 program[] = { 0xd7u };
    static const lib_u8 value[] = { 0x5au };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_load(machine, program, sizeof(program)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 1u)) ||
        x86_core_base_machine_memory_write(machine, 0x1001u, value, sizeof(value)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffu, value[0]) ||
        x86_core_soft_cpu_capture_timing(machine->executor_cpu_execution).
            source_timing_unallocated;

    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_lahf_sahf(void)
{
    static const lib_u8 lahf[] = { 0x9fu };
    static const lib_u8 sahf[] = { 0x9eu };
    const lib_u32 transferred = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF;
    const lib_u32 preserved = X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF |
        X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, lahf, sizeof(lahf)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x11223344u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, transferred)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x1122d744u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, transferred);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sahf, sizeof(sahf)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x1122d744u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, preserved)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x1122d744u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, (preserved | transferred));
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_sreg_store(void)
{
    static const lib_u8 store_ds_ax[] = { 0x8cu, 0xd8u };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, store_ds_ax,
        sizeof(store_ds_ax)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_DS, 0xffffffffu, 0x1357u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb1357u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_sreg_load(void)
{
    static const lib_u8 load_es_ax[] = { 0x8eu, 0xc0u };
    static const lib_u8 load_ss_ax[] = { 0x8eu, 0xd0u };
    static const lib_u8 load_ds_ax[] = { 0x8eu, 0xd8u };
    static const lib_u8 load_ds_even[] = { 0x8eu, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 load_ds_odd[] = { 0x8eu, 0x1eu, 0x01u, 0x10u };
    static const lib_u8 load_ds_indexed[] = { 0x8eu, 0x5au, 0x01u };
    const lib_u16 selector = 0x1357u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_es_ax,
        sizeof(load_es_ax)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb1357u)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != selector ||
        snapshot.es.base != 0x13570u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_ss_ax,
        sizeof(load_ss_ax)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb1357u)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ss.selector != selector ||
        snapshot.ss.base != 0x13570u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_ds_ax,
        sizeof(load_ds_ax)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb1357u)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != selector ||
        snapshot.ds.base != 0x13570u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_ds_even,
        sizeof(load_ds_even)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        &selector, sizeof(selector)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != selector);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_ds_odd,
        sizeof(load_ds_odd)) || x86_core_base_machine_memory_write(machine, 0x1001u,
        &selector, sizeof(selector)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != selector);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, load_ds_indexed,
        sizeof(load_ds_indexed)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x1001u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 8u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != selector);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_boot_protected(x86_core_base_machine_context *machine,
    x86_core_soft_test_machine_timing_80286_state *state)
{
    static const lib_u8 gdt_pointer[] = { 0x17u, 0u, 0u, 0x03u, 0u, 0u };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0
    };
    static const lib_u8 boot[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u, 0xb8u,0x01u,0u,
        0x0fu,0x01u,0xf0u, 0xb8u,0x10u,0u, 0x8eu,0xd0u,
        0x8eu,0xd8u, 0xeau,0u,0u,0x08u,0u
    };
    static const lib_u8 halt[] = { 0xf4u };
    x86_core_base_machine_run_result result;

    (void)state;
    return x86_core_base_machine_reset(machine) == LIB_STATUS_OK && x86_core_soft_test_machine_timing_80286_entry(machine, 0x0200u) &&
        x86_core_base_machine_memory_write(machine, 0x100u, gdt_pointer,
            sizeof(gdt_pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x300u, gdt, sizeof(gdt)) ==
            LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, 0x0200u, boot,
            sizeof(boot)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x2000u, halt, sizeof(halt)) ==
            LIB_STATUS_OK && x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){7u, 0u}, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 7u ;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_boot_protected_system(x86_core_base_machine_context *machine,
    x86_core_soft_test_machine_timing_80286_state *state)
{
    static const lib_u8 gdt_pointer[] = { 0x37u, 0u, 0u, 0x03u, 0u, 0u };
    static const lib_u8 gdt[] = {
        0,0,0,0,0,0,0,0, 0xffu,0xffu,0,0x20u,0,0x9au,0,0,
        0xffu,0xffu,0,0x30u,0,0x92u,0,0,
        0xffu,0xffu,0,0x30u,0,0x12u,0,0,
        0xffu,0xffu,0,0x30u,0,0x98u,0,0,
        0x0fu,0,0,0x50u,0,0x82u,0,0,
        0xffu,0xffu,0,0,0,0x89u,0,0
    };
    static const lib_u8 boot[] = {
        0x0fu,0x01u,0x16u,0x00u,0x01u, 0xb8u,0x01u,0u,
        0x0fu,0x01u,0xf0u, 0xb8u,0x10u,0u, 0x8eu,0xd0u,
        0x8eu,0xd8u, 0xeau,0u,0u,0x08u,0u
    };
    static const lib_u8 halt[] = { 0xf4u };
    x86_core_base_machine_run_result result;

    (void)state;
    return x86_core_base_machine_reset(machine) == LIB_STATUS_OK && x86_core_soft_test_machine_timing_80286_entry(machine, 0x0200u) &&
        x86_core_base_machine_memory_write(machine, 0x100u, gdt_pointer,
            sizeof(gdt_pointer)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x300u, gdt, sizeof(gdt)) ==
            LIB_STATUS_OK && x86_core_base_machine_memory_write(machine, 0x0200u, boot,
            sizeof(boot)) == LIB_STATUS_OK &&
        x86_core_base_machine_memory_write(machine, 0x2000u, halt, sizeof(halt)) ==
            LIB_STATUS_OK && x86_core_base_machine_run(machine,
            (x86_core_base_machine_run_budget){7u, 0u}, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_BUDGET && result.executed == 7u ;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_sreg_load_protected(void)
{
    static const lib_u8 direct[] = { 0x8eu, 0xd8u };
    static const lib_u8 memory_even[] = { 0x8eu, 0x06u, 0x00u, 0x10u };
    static const lib_u8 memory_odd[] = { 0x8eu, 0x06u, 0x01u, 0x10u };
    static const lib_u8 memory_indexed[] = { 0x8eu, 0x42u, 0x01u };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0010u)) || (!x86_core_soft_test_machine_timing_80286_resume(
            machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 17u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != selector);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, memory_even,
        sizeof(memory_even)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
            0x4000u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 19u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != selector);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, memory_odd,
        sizeof(memory_odd)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
            0x4001u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 21u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != selector);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, memory_indexed,
        sizeof(memory_indexed)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) ||
        x86_core_base_machine_memory_write(machine, 0x4001u, &selector, sizeof(selector)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 22u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != selector);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_les_lds(void)
{
    static const lib_u8 les_direct[] = { 0xc4u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 lds_direct[] = { 0xc5u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 les_indexed[] = { 0xc4u, 0x42u, 0x01u };
    static const lib_u8 lds_indexed[] = { 0xc5u, 0x42u, 0x01u };
    const lib_u16 real_pointer[] = { 0x3344u, 0x1234u };
    const lib_u16 protected_pointer[] = { 0x3344u, 0x0010u };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, les_direct,
        sizeof(les_direct)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        real_pointer, sizeof(real_pointer)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x3344u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != 0x1234u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, lds_direct,
        sizeof(lds_direct)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        real_pointer, sizeof(real_pointer)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x3344u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != 0x1234u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, les_indexed,
        sizeof(les_indexed)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x1001u, real_pointer, sizeof(real_pointer)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 12u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != 0x1234u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, lds_indexed,
        sizeof(lds_indexed)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x1001u, real_pointer, sizeof(real_pointer)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 12u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != 0x1234u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        les_direct, sizeof(les_direct)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x4000u, protected_pointer,
            sizeof(protected_pointer)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 21u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x3344u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != 0x0010u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        lds_direct, sizeof(lds_direct)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x4000u, protected_pointer,
            sizeof(protected_pointer)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 21u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x3344u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != 0x0010u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        les_indexed, sizeof(les_indexed)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x4001u, protected_pointer, sizeof(protected_pointer)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 26u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.es.selector != 0x0010u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        lds_indexed, sizeof(lds_indexed)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x4001u, protected_pointer, sizeof(protected_pointer)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 26u)) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.ds.selector != 0x0010u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_sreg_stack(void)
{
    static const lib_u8 push_ops[] = { 0x06u, 0x0eu, 0x16u, 0x1eu };
    static const lib_u8 pop_ops[] = { 0x07u, 0x17u, 0x1fu };
    static const lib_u16 real_selectors[] = {
        0x1111u, 0x2222u, 0x3333u, 0x4444u
    };
    static const lib_u16 protected_selectors[] = {
        0x0010u, 0x0008u, 0x0010u, 0x0010u
    };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u16 image;
    lib_u8 index;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    for (index = 0u; !failed && index < sizeof(push_ops); ++index) {
        failed |= !x86_core_soft_test_machine_timing_80286_load(machine, &push_ops[index], 1u) ||
            (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8000u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ES, 0xffffffffu, real_selectors[0]) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_CS, 0xffffffffu, real_selectors[1]) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_SS, 0xffffffffu, real_selectors[2]) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_DS, 0xffffffffu, real_selectors[3])) ||
            x86_core_base_machine_memory_write(machine, ((lib_u32)real_selectors[1] << 4u) + 0xfff0u,
                &push_ops[index], 1u) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x7ffeu) ||
            x86_core_base_machine_memory_read(machine, ((lib_u32)real_selectors[2] << 4u) + 0x7ffeu,
                &image, sizeof(image)) !=
                LIB_STATUS_OK || image != real_selectors[index];
    }
    for (index = 0u; !failed && index < sizeof(pop_ops); ++index) {
        const lib_u16 selector = (lib_u16)(0x5555u + index);

        failed |= !x86_core_soft_test_machine_timing_80286_load(machine, &pop_ops[index], 1u) ||
            (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8000u)) ||
            x86_core_base_machine_memory_write(machine, 0x8000u, &selector,
                sizeof(selector)) != LIB_STATUS_OK ||
            !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8002u) ||
            !x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
            (index == 0u ? snapshot.es.selector :
            index == 1u ? snapshot.ss.selector : snapshot.ds.selector) != selector;
    }
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);
    for (index = 0u; !failed && index < sizeof(push_ops); ++index) {
        failed |= x86_core_base_machine_memory_write(machine, 0x2000u, &push_ops[index],
            1u) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8000u) ||
            !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ES, 0xffffffffu, 0x0010u)) ||
            (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
            !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u)) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x7ffeu) ||
            x86_core_base_machine_memory_read(machine, 0xaffeu,
                (void *)lib_pointer_to_uptr(&(image)), sizeof(image)) != LIB_STATUS_OK ||
            image != protected_selectors[index];
    }
    for (index = 0u; !failed && index < sizeof(pop_ops); ++index) {
        const lib_u16 selector = 0x0010u;

        failed |= x86_core_base_machine_memory_write(machine, 0x2000u, &pop_ops[index],
            1u) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
            X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8000u)) ||
            x86_core_base_machine_memory_write(machine, 0xb000u,
                &selector, sizeof(selector)) != LIB_STATUS_OK ||
            (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
            !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 20u)) ||
            !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffffffu, 0x8002u) ||
            !x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
            (index == 0u ? snapshot.es.selector :
            index == 1u ? snapshot.ss.selector : snapshot.ds.selector) != selector;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_bound(void)
{
    static const lib_u8 direct[] = { 0x62u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 indexed[] = { 0x62u, 0x42u, 0x01u };
    const lib_i16 bounds[] = { -2, 3 };
    const lib_u32 flags = X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF | X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, direct, sizeof(direct)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, bounds, sizeof(bounds)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 13u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, indexed, sizeof(indexed)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags)) ||
        x86_core_base_machine_memory_write(machine, 0x1001u, bounds, sizeof(bounds)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 13u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4000u, bounds, sizeof(bounds)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 13u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags)) ||
        x86_core_base_machine_memory_write(machine, 0x4001u, bounds, sizeof(bounds)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(
            machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 13u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0xaabb0002u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0xffffffffu, flags);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_arpl(void)
{
    static const lib_u8 register_form[] = { 0x63u, 0xc8u };
    static const lib_u8 direct[] = { 0x63u, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 indexed[] = { 0x63u, 0x4au, 0x01u };
    lib_u16 selector;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        register_form, sizeof(register_form)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x0001u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0x0003u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 10u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x0003u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    selector = 0x0001u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4000u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0x0003u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 11u)) ||
        x86_core_base_machine_memory_read(machine, 0x4000u, &selector, sizeof(selector)) !=
            LIB_STATUS_OK || selector != 0x0003u ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    selector = 0x0003u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4001u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0x0001u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 11u)) ||
        x86_core_base_machine_memory_read(machine, 0x4001u, &selector, sizeof(selector)) !=
            LIB_STATUS_OK || selector != 0x0003u ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, 0u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_verr_verw(void)
{
    static const lib_u8 verr_register[] = { 0x0fu,0x00u,0xe0u };
    static const lib_u8 verw_direct[] = { 0x0fu,0x00u,0x2eu,0x00u,0x10u };
    static const lib_u8 verr_indexed[] = { 0x0fu,0x00u,0x62u,0x01u };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        verr_register, sizeof(verr_register)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, selector)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 14u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        verw_direct, sizeof(verw_direct)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x4000u, &selector, sizeof(selector)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 16u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        verr_indexed, sizeof(verr_indexed)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x4001u, &selector, sizeof(selector)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 17u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_lar(void)
{
    static const lib_u8 register_form[] = { 0x0fu,0x02u,0xc8u };
    static const lib_u8 direct[] = { 0x0fu,0x02u,0x0eu,0x00u,0x10u };
    static const lib_u8 indexed[] = { 0x0fu,0x02u,0x4au,0x01u };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        register_form, sizeof(register_form)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, selector) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 14u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x9300u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x0018u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0x3456u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 14u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x3456u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, 0u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4000u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 16u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x9300u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4001u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 17u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x9300u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_lsl(void)
{
    static const lib_u8 register_form[] = { 0x0fu,0x03u,0xc8u };
    static const lib_u8 direct[] = { 0x0fu,0x03u,0x0eu,0x00u,0x10u };
    static const lib_u8 indexed[] = { 0x0fu,0x03u,0x4au,0x01u };
    const lib_u16 selector = 0x0010u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        register_form, sizeof(register_form)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, selector) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 14u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0xffffu) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0x0018u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0x3456u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 14u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x3456u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, 0u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4000u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 16u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0xffffu) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4001u, &selector, sizeof(selector)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 17u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0xffffu) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_smsw(void)
{
    static const lib_u8 register_form[] = { 0x0fu,0x01u,0xe0u };
    static const lib_u8 direct[] = { 0x0fu,0x01u,0x26u,0x00u,0x10u };
    static const lib_u8 indexed[] = { 0x0fu,0x01u,0x62u,0x01u };
    lib_u16 msw;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, register_form,
        sizeof(register_form)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffffffu, 0x000cu) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0u)) || !x86_core_soft_test_machine_timing_80286_run(machine,
        &state, 1u, 2u) || !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0xfffcu);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, direct, sizeof(direct)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffffffu, 0x000cu)) || !x86_core_soft_test_machine_timing_80286_run(machine,
        &state, 1u, 3u) || x86_core_base_machine_memory_read(machine, 0x1000u, &msw,
        sizeof(msw)) != LIB_STATUS_OK || msw != 0xfffcu;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, indexed, sizeof(indexed)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffffffu, 0x000cu) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u)) || !x86_core_soft_test_machine_timing_80286_run(machine,
        &state, 1u, 4u) || x86_core_base_machine_memory_read(machine, 0x1001u, &msw,
        sizeof(msw)) != LIB_STATUS_OK || msw != 0xfffcu;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state) ||
        x86_core_base_machine_memory_write(machine, 0x2000u, register_form,
        sizeof(register_form)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0xfff1u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, direct,
        sizeof(direct)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u)) ||
        x86_core_base_machine_memory_read(machine, 0x4000u, &msw, sizeof(msw)) !=
        LIB_STATUS_OK || msw != 0xfff1u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 4u)) ||
        x86_core_base_machine_memory_read(machine, 0x4001u, &msw, sizeof(msw)) !=
        LIB_STATUS_OK || msw != 0xfff1u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_sldt_str(void)
{
    static const lib_u8 sldt_register[] = { 0x0fu,0x00u,0xc0u };
    static const lib_u8 str_direct[] = { 0x0fu,0x00u,0x0eu,0x00u,0x10u };
    static const lib_u8 sldt_indexed[] = { 0x0fu,0x00u,0x42u,0x01u };
    lib_u16 selector;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
        !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state);

    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        sldt_register, sizeof(sldt_register)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_load_system_selector(machine, LIB_FALSE) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0u)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, 0x0010u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        str_direct, sizeof(str_direct)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_load_system_selector(machine, LIB_TRUE)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u)) ||
        x86_core_base_machine_memory_read(machine, 0x4000u, &selector, sizeof(selector)) !=
        LIB_STATUS_OK || selector != 0x0008u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u,
        sldt_indexed, sizeof(sldt_indexed)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_timing_80286_load_system_selector(machine, LIB_FALSE) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 4u)) ||
        x86_core_base_machine_memory_read(machine, 0x4001u, &selector, sizeof(selector)) !=
        LIB_STATUS_OK || selector != 0x0010u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_lmsw(void)
{
    static const lib_u8 register_form[] = { 0x0fu,0x01u,0xf0u };
    static const lib_u8 direct[] = { 0x0fu,0x01u,0x36u,0x00u,0x10u };
    static const lib_u8 indexed[] = { 0x0fu,0x01u,0x72u,0x01u };
    const lib_u16 protected_msw = 0x0001u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, register_form,
        sizeof(register_form)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, 0u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffu, 0u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, direct, sizeof(direct)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, &protected_msw,
        sizeof(protected_msw)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 6u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffu, 0x0001u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_boot_protected(machine, &state) ||
        x86_core_base_machine_memory_write(machine, 0x2000u, register_form,
        sizeof(register_form)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, protected_msw)) ||
        (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffu, 0x0001u);
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x2000u, indexed,
        sizeof(indexed)) != LIB_STATUS_OK || x86_core_base_machine_memory_write(machine,
        0x4001u, &protected_msw, sizeof(protected_msw)) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffffffu, 0u)) || (!x86_core_soft_test_machine_timing_80286_resume(
        machine, 0u) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u)) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffu, 0x0001u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_table_control(void)
{
    static const lib_u8 sgdt[] = { 0x0fu,0x01u,0x06u,0x00u,0x10u };
    static const lib_u8 sidt[] = { 0x0fu,0x01u,0x0eu,0x00u,0x10u };
    static const lib_u8 lgdt[] = { 0x0fu,0x01u,0x16u,0x00u,0x10u };
    static const lib_u8 lidt[] = { 0x0fu,0x01u,0x1eu,0x00u,0x10u };
    static const lib_u8 clts[] = { 0x0fu,0x06u };
    static const lib_u8 table[] = { 0x57u,0x13u,0x00u,0x34u,0x12u,0u };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_cpu_debug_cpu_snapshot snapshot;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sgdt, sizeof(sgdt)) ||
        (!x86_core_soft_test_machine_timing_80286_load_table(machine, LIB_FALSE)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 11u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sidt, sizeof(sidt)) ||
        (!x86_core_soft_test_machine_timing_80286_load_table(machine, LIB_TRUE)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 12u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, lgdt, sizeof(lgdt)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, table, sizeof(table)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 11u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.gdtr.limit != 0x1357u ||
        snapshot.gdtr.base != 0x00123400u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, lidt, sizeof(lidt)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, table, sizeof(table)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 12u) ||
        (!x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
        snapshot.idtr.limit != 0x1357u ||
        snapshot.idtr.base != 0x00123400u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, clts, sizeof(clts)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_CR0, 0xffffffffu, X86_CORE_BASE_VCPU_CR0_TS)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_CR0, X86_CORE_BASE_VCPU_CR0_TS, 0u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_ldt_task_registers(void)
{
    static const lib_u8 lldt_register[] = { 0x0fu,0x00u,0xd0u };
    static const lib_u8 lldt_memory[] = { 0x0fu,0x00u,0x16u,0x00u,0x04u };
    static const lib_u8 ltr_register[] = { 0x0fu,0x00u,0xd8u };
    static const lib_u8 ltr_memory[] = { 0x0fu,0x00u,0x1eu,0x00u,0x04u };
    const lib_u16 ldt_selector = 0x0028u;
    const lib_u16 tss_selector = 0x0030u;
    const lib_u8 *forms[] = { lldt_register, lldt_memory,
        ltr_register, ltr_memory };
    const lib_size sizes[] = { sizeof(lldt_register), sizeof(lldt_memory),
        sizeof(ltr_register), sizeof(ltr_memory) };
    const lib_u16 selectors[] = { ldt_selector, ldt_selector,
        tss_selector, tss_selector };
    const lib_u64 ticks[] = { 17u, 19u, 17u, 19u };
    lib_size index;
    lib_i32 failed = 0;

    for (index = 0u; !failed && index < sizeof(forms) / sizeof(forms[0]); ++index) {
        x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
        x86_core_base_cpu_debug_cpu_snapshot snapshot;
        x86_core_base_machine_context *machine = LIB_NULL;

        if (!x86_core_soft_test_machine_timing_80286_prepare(&machine, &state) ||
            !x86_core_soft_test_machine_timing_80286_boot_protected_system(machine, &state)) {
            x86_core_base_machine_destroy(machine);
            return 1;
        }
        failed |= x86_core_base_machine_memory_write(machine, 0x2000u, forms[index],
            sizes[index]) != LIB_STATUS_OK ||
            (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffffffu, selectors[index])) ||
            (index & 1u && x86_core_base_machine_memory_write(machine, 0x3400u,
                &selectors[index], sizeof(selectors[index])) != LIB_STATUS_OK) ||
            (!x86_core_soft_test_machine_timing_80286_resume(machine, 0u) ||
            !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, ticks[index])) ||
            !x86_core_soft_test_machine_timing_80286_capture(machine, &snapshot) ||
            (index < 2u ? snapshot.ldtr.selector != ldt_selector :
                snapshot.tr.selector != tss_selector);
        x86_core_base_machine_destroy(machine);
    }
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_fpu_interface_transfer(void)
{
    static const lib_u8 fninit[] = { 0xdbu,0xe3u };
    static const lib_u8 fwait[] = { 0x9bu };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, fninit, sizeof(fninit)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 1u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, fwait, sizeof(fwait)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_memory(void)
{
    static const lib_u8 direct_read[] = { 0x8bu, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 direct_write[] = { 0x89u, 0x0eu, 0x00u, 0x10u };
    static const lib_u8 indexed_odd_read[] = { 0x8bu, 0x4au, 0x01u };
    static const lib_u8 moffs_read[] = { 0xa1u, 0x01u, 0x10u };
    static const lib_u8 moffs_write[] = { 0xa3u, 0x01u, 0x10u };
    static const lib_u8 xlat[] = { 0xd7u };
    static const lib_u8 sreg_store_even[] = { 0x8cu, 0x1eu, 0x00u, 0x10u };
    static const lib_u8 sreg_store_odd[] = { 0x8cu, 0x1eu, 0x01u, 0x10u };
    static const lib_u8 sreg_store_indexed[] = { 0x8cu, 0x5au, 0x01u };
    const lib_u16 value = 0x5aa5u;
    const lib_u16 sreg_value = 0x1357u;
    lib_u16 sreg_read = 0u;
    const lib_u8 xlat_value = 0xa5u;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, direct_read,
        sizeof(direct_read)) || x86_core_base_machine_memory_write(machine, 0x1000u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, direct_write,
        sizeof(direct_write)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, indexed_odd_read,
        sizeof(indexed_odd_read)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) ||
        x86_core_base_machine_memory_write(machine, 0x1001u, &value, sizeof(value)) !=
            LIB_STATUS_OK || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 8u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, value);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, moffs_read,
        sizeof(moffs_read)) || x86_core_base_machine_memory_write(machine, 0x1001u,
        &value, sizeof(value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, moffs_write,
        sizeof(moffs_write)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffffu, value)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, xlat, sizeof(xlat)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBX, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffu, 1u)) ||
        x86_core_base_machine_memory_write(machine, 0x1001u, &xlat_value,
            sizeof(xlat_value)) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
        !x86_core_soft_test_machine_fixture_register_matches(machine, X86_CORE_BASE_CPU_DEBUG_EAX, 0xffu, xlat_value);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sreg_store_even,
        sizeof(sreg_store_even)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_DS, 0xffffffffu, sreg_value)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) ||
        x86_core_base_machine_memory_read(machine, ((lib_u32)sreg_value << 4u) + 0x1000u, &sreg_read,
            sizeof(sreg_read)) != LIB_STATUS_OK || sreg_read != sreg_value;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sreg_store_odd,
        sizeof(sreg_store_odd)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_DS, 0xffffffffu, sreg_value)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) ||
        x86_core_base_machine_memory_read(machine, ((lib_u32)sreg_value << 4u) + 0x1001u, &sreg_read,
            sizeof(sreg_read)) != LIB_STATUS_OK || sreg_read != sreg_value;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, sreg_store_indexed,
        sizeof(sreg_store_indexed)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_DS, 0xffffffffu, sreg_value) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 6u) ||
        x86_core_base_machine_memory_read(machine, 0x1001u, &sreg_read,
            sizeof(sreg_read)) != LIB_STATUS_OK || sreg_read != sreg_value;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_control_ports(void)
{
    static const lib_u8 taken[] = { 0x74u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 taken_zero[] = { 0x74u, 0x00u, 0x90u };
    static const lib_u8 not_taken[] = { 0x75u, 0x01u, 0x90u, 0x90u };
    static const lib_u8 leave[] = { 0xc9u };
    static const lib_u8 movsb[] = { 0xa4u };
    static const lib_u8 rep[] = { 0xf3u, 0xa4u };
    static const lib_u8 source[] = { 1u, 2u, 3u };
    static const lib_u8 out_imm[] = { 0xe6u, 0xe0u };
    static const lib_u8 out_dx[] = { 0xeeu };
    static const lib_u8 in_imm[] = { 0xe4u, 0xe0u };
    static const lib_u8 in_dx[] = { 0xecu };
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, taken, sizeof(taken)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, taken_zero,
        sizeof(taken_zero)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, not_taken,
        sizeof(not_taken)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EFLAGS, 0u, X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, leave, sizeof(leave)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EBP,
        0xffffu, 0x2ffeu) || !x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_ESP, 0xffffu, 0x7777u)) || x86_core_base_machine_memory_write(
        machine, 0x2ffeu, source, 2u) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, movsb, sizeof(movsb)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, source, 1u) != LIB_STATUS_OK ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, rep, sizeof(rep)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, source, sizeof(source)) !=
            LIB_STATUS_OK || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 3u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 3u, 17u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, out_imm, sizeof(out_imm)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) || state.writes != 1u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, out_dx, sizeof(out_dx)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) || state.writes != 2u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, in_imm, sizeof(in_imm)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) || state.reads != 1u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, in_dx, sizeof(in_dx)) ||
        (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX, 0xffffu, 0x00e0u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 5u) || state.reads != 2u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_timing_80286_boundaries(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 shift_byte[] = { 0xd0u, 0xc0u };
    static const lib_u8 shift_word[] = { 0xd1u, 0xc0u };
    static const lib_u8 shift_memory[] = { 0xd0u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 shift_word_memory[] = { 0xd1u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 shift_indexed_memory[] = { 0xd0u, 0x4au, 0x01u };
    static const lib_u8 shift_cl[] = { 0xd2u, 0xc0u };
    static const lib_u8 shift_count[] = { 0xc1u, 0xc0u, 0x04u };
    static const lib_u8 shift_cl_memory[] = { 0xd2u, 0x06u, 0x00u, 0x10u };
    static const lib_u8 shift_count_memory[] = { 0xc1u, 0x4au, 0x01u, 0x04u };
    static const lib_u8 shift_undefined[] = { 0xd0u, 0xf0u };
    static const lib_u8 fault[] = { 0x66u, 0x90u };
    static const lib_u8 maximum[] = { 0xf3u, 0xa4u };
    static const lib_u8 source[] = { 0x78u };
    const x86_core_base_machine_run_budget one = { 1u, 0u };
    const x86_core_base_machine_run_budget insufficient = { 1u, 8u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_timing_80286_state state = { 0u, 0u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = !x86_core_soft_test_machine_timing_80286_prepare(&machine, &state);

    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_byte,
        sizeof(shift_byte)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_word,
        sizeof(shift_word)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 2u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_memory,
        sizeof(shift_memory)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_word_memory,
        sizeof(shift_word_memory)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 7u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_indexed_memory,
        sizeof(shift_indexed_memory)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x1001u, source, 1u) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 8u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_cl,
        sizeof(shift_cl)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 4u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 9u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_count,
        sizeof(shift_count)) || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 9u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_cl_memory,
        sizeof(shift_cl_memory)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 4u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 12u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_count_memory,
        sizeof(shift_count_memory)) || (!x86_core_soft_test_machine_fixture_patch_register(machine,
        X86_CORE_BASE_CPU_DEBUG_EBP, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0u)) || x86_core_base_machine_memory_write(
            machine, 0x1001u, source, 1u) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 13u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_cl,
        sizeof(shift_cl)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 0x24u)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 9u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, shift_undefined,
        sizeof(shift_undefined)) || x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
        result.ticks != 0u || state.advanced_ticks != 0u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, fault, sizeof(fault)) ||
        x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
        result.ticks != 0u || state.advanced_ticks != 0u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, nop, sizeof(nop)) ||
        !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 3u) ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        machine->elapsed_ticks != 0u || state.advanced_ticks != 0u ||
        !x86_core_soft_test_machine_timing_80286_load(machine, nop, sizeof(nop)) ||
        x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED || result.executed != 0u ||
        result.ticks != 0u || state.advanced_ticks != 0u;
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, maximum,
        sizeof(maximum)) || (!x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ECX, 0xffffu, 1u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_ESI, 0xffffu, 0x1000u) ||
        !x86_core_soft_test_machine_fixture_patch_register(machine, X86_CORE_BASE_CPU_DEBUG_EDI, 0xffffu, 0x1100u)) ||
        x86_core_base_machine_memory_write(machine, 0x1000u, source, sizeof(source)) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, insufficient, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET || result.executed != 0u ||
        result.ticks != 0u || !x86_core_soft_test_machine_timing_80286_run(machine, &state, 1u, 9u);
    if (!failed) failed |= !x86_core_soft_test_machine_timing_80286_load(machine, nop, sizeof(nop));
    if (!failed) {
        machine->elapsed_ticks = LIB_UINT64_MAX - 2u;
        state.advanced_ticks = 0u;
        failed |= x86_core_base_machine_run(machine, one, &result) != LIB_STATUS_INTERNAL_ERROR ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_FAULT || result.executed != 0u ||
            result.ticks != 0u || machine->elapsed_ticks != LIB_UINT64_MAX - 2u ||
            state.advanced_ticks != 0u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 nop[] = { 0x90u };
    static const lib_u8 clc[] = { 0xf8u };
    static const lib_u8 cmc[] = { 0xf5u };
    static const lib_u8 stc[] = { 0xf9u };
    static const lib_u8 cld[] = { 0xfcu };
    static const lib_u8 std[] = { 0xfdu };
    static const lib_u8 cli[] = { 0xfau };
    static const lib_u8 sti[] = { 0xfbu };
    static const lib_u8 sahf[] = { 0x9eu };
    static const lib_u8 lahf[] = { 0x9fu };
    static const lib_u8 immediate[] = { 0xb8u, 0x34u, 0x12u };
    static const lib_u8 registers[] = { 0x8bu, 0xc1u };

    if (x86_core_soft_test_machine_timing_80286_case(nop, sizeof(nop), 3u) ||
        x86_core_soft_test_machine_timing_80286_case(clc, sizeof(clc), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(cmc, sizeof(cmc), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(stc, sizeof(stc), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(cld, sizeof(cld), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(std, sizeof(std), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(cli, sizeof(cli), 3u) ||
        x86_core_soft_test_machine_timing_80286_case(sti, sizeof(sti), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(sahf, sizeof(sahf), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(lahf, sizeof(lahf), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(immediate, sizeof(immediate), 2u) ||
        x86_core_soft_test_machine_timing_80286_case(registers, sizeof(registers), 2u)) return 1;
    if (x86_core_soft_test_machine_timing_80286_xlat()) return 22;
    if (x86_core_soft_test_machine_timing_80286_lahf_sahf()) return 5;
    if (x86_core_soft_test_machine_timing_80286_sreg_store()) return 6;
    if (x86_core_soft_test_machine_timing_80286_sreg_load()) return 7;
    if (x86_core_soft_test_machine_timing_80286_sreg_load_protected()) return 8;
    if (x86_core_soft_test_machine_timing_80286_les_lds()) return 9;
    if (x86_core_soft_test_machine_timing_80286_sreg_stack()) return 10;
    if (x86_core_soft_test_machine_timing_80286_bound()) return 11;
    if (x86_core_soft_test_machine_timing_80286_arpl()) return 12;
    if (x86_core_soft_test_machine_timing_80286_verr_verw()) return 13;
    if (x86_core_soft_test_machine_timing_80286_lar()) return 14;
    if (x86_core_soft_test_machine_timing_80286_lsl()) return 15;
    if (x86_core_soft_test_machine_timing_80286_smsw()) return 16;
    if (x86_core_soft_test_machine_timing_80286_sldt_str()) return 17;
    if (x86_core_soft_test_machine_timing_80286_lmsw()) return 18;
    if (x86_core_soft_test_machine_timing_80286_table_control()) return 19;
    if (x86_core_soft_test_machine_timing_80286_ldt_task_registers()) return 20;
    if (x86_core_soft_test_machine_timing_80286_fpu_interface_transfer()) return 21;
    if (x86_core_soft_test_machine_timing_80286_memory()) return 2;
    if (x86_core_soft_test_machine_timing_80286_control_ports()) return 3;
    if (x86_core_soft_test_machine_timing_80286_boundaries()) return 4;
    lib_c_printf("80286-INSTRUCTION-TIMING-LEDGER:OK\n");
    return 0;
}
