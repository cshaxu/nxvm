#ifndef X86_CORE_BASE_MACHINE_RUNTIME_H
#define X86_CORE_BASE_MACHINE_RUNTIME_H

#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/execution_provider_interface.h"

#include "x86-core-base/machine/machine_interface.h"

#include "x86-core-base/machine/clock_interface.h"
#include "x86-core-base/machine/firmware_bus_interface.h"

#include "x86-core-base/machine/transaction_interface.h"

#include "x86-core-base/machine/memory_map_interface.h"

#include "x86-core-base/machine/port_map_interface.h"

/* Private to the selected Machine. The execution context is defined by
 * that backend alone. A separate FPU owner is optional. */
typedef struct x86_core_base_machine_cpu_execution_context x86_core_base_machine_cpu_execution_context;
typedef struct x86_core_base_machine_fpu x86_core_base_machine_fpu;
typedef struct x86_core_base_machine_cpu_prepared_entry x86_core_base_machine_cpu_prepared_entry;

/* Optional processor mechanisms. Missing operations reject requests at
 * the common Machine boundary before changing any guest state. */
typedef struct x86_core_base_machine_processor_operations {
    void (*wake)(x86_core_base_machine_cpu_execution_context *);
    x86_core_base_fpu_profile (*fpu_profile)(const x86_core_base_machine_fpu *);
    void (*fpu_state)(const x86_core_base_machine_fpu *, x86_core_base_fpu_state *);
    void (*diagnostic)(const x86_core_base_machine_context *, x86_core_base_cpu_diagnostic *);
    void (*observe_retirement)(x86_core_base_machine_context *, lib_bool);
    lib_status (*capture_snapshot)(
        const x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_snapshot_point point,
        x86_core_base_cpu_debug_cpu_snapshot *out_snapshot);
    lib_status (*capture_instruction)(
        const x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_debug_instruction_observation *out_observation);
    lib_status (*read_register)(
        const x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_debug_register register_id, lib_u32 *out_value);
    lib_status (*patch_registers)(
        x86_core_base_machine_cpu_execution_context *context,
        const x86_core_base_cpu_debug_register_patch *patch);
    lib_i32 (*get_code_default_size)(
        const x86_core_base_machine_cpu_execution_context *context);
    lib_u32 (*get_code_base)(
        const x86_core_base_machine_cpu_execution_context *context);
    lib_i32 (*read_linear)(x86_core_base_machine_cpu_execution_context *context,
        lib_u32 linear, void *out_data, lib_u8 byte_count);
    lib_i32 (*write_linear)(x86_core_base_machine_cpu_execution_context *context,
        lib_u32 linear, const void *in_data, lib_u8 size);
    void (*set_watchpoint)(x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_watchpoint kind, lib_u32 linear);
    void (*clear_watchpoint)(x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_watchpoint kind);
    void (*get_watchpoint)(const x86_core_base_machine_cpu_execution_context *context,
        x86_core_base_cpu_watchpoint kind, lib_u8 *out_enabled,
        lib_u32 *out_linear);
    lib_status (*prepare_entry)(x86_core_base_machine_cpu_execution_context *context,
        const x86_core_base_cpu_entry_plan_state *state,
        x86_core_base_machine_cpu_prepared_entry **out_entry);
    void (*finish_entry)(x86_core_base_machine_cpu_prepared_entry *entry,
        lib_bool commit);
    lib_status (*execution_request_soft_reset)(
        x86_core_base_machine_cpu_execution_context *context);
    lib_status (*set_smi)(x86_core_base_machine_cpu_execution_context *context,
        lib_bool asserted);
    lib_status (*set_stop_clock)(x86_core_base_machine_cpu_execution_context *context,
        lib_bool asserted);
    lib_status (*set_clock_running)(x86_core_base_machine_cpu_execution_context *context,
        lib_bool running);
    lib_status (*set_flush)(x86_core_base_machine_cpu_execution_context *context,
        lib_bool asserted);
    lib_status (*set_session_active)(x86_core_base_machine_cpu_execution_context *context, lib_bool active);
    lib_bool (*take_clean)(x86_core_base_machine_cpu_execution_context *context,
        lib_u32 address, lib_uptr backing, lib_size bytes);
} x86_core_base_machine_processor_operations;
extern const x86_core_base_machine_processor_operations x86_core_base_machine_processor;

#define X86_CORE_BASE_MACHINE_TRACE_CAPACITY 32u

