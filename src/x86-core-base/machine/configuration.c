#include "x86-core-base/machine/clock_interface.h"

static lib_bool x86_core_base_machine_valid_cpu_profile(
    const x86_core_base_machine_executor_config *config)
{
    if (config->fpu_profile < X86_CORE_BASE_FPU_PROFILE_NONE ||
        config->fpu_profile > X86_CORE_BASE_FPU_PROFILE_80387) return LIB_FALSE;
    switch (config->cpu_profile) {
    case X86_CORE_BASE_CPU_PROFILE_8086:
    case X86_CORE_BASE_CPU_PROFILE_8088:
    case X86_CORE_BASE_CPU_PROFILE_80186:
    case X86_CORE_BASE_CPU_PROFILE_80286:
    case X86_CORE_BASE_CPU_PROFILE_80386:
        return LIB_TRUE;
    case X86_CORE_BASE_CPU_PROFILE_80486SX:
        return config->fpu_profile == X86_CORE_BASE_FPU_PROFILE_NONE;
    case X86_CORE_BASE_CPU_PROFILE_V30:
    case X86_CORE_BASE_CPU_PROFILE_AM386SXLV:
        return (config->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 ||
                config->fpu_profile == X86_CORE_BASE_FPU_PROFILE_NONE) &&
            config->time_axis.kind != X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL;
    default:
        /* New CPU families need complete runtime/time qualification first. */
        return LIB_FALSE;
    }
}

static lib_bool x86_core_base_machine_retirement_time_contract_is_valid(
    const x86_core_base_machine_executor_config *config)
{
    const x86_core_base_machine_retirement_qualification_descriptor *qualification =
        config->retirement_qualification;

    if ((config->service_poll_ticks != 0u) !=
        ((config->required_capabilities & X86_CORE_BASE_MACHINE_CAP_POLL_INTERVAL) != 0u))
        return LIB_FALSE;
    switch (config->retirement_time_contract) {
    case X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE:
        return (config->required_capabilities & X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE) != 0u &&
            config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_DEFAULT &&
            config->fpu_profile == X86_CORE_BASE_FPU_PROFILE_NONE &&
            qualification == LIB_NULL &&
            config->time_axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL &&
            config->service_poll_ticks <= config->time_axis.ticks_per_second / 1000u &&
            (config->service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_32 ||
             config->service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_24);
    case X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL:
        if (config->time_axis.kind != X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL)
            return LIB_FALSE;
        break;
    case X86_CORE_BASE_MACHINE_RETIREMENT_TIME_DETERMINISTIC:
        break;
    default:
        return LIB_FALSE;
    }
    return config->service_poll_ticks == 0u &&
        config->service_reset == X86_CORE_BASE_MACHINE_SERVICE_RESET_32 &&
        x86_core_base_machine_valid_cpu_profile(config) &&
        (qualification == LIB_NULL ||
         (qualification->entries != LIB_NULL && qualification->entry_count != 0u &&
          qualification->entry_count <= X86_CORE_BASE_MACHINE_RETIREMENT_QUALIFICATION_CAPACITY));
}

static lib_bool x86_core_base_machine_external_cycle_timing_is_valid(
    const x86_core_base_machine_external_cycle_timing *timing)
{
    if (timing->page_bytes == 0u) {
        return timing->page_miss_ticks == 0u && timing->page_hit_ticks == 0u &&
            timing->overlap_policy == X86_CORE_BASE_MACHINE_EXTERNAL_CYCLE_OVERLAP_DISABLED;
    }
    return (timing->overlap_policy == X86_CORE_BASE_MACHINE_EXTERNAL_CYCLE_OVERLAP_DISABLED ||
            timing->overlap_policy == X86_CORE_BASE_MACHINE_EXTERNAL_CYCLE_OVERLAP_EXPLICIT_SEQUENTIAL) &&
        (timing->page_bytes & (timing->page_bytes - 1u)) == 0u &&
        timing->first_eligible_address <= timing->last_eligible_address;
}

static lib_bool x86_core_base_machine_external_access_wait_windows_are_valid(
    const x86_core_base_machine_external_access_wait_window *windows)
{
    for (lib_size index = 0u; index < X86_CORE_BASE_MACHINE_EXTERNAL_ACCESS_WAIT_WINDOW_CAPACITY;
            ++index) {
        const x86_core_base_machine_external_access_wait_window *window = &windows[index];
        if (window->wait_ticks == 0u) continue;
        if ((window->space != X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY &&
                window->space != X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT) ||
            window->first_address > window->last_address ||
            (window->space == X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT &&
                window->last_address > 0xffffu)) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static lib_bool x86_core_base_machine_transaction_contract_is_valid(
    const x86_core_base_machine_transaction_contract *contract)
{
    return x86_core_base_machine_external_cycle_timing_is_valid(
            &contract->external_cycle_timing) &&
        x86_core_base_machine_external_access_wait_windows_are_valid(
            contract->external_access_wait_windows) &&
        (contract->dma_cycle_bus_ready_gate_enabled == LIB_FALSE ||
         contract->dma_cycle_bus_ready_gate_enabled == LIB_TRUE) &&
        (contract->cpu_cycle_bus_ready_gate_enabled == LIB_FALSE ||
         contract->cpu_cycle_bus_ready_gate_enabled == LIB_TRUE) &&
        (contract->cpu_prefetch_reservation_enabled == LIB_FALSE ||
         contract->cpu_prefetch_reservation_enabled == LIB_TRUE);
}

lib_i32 x86_core_base_machine_neutral_config_is_valid(
    const x86_core_base_machine_executor_config *config)
{
    return config != LIB_NULL && config->memory_bytes != 0u &&
        x86_core_base_machine_retirement_time_contract_is_valid(config) &&
        (!config->cpu_80386_cr_mov_ignores_mod ||
         config->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80386) &&
        (config->protected_data_reload_policy == X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT ||
         config->protected_data_reload_policy ==
             X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE ||
         config->protected_data_reload_policy ==
             X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS) &&
        config->address_decode.first <= config->address_decode.last &&
        x86_core_base_machine_clock_ratio_is_valid(&config->provider_clock) &&
        x86_core_base_machine_transaction_contract_is_valid(&config->transaction_contract) &&
        (config->l1_compatibility_policy == X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_DISABLED ||
         config->l1_compatibility_policy == X86_CORE_BASE_MACHINE_L1_COMPATIBILITY_BOUNDED_PROGRESS) &&
        (config->time_axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_UNQUALIFIED ?
            config->time_axis.ticks_per_second == 0u :
            (config->time_axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL ||
             config->time_axis.kind == X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL) &&
            config->time_axis.ticks_per_second != 0u);
}
