#include "x86-core-soft/machine/machine.h"

static void x86_core_soft_machine_observe_retirement(x86_core_base_machine_context *machine, lib_bool enabled)
{
    x86_core_soft_cpu_execution_context_bind_diagnostic_provider(
        machine->executor_cpu_execution,
        (enabled || machine->retirement_time_contract ==
            X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL) ?
            &x86_core_soft_machine_cpu_diagnostic_provider :
            &x86_core_soft_machine_cpu_fault_diagnostic_provider,
        machine);
}

const x86_core_base_machine_processor_operations x86_core_base_machine_processor = {
    .fpu_profile = x86_core_soft_fpu_get_profile,
    .fpu_state = x86_core_soft_fpu_get_state,
    .diagnostic = x86_core_soft_machine_cpu_diagnostic_capture,
    .observe_retirement = x86_core_soft_machine_observe_retirement,
    .capture_snapshot = x86_core_soft_cpu_debug_capture_snapshot,
    .capture_instruction = x86_core_soft_cpu_debug_capture_instruction,
    .read_register = x86_core_soft_cpu_debug_read_register,
    .patch_registers = x86_core_soft_cpu_debug_patch_registers,
    .get_code_default_size = x86_core_soft_cpu_get_code_default_size,
    .get_code_base = x86_core_soft_cpu_get_code_base,
    .read_linear = x86_core_soft_cpu_read_linear,
    .write_linear = x86_core_soft_cpu_write_linear,
    .set_watchpoint = x86_core_soft_cpu_set_watchpoint,
    .clear_watchpoint = x86_core_soft_cpu_clear_watchpoint,
    .get_watchpoint = x86_core_soft_cpu_get_watchpoint,
    .prepare_entry = x86_core_soft_cpu_prepare_entry,
    .finish_entry = x86_core_soft_cpu_finish_entry,
    .execution_request_soft_reset = x86_core_soft_cpu_execution_request_soft_reset,
    .set_smi = x86_core_soft_cpu_set_smi,
    .set_stop_clock = x86_core_soft_cpu_set_stop_clock,
    .set_clock_running = x86_core_soft_cpu_set_clock_running,
    .set_flush = x86_core_soft_cpu_set_flush,
};

static void x86_core_soft_machine_cpu_diagnostic_record_instruction(void *opaque,
    const x86_core_soft_cpu_instruction_observation *observation)
{
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)opaque;
#if X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED
    x86_core_base_machine_cpu_diagnostic_state *state;
#endif

    if (machine == LIB_NULL) return;
#if X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED
    state = &machine->cpu_diagnostic;
    /* Recent instruction history is a development diagnostic.  The retained
     * runtime debugger reads the current machine state through its explicit
     * copied operations, while faults retain their own snapshots below. */
    state->snapshot.recent[state->next_index] = observation->point;
    state->next_index = (state->next_index + 1u) % X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY;
    if (state->snapshot.recent_count < X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY) {
        ++state->snapshot.recent_count;
    }
#endif
    /* The copied observation is needed either by an explicit subscriber or
     * by the verified-physical scheduler: the latter freezes the pre-retire
     * identity used by its qualification key.  Ordinary non-physical runs
     * keep the zero-overhead path. */
    if (machine->retirement_observation.provider.callback != LIB_NULL ||
        machine->retirement_time_contract == X86_CORE_BASE_MACHINE_RETIREMENT_TIME_PHYSICAL) {
        x86_core_soft_machine_retirement_observation_capture_instruction(machine, observation);
    }
}

static void x86_core_soft_machine_cpu_diagnostic_record_fault(void *opaque,
    const x86_core_base_cpu_fault_snapshot *snapshot)
{
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)opaque;
    x86_core_base_cpu_fault_snapshot *fault;

    if (machine == LIB_NULL || snapshot == LIB_NULL) return;
    /* Active cause is separate from retained history. The run owner commits
     * failure only after accepted CPU work has elapsed. */
    machine->fault_detail = snapshot->exception_mask;
    fault = &machine->cpu_diagnostic.snapshot.first_fault;
    if (fault->valid) return;
    *fault = *snapshot;
}

static void x86_core_soft_machine_cpu_diagnostic_record_delivered_exception(
    void *opaque, const x86_core_base_cpu_fault_snapshot *snapshot)
{
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)opaque;
    x86_core_base_cpu_fault_snapshot *exception;

    if (machine == LIB_NULL || snapshot == LIB_NULL) return;
    exception = &machine->cpu_diagnostic.snapshot.first_delivered_exception;
    if (!exception->valid) {
        *exception = *snapshot;
    }
    exception = &machine->cpu_diagnostic.snapshot.last_delivered_exception;
    *exception = *snapshot;
    machine->cpu_diagnostic.snapshot.delivered_exception_count++;
}

const x86_core_soft_cpu_execution_diagnostic_provider
    x86_core_soft_machine_cpu_diagnostic_provider = {
        .record_instruction = x86_core_soft_machine_cpu_diagnostic_record_instruction,
        .record_delivered_exception = x86_core_soft_machine_cpu_diagnostic_record_delivered_exception,
        .record_fault = x86_core_soft_machine_cpu_diagnostic_record_fault
    };

const x86_core_soft_cpu_execution_diagnostic_provider
    x86_core_soft_machine_cpu_fault_diagnostic_provider = {
        .record_delivered_exception = x86_core_soft_machine_cpu_diagnostic_record_delivered_exception,
        .record_fault = x86_core_soft_machine_cpu_diagnostic_record_fault,
        .omit_retirement_formula_details = LIB_TRUE,
        .omit_completed_observation = LIB_TRUE
    };

static void x86_core_soft_machine_cpu_diagnostic_ordered_copy(
    const x86_core_base_machine_cpu_diagnostic_state *state,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    lib_size index;
    lib_size first;

    *out_diagnostic = state->snapshot;
    if (state->snapshot.recent_count < X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY ||
        state->next_index == 0u) return;
    first = state->next_index;
    for (index = 0u; index < X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY; ++index) {
        out_diagnostic->recent[index] = state->snapshot.recent[
            (first + index) % X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY];
    }
}

void x86_core_soft_machine_cpu_diagnostic_capture(const x86_core_base_machine_context *machine,
    x86_core_base_cpu_diagnostic *out_diagnostic)
{
    if (machine != LIB_NULL && out_diagnostic != LIB_NULL) {
        x86_core_soft_machine_cpu_diagnostic_ordered_copy(&machine->cpu_diagnostic,
            out_diagnostic);
    }
}