typedef struct x86_core_base_machine_trace_state {
    x86_core_base_machine_trace_provider provider;
    x86_core_base_machine_trace_event events[X86_CORE_BASE_MACHINE_TRACE_CAPACITY];
    lib_u64 next_sequence;
    lib_size count;
    lib_i32 flushing;
} x86_core_base_machine_trace_state;

typedef struct x86_core_base_machine_cpu_diagnostic_state {
    x86_core_base_cpu_diagnostic snapshot;
    lib_size next_index;
} x86_core_base_machine_cpu_diagnostic_state;

typedef struct x86_core_base_machine_retirement_observation_state {
    x86_core_base_machine_retirement_observation_provider provider;
    x86_core_base_machine_retirement_observation pending_observation;
    lib_u64 next_sequence;
    lib_u8 pending;
} x86_core_base_machine_retirement_observation_state;
struct x86_core_base_machine_context {
    x86_core_base_machine_lifecycle lifecycle;
    lib_atomic_i32 stop_requested;
    lib_atomic_i32 destroy_pending;
    lib_atomic_i32 yield_budget;
    lib_bool finalizing;
    lib_bool resetting;
    lib_u32 fault_detail;
    lib_u64 elapsed_ticks;
    x86_core_base_machine_transaction_state transaction;
    x86_core_base_machine_transaction_contract transaction_contract;
    lib_u64 external_cycle_round_ticks;
    lib_u64 bus_invalidation_cycles;
    lib_u64 cpu_retirement_wait_ticks;
    lib_u64 cpu_retirement_completion_ticks;
    lib_u64 cpu_retirement_source_ticks;
    lib_bool cpu_retirement_wait_retires;
    lib_u8 external_cycle_round_overflow;
    lib_u8 cpu_retirement_wait_pending;
    lib_u64 maximum_instruction_ticks;
    x86_core_base_machine_retirement_time_contract retirement_time_contract;
    x86_core_base_machine_retirement_eligibility_key retirement_eligibility_key;
    lib_u8 retirement_eligibility_key_valid;
    x86_core_base_machine_retirement_eligibility_key retirement_qualification[
        X86_CORE_BASE_MACHINE_RETIREMENT_QUALIFICATION_CAPACITY];
    lib_size retirement_qualification_count;
    x86_core_base_machine_clock_domain provider_clock;
    x86_core_base_machine_time_axis time_axis;
    x86_core_base_machine_l1_compatibility_policy l1_compatibility_policy;
    x86_core_base_machine_trace_state trace;
    x86_core_base_machine_cpu_diagnostic_state cpu_diagnostic;
    x86_core_base_machine_retirement_observation_state retirement_observation;
    lib_u8 entry_plan_applied;
    x86_core_base_cpu_profile cpu_profile;
    lib_u8 cpu_80386_cr_mov_ignores_mod;
    x86_core_base_cpu_protected_data_reload_policy protected_data_reload_policy;
    x86_core_base_machine_fpu *fpu;
    x86_core_base_machine_cpu_execution_context *executor_cpu_execution;
    /* Optional private decode caches. GPA mappings track the map revision. */
    void (*invalidate_view)(x86_core_base_machine_cpu_execution_context *, lib_u32, lib_size);
    void (*invalidate_prefetch)(x86_core_base_machine_cpu_execution_context *);
    x86_core_base_machine_memory_map *executor_memory;
    x86_core_base_machine_port_map *executor_port;
    lib_u32 port_value;
    x86_core_base_machine_firmware_binding *firmware_binding;
    const x86_core_base_machine_execution_provider *execution_provider;
    void *execution_provider_context;
    lib_i32 execution_provider_frozen;
    /* Core scheduler state is private; attachments use the copied contract. */
    lib_u32 dma_cycle_wait_remaining;
    lib_u32 refresh_cycle_ticks_remaining;
    lib_u8 dma_cycle_bus_ready;
    lib_u8 cpu_cycle_bus_ready;
    x86_core_base_machine_attachment attachment;
    /* Inclusive bounds of enabled wait windows, indexed by external cycle space. */
    struct {
        lib_u32 first;
        lib_u32 last;
    } wait_range[X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT + 1];
};

/* The caller owns argument checks and any stricter mutation policy. */
static inline lib_bool x86_core_base_machine_is_stopped_or_paused(const x86_core_base_machine_context *machine)
{
    return machine->lifecycle == X86_CORE_BASE_MACHINE_STOPPED ||
        machine->lifecycle == X86_CORE_BASE_MACHINE_PAUSED;
}

