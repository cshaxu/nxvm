#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/machine_interface.h"

static lib_i32 x86_core_soft_test_machine_prepare_machine(x86_core_base_machine_context **out_machine)
{
    static const lib_u8 rom[] = { 0xf4u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    x86_core_base_machine_context *machine = LIB_NULL;

    if (out_machine == LIB_NULL || x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK || x86_core_base_machine_register_immutable_rom_mapping(machine,
            0x1000u, rom, sizeof(rom)) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) {
        x86_core_base_machine_destroy(machine);
        return 1;
    }
    *out_machine = machine;
    return 0;
}

static x86_core_base_machine_entry_plan x86_core_soft_test_machine_make_plan(lib_u16 cs, lib_u16 ip,
    lib_u32 physical, x86_core_base_machine_memory_route route,
    const x86_core_base_machine_entry_plan_preload *preloads, lib_size preload_count)
{
    x86_core_base_machine_entry_plan plan;

    lib_memory_set(&plan, 0, sizeof(plan));
    plan.state.cs = cs;
    plan.state.ds = 0u;
    plan.state.es = 0u;
    plan.state.ss = 0u;
    plan.state.ip = ip;
    plan.state.sp = 0x1000u;
    plan.state.eflags = 0x00000200u; /* IF: real-mode entry enables interrupts. */
    plan.entry_physical = physical;
    plan.entry_route = route;
    plan.preloads = preloads;
    plan.preload_count = preload_count;
    return plan;
}

lib_i32 main(void)
{
    static const lib_u8 halt[] = { 0xf4u };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_cpu_state state;
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_run_budget budget = { 8u, 0u };
    x86_core_base_machine_entry_plan_preload invalid_preloads[2] = {
        { 0x0200u, halt, sizeof(halt) }, { 0x1000u, halt, sizeof(halt) }
    };
    x86_core_base_machine_entry_plan_preload overlapping_preloads[2] = {
        { 0x0200u, halt, sizeof(halt) }, { 0x0200u, halt, sizeof(halt) }
    };
    x86_core_base_machine_entry_plan plan;
    lib_u8 observed = 0xffu;
    lib_i32 failed = x86_core_soft_test_machine_prepare_machine(&machine);

    if (!failed) {
        failed = failed || x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK ||
            state.cs != 0xffffu || state.eip != 0u;
        plan = x86_core_soft_test_machine_make_plan(0u, 0x1000u, 0x1000u,
            X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER, LIB_NULL, 0u);
        failed = failed || x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_OK;
        failed = failed || x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        failed = failed || x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_INVALID_STATE;
        failed = failed || x86_core_base_machine_reset(machine) != LIB_STATUS_OK;

        plan = x86_core_soft_test_machine_make_plan(0u, 0x1000u, 0x1000u,
            X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER, invalid_preloads, 2u);
        failed = failed || x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_INVALID_ARGUMENT;
        failed = failed || x86_core_base_machine_memory_read(machine, 0x0200u, &observed,
            sizeof(observed)) != LIB_STATUS_OK || observed != 0u;
        failed = failed || x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK ||
            state.cs != 0xffffu || state.eip != 0u;

        plan = x86_core_soft_test_machine_make_plan(0u, 0x0200u, 0x0200u,
            X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM, overlapping_preloads, 2u);
        failed = failed || x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_INVALID_ARGUMENT;
        failed = failed || x86_core_base_machine_memory_read(machine, 0x0200u, &observed,
            sizeof(observed)) != LIB_STATUS_OK || observed != 0u;
        failed = failed || x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK ||
            state.cs != 0xffffu || state.eip != 0u;

        plan = x86_core_soft_test_machine_make_plan(0u, 0x0200u, 0x0200u,
            X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM, invalid_preloads, 1u);
        failed = failed || x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_OK;
        failed = failed || x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        failed = failed || x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        failed = failed || x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK ||
            state.cs != 0xffffu || state.eip != 0u;
    }
    x86_core_base_machine_destroy(machine);
    if (failed) return 1;
    lib_c_printf("%s\n", "ENTRY-PLAN:OK");
    return 0;
}