/* Link-selected local clocks only. The common scheduler alone advances
 * attachments, arbitrates DMA and publishes guest time. No local clocks
 * are scheduled when the execution engine services its own CPU and FPU. */
typedef struct x86_core_base_machine_processor_clock_operations {
    lib_u64 (*deadline)(const x86_core_base_machine_context *, lib_bool *);
    void (*bus)(x86_core_base_machine_context *, lib_u64, lib_bool, lib_bool, lib_bool);
    void (*advance)(x86_core_base_machine_context *, lib_u64);
    lib_bool (*qualified)(const x86_core_base_machine_context *);
} x86_core_base_machine_processor_clock_operations;
extern const x86_core_base_machine_processor_clock_operations x86_core_base_machine_processor_clock;

typedef enum x86_core_base_machine_time_publication_origin {
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_RETIREMENT,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_EXTERNAL_WAIT,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_DEADLINE,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_DETERMINISTIC_ADVANCE,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_L1_COMPATIBILITY,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_EVENT,
    X86_CORE_BASE_MACHINE_TIME_PUBLICATION_CPU_EXECUTION
} x86_core_base_machine_time_publication_origin;
lib_status x86_core_base_machine_publish_elapsed_ticks(x86_core_base_machine_context *machine,
    lib_u64 elapsed_ticks, x86_core_base_machine_time_publication_origin origin);
void x86_core_base_machine_capture_time_observation_private(const x86_core_base_machine_context *machine,
    x86_core_base_machine_time_observation *out_observation);
lib_bool x86_core_base_machine_refresh_hold_advance(x86_core_base_machine_context *machine, lib_u64 source_ticks);
/* Before processor entry reserve any outstanding refresh interval.
 * A zero ceiling denotes an unbounded instruction-only budget. */
static inline lib_u64 x86_core_base_machine_refresh_budget(x86_core_base_machine_context *machine, lib_u64 ceiling)
{
    if (machine->transaction_contract.refresh_cycle_source_ticks != 0u)
        x86_core_base_machine_refresh_hold_advance(machine, 0u);
    const lib_u64 ticks = machine->refresh_cycle_ticks_remaining;
    return ceiling != 0u && ticks > ceiling ? ceiling : ticks;
}
#if X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED
void x86_core_base_machine_transaction_trace(void *opaque,
    x86_core_base_machine_transaction_owner owner, x86_core_base_machine_transaction_kind kind,
    x86_core_base_machine_transaction_phase phase, lib_u32 address,
    lib_u32 value, lib_u32 detail);
#endif
lib_bool x86_core_base_machine_cpu_bus_interrupt_pending(void *opaque);
/* A pending special cycle retains CPU ownership across polls. */
lib_status x86_core_base_machine_cpu_bus_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle, lib_bool *acknowledged);
void x86_core_base_machine_cpu_bus_cancel_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle);
/* The selected processor gets a structurally valid configuration with
 * supported capability bits. Machine owns partial initialization and
 * publishes only a complete instance. */
lib_bool x86_core_base_machine_supports_execution(const x86_core_base_machine_executor_config *config);
lib_status x86_core_base_machine_initialize_processor(x86_core_base_machine_context *machine,
    const x86_core_base_machine_executor_config *config);
/* Private link-selected execution after common run admission. */
lib_status x86_core_base_machine_execute_budget(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_budget budget, x86_core_base_machine_run_result *result);
lib_status x86_core_base_machine_stop_run(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_result *result);
lib_status x86_core_base_machine_complete_run_boundary(x86_core_base_machine_context *machine,
    x86_core_base_machine_run_result *result, x86_core_base_machine_stop_reason reason);
lib_status x86_core_base_machine_cold_reset(x86_core_base_machine_context *machine);
/* Reset must relinquish any mappings before the Machine can reuse RAM.
 * Quiescence is retryable. Release follows device finalization exactly once. */
lib_status x86_core_base_machine_reset_processor(x86_core_base_machine_context *machine);
lib_status x86_core_base_machine_quiesce_processor(x86_core_base_machine_context *machine);
void x86_core_base_machine_release_processor(x86_core_base_machine_context *machine);
lib_u32 x86_core_base_machine_linear_pc(const x86_core_base_machine_context *machine);
lib_status x86_core_base_machine_port_read_byte(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 *value);
lib_status x86_core_base_machine_port_write_byte(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value);

#endif
