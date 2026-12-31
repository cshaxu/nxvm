#ifndef X86_CORE_SOFT_CPU_INTERFACE_H
#define X86_CORE_SOFT_CPU_INTERFACE_H
#include "x86-core-base/processor_interface.h"
#include "x86-core-base/port_interface.h"
#include "x86-core-soft/fpu/fpu_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct x86_core_base_machine_cpu_execution_context x86_core_base_machine_cpu_execution_context;
typedef struct x86_core_base_machine_cpu_prepared_entry x86_core_base_machine_cpu_prepared_entry;

/* The stopped caller finishes this candidate before executing, resetting or
 * destroying CPU. Preparation does not publish registers; finish consumes it. */
lib_status x86_core_soft_cpu_prepare_entry(x86_core_base_machine_cpu_execution_context *context,
    const x86_core_base_cpu_entry_plan_state *state,
    x86_core_base_machine_cpu_prepared_entry **out_entry);
void x86_core_soft_cpu_finish_entry(x86_core_base_machine_cpu_prepared_entry *entry,
    lib_bool commit);

typedef struct x86_core_soft_cpu_cache_memory {
    lib_u32 address;
    lib_bool fill_enabled;
} x86_core_soft_cpu_cache_memory;

typedef enum x86_core_soft_cpu_cache_query {
    X86_CORE_SOFT_CPU_CACHE_LOOKUP = 0,
    X86_CORE_SOFT_CPU_CACHE_RESET_LOOKUP,
    X86_CORE_SOFT_CPU_CACHE_FILL_PROBE
} x86_core_soft_cpu_cache_query;

enum {
    X86_CORE_SOFT_CPU_MEMORY_CACHE_PWT = 0x08u,
    X86_CORE_SOFT_CPU_MEMORY_CACHE_PCD = 0x10u
};

/* Borrowed for the CPU lifetime; one execution owner serializes all calls.
 * Memory operations complete one logical transfer, not an entire instruction.
 * Observation reads must not consume device state or publish bus effects.
 * A successful port transfer is completed only after CPU-local publication;
 * a failed transfer must cancel its own admission before returning.
 * Memory writes may retain an accepted prefix on failure; there is no storage
 * rollback. Cache-control bits are the declared PWT/PCD flags of this cycle.
 * Callbacks may propagate signals, but cannot reenter CPU execution/destruction.
 * Widths are bytes; port widths are 1, 2 or 4. No board state is exposed. */
typedef struct x86_core_soft_cpu_bus_provider {
    lib_status (*read_memory)(void *context, lib_u32 address, void *destination,
        lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
        lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control);
    lib_status (*write_memory)(void *context, lib_u32 address, const void *source,
        lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
        lib_u8 cache_control);
    x86_core_base_port_bus ports;
    /* True when the board-level TEST condition keeps WAIT suspended. */
    lib_bool (*wait_test_asserted)(void *context);
    /* Optional 80186 integrated-peripheral escape trap selection. */
    lib_bool (*escape_trap_enabled)(void *context);
    lib_bool (*interrupt_pending)(void *context);
    lib_status (*acknowledge_interrupt)(void *context, lib_u8 *vector);
    void (*extension_command)(void *context, lib_u8 opcode, lib_u8 modrm);
    /* Lookup resolves live A20 only; reset lookup preserves the raw address.
     * Only a fill probe checks eligibility of the complete aligned 16-byte
     * line, without reading device data. Absent callback means identity
     * addressing with automatic cache fills disabled. */
    lib_status (*query_cache_memory)(void *context, lib_u32 address,
        x86_core_soft_cpu_cache_query query, x86_core_soft_cpu_cache_memory *out_memory);
    /* Complete one actual external special cycle. Missing implementation is
     * not successful delivery. WBINVD requests writeback, then flush. */
    lib_status (*cache_operation)(void *context,
        x86_core_base_cpu_cache_operation operation);
    /* Assert/release the CPU's memory LOCK signal. All CPU memory cycles
     * inside it use the existing callbacks, including split operands and
     * page-table updates. Complete it
     * exactly once after a successful begin, also on a CPU or provider fault.
     * Both callbacks may be absent only for a sole-owner isolated bus. */
    lib_status (*begin_memory_lock)(void *context);
    void (*complete_memory_lock)(void *context, lib_bool commit);
    /* Non-failing physical SMIACT level. Assert before the first state save,
     * deassert after the last restore (or processor reset). It is not an
     * automatic cache/A20 policy or permission to reenter CPU execution. */
    void (*system_management_active)(void *context, lib_bool active);
    /* One held physical request, sampled again only while unacknowledged.
     * acknowledged=false is normal RDY wait, not failure. An acknowledged
     * call releases the request; cancellation is null-admission-safe and
     * releases any outstanding request on reset/fault/destruction. Required
     * for selected-SX HALT/shutdown/Stop Grant, never used for observation. */
    lib_status (*special_cycle)(void *context, x86_core_base_cpu_special_cycle cycle,
        lib_bool *acknowledged);
    void (*cancel_special_cycle)(void *context, x86_core_base_cpu_special_cycle cycle);
    /* Optional all-or-none instruction prefetch on a 16-bit bus.
     * The CPU requests spans of at least three bytes.
     * Accept proven spans without omitted lane side effects.
     * A preview must not publish a transaction. Live spans preserve lane accounting.
     * On false the CPU runs the ordinary reads. No reset, locks, independent
     * waits, or wrapping. */
    lib_bool (*read_prefetch_span)(void *context, lib_u32 address,
        void *destination, lib_u8 bytes, lib_bool observe_only);
} x86_core_soft_cpu_bus_provider;

static inline lib_i32 x86_core_soft_cpu_profile_has_8086_semantics(
    x86_core_base_cpu_profile profile)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_8086 ||
        profile == X86_CORE_BASE_CPU_PROFILE_8088;
}

/* A result is cleared per CPU round; selection fills successful retirement
 * timing and committed event entry adds its separate elapsed subtotal. The
 * decoder-form key is Core-private; the S3 result verifier maps it to the
 * corresponding manifest record without exposing machine storage. */
typedef struct x86_core_soft_cpu_timing_result {
    lib_u64 ticks;
    lib_u32 key_id;
    lib_u32 formula_inputs;
    x86_core_base_cpu_retirement_timing_origin retirement_origin;
    /* Allocation is not a silicon-accuracy claim: an explicit L2 aggregate
     * retains its model origin and cannot establish a physical time axis. */
    lib_u8 source_timing_unallocated;
    lib_u32 form_id;
    x86_core_base_cpu_retirement_repeat_phase repeat_phase;
    /* Entry time is separate from a successfully retired instruction. Zero
     * ticks with nonzero event_ticks is a valid event-only CPU round. */
    lib_u64 event_ticks;
} x86_core_soft_cpu_timing_result;

#define X86_CORE_SOFT_CPU_DEVICE_NAME "Intel 8086+"

/* Transient instruction facts, copied on the serialized CPU execution owner.
 * point.bytes is the existing fetch observation window, not decoded length.
 * No pointer in this value refers to CPU or decoder storage. */
typedef struct x86_core_soft_cpu_instruction_observation {
    x86_core_base_cpu_execution_point point;
    lib_u32 old_eip;
    lib_u32 eax;
    lib_u16 dx;
    lib_u8 cpl;
    lib_bool old_default_size_32;
    lib_bool protected_mode;
    lib_bool virtual_8086_mode;
    lib_bool operand_size_32;
    lib_bool address_size_32;
    lib_bool lock_prefix;
    lib_u8 repeat_prefix;
    /* Target encoding components captured before asynchronous entry; zero
     * when no control target is applicable or its encoding is unavailable. */
    lib_u8 next_lexeme_components;
    /* Mode at instruction entry, before mode-changing or asynchronous entry.
     * Always false for Intel profiles. */
    lib_bool nec_emulation_mode;
} x86_core_soft_cpu_instruction_observation;

/* Callback values are borrowed only for the call; consumers may copy them.
 * A null member disables that observation without constructing its snapshot. */
typedef struct x86_core_soft_cpu_execution_diagnostic_provider {
    void (*record_instruction)(void *context,
        const x86_core_soft_cpu_instruction_observation *observation);
    void (*record_delivered_exception)(void *context,
        const x86_core_base_cpu_fault_snapshot *snapshot);
    void (*record_fault)(void *context,
        const x86_core_base_cpu_fault_snapshot *snapshot);
    /* Only opt out when no consumer reads supplemental retirement formulas. */
    lib_bool omit_retirement_formula_details;
    /* Only opt out when no consumer reads completed retirement observations. */
    lib_bool omit_completed_observation;
} x86_core_soft_cpu_execution_diagnostic_provider;

typedef enum x86_core_soft_cpu_instruction_space {
    X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY,
    X86_CORE_SOFT_CPU_INSTRUCTION_0F,
    X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE,
    X86_CORE_SOFT_CPU_INSTRUCTION_NEC_0F
} x86_core_soft_cpu_instruction_space;

typedef enum x86_core_soft_cpu_external_cycle_phase {
    X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN = 1,
    X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT,
    X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL,
    /* The Core CPU owner issued this named sequential request while the
     * preceding prefetch cycle was still in flight. */
    X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_OVERLAP_DECLARE
} x86_core_soft_cpu_external_cycle_phase;

/* Return this matching COMMIT's extra wait clocks, not its baseline bus
 * duration. Other phases and unmatched COMMIT return zero. CPU records the
 * completed-access fact; the executor remains the sole clock publisher. */
typedef lib_u64 (*x86_core_soft_cpu_external_cycle_provider)(void *context,
    x86_core_soft_cpu_external_cycle_phase phase,
    x86_core_base_cpu_external_cycle_space space, lib_u32 address,
    lib_u8 bytes, lib_u8 write,
    x86_core_base_cpu_memory_access_provenance provenance);

typedef struct x86_core_soft_cpu_instruction_metadata {
    x86_core_base_cpu_profile minimum_cpu;
    x86_core_base_fpu_profile minimum_fpu;
    lib_i32 valid;
} x86_core_soft_cpu_instruction_metadata;

/* A lexical result is intentionally narrower than instruction decoding: it
 * names only the byte-layout components used by 80386 Jcc's `m` timing term.
 * It never validates operands or applies instruction semantics. */
typedef struct x86_core_soft_cpu_instruction_lexeme {
    lib_u8 byte_count;
    lib_u8 component_count;
    lib_u8 available;
} x86_core_soft_cpu_instruction_lexeme;

lib_status x86_core_soft_cpu_create(const x86_core_soft_cpu_bus_provider *bus,
    void *bus_context, x86_core_base_machine_cpu_execution_context **out_context);
void x86_core_soft_cpu_destroy(x86_core_base_machine_cpu_execution_context *context);
/* Quiesce physical outputs before their borrowed board context is destroyed.
 * Idempotent; CPU destruction also performs it for isolated chip owners. */
void x86_core_soft_cpu_execution_finalize(x86_core_base_machine_cpu_execution_context *context);

void x86_core_soft_cpu_execution_request_stop(
    x86_core_base_machine_cpu_execution_context *context);
lib_u8 x86_core_soft_cpu_execution_consume_stop_request(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_execution_request_debug_pause(
    x86_core_base_machine_cpu_execution_context *context);
lib_u8 x86_core_soft_cpu_execution_consume_debug_pause_request(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_execution_request_reset(
    x86_core_base_machine_cpu_execution_context *context);
typedef enum x86_core_soft_cpu_reset_kind {
    X86_CORE_SOFT_CPU_RESET_NONE = 0,
    X86_CORE_SOFT_CPU_RESET_HARD,
    X86_CORE_SOFT_CPU_RESET_SOFT
} x86_core_soft_cpu_reset_kind;

/* Serialized qualified reset requests, not raw pin pulse sampling. HARD has
 * priority over SOFT. Only the selected SL-enhanced SX accepts SRESET. */
lib_status x86_core_soft_cpu_execution_request_soft_reset(
    x86_core_base_machine_cpu_execution_context *context);
x86_core_soft_cpu_reset_kind x86_core_soft_cpu_execution_consume_reset_request(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_execution_request_shutdown(
    x86_core_base_machine_cpu_execution_context *context);
/* Resident architectural shutdown; consuming its board signal does not clear it.
 * Cleared only by processor reset or successful source-qualified NMI entry. */
lib_bool x86_core_soft_cpu_is_shutdown(
    const x86_core_base_machine_cpu_execution_context *context);
lib_u8 x86_core_soft_cpu_execution_consume_shutdown_request(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_state_initialize(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_state_reset(x86_core_base_machine_cpu_execution_context *context);
/* Same reset owner and effects as RESET, except SRESET retains SMBASE. */
lib_status x86_core_soft_cpu_state_soft_reset(x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_capture_state(const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_state *out_state);
lib_u32 x86_core_soft_cpu_linear_pc(const x86_core_base_machine_cpu_execution_context *context);
lib_bool x86_core_soft_cpu_is_halted(const x86_core_base_machine_cpu_execution_context *context);
/* A restarted automatic coprocessor wait did not retire its ESC instruction.
 * The sole Core runner consumes this one execution-round outcome before it
 * publishes any instruction time or retirement observation. */
lib_bool x86_core_soft_cpu_execution_consume_wait_stall(
    x86_core_base_machine_cpu_execution_context *context);
/* Sample architectural TEST at the WAIT/ESC deadline using the guest timeline.
 * This releases the wait or schedules another sample without executing an opcode. */
void x86_core_soft_cpu_execution_advance_wait(
    x86_core_base_machine_cpu_execution_context *context, lib_u64 elapsed_ticks);
/* Owning executor thread: advance only from the existing guest timeline.
 * Unavailable bus or stopped CLK preserves pending write service. This L2
 * timing model never repeats a functional memory/port provider operation.
 * invalidation_cycles counts actual external cycles during pending CPU work,
 * not invalidated lines or alias notifications. Idle advancement passes zero. */
void x86_core_soft_cpu_execution_advance_bus(
    x86_core_base_machine_cpu_execution_context *context, lib_u64 elapsed_ticks,
    lib_bool bus_available, lib_u64 invalidation_cycles);
/* WAIT re-samples an asserted board condition after five clocks.  This is the
 * 8086/80186 manual formula and an explicit L2 control model for later CPUs;
 * a valid result is a Core deadline, never a host sleep or synthetic opcode. */
lib_status x86_core_soft_cpu_execution_wait_poll_ticks(
    const x86_core_base_machine_cpu_execution_context *context, lib_u64 *out_ticks);
/* External NMI mask input gates both admission and delivery. Unmasking does
 * not manufacture an edge; the board refreshes its own pending sources. */
void x86_core_soft_cpu_set_nmi_mask(x86_core_base_machine_cpu_execution_context *context,
    lib_bool masked);
lib_bool x86_core_soft_cpu_nmi_is_masked(const x86_core_base_machine_cpu_execution_context *context);
lib_bool x86_core_soft_cpu_request_nmi(x86_core_base_machine_cpu_execution_context *context);
/* Serialized, qualified SMI level; inactive-to-active latches one request.
 * The board owns pulse/synchronizer timing. Only the selected SX accepts it;
 * a bus without the SMIACT output cannot admit the signal. */
lib_status x86_core_soft_cpu_set_smi(x86_core_base_machine_cpu_execution_context *context,
    lib_bool asserted);
/* Qualified logical levels on the serialized execution owner. Board logic
 * owns pin pulse/synchronizer timing. CLK=true means restarted and PLL stable;
 * clock changes require Stop Grant and STPCLK release requires a stable CLK.
 * NMI/SMI may change while CLK is stopped; other pins must remain stable.
 * No instruction or physical output is issued by these setters. */
lib_status x86_core_soft_cpu_set_stop_clock(x86_core_base_machine_cpu_execution_context *context,
    lib_bool asserted);
lib_status x86_core_soft_cpu_set_clock_running(x86_core_base_machine_cpu_execution_context *context,
    lib_bool running);
lib_status x86_core_soft_cpu_set_flush(x86_core_base_machine_cpu_execution_context *context,
    lib_bool asserted);
lib_status x86_core_soft_cpu_set_nmi(x86_core_base_machine_cpu_execution_context *context,
    lib_bool asserted);
/* A physical system wait, not product pause, HALT or a retired instruction. */
lib_bool x86_core_soft_cpu_is_system_waiting(const x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_execution_context_bind_profiles(
    x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_profile cpu_profile,
    x86_core_base_fpu_profile fpu_profile,
    lib_u8 cpu_80386_cr_mov_ignores_mod,
    x86_core_base_cpu_protected_data_reload_policy protected_data_reload_policy,
    const x86_core_base_cpu_instruction_timing *timing);

lib_i32 x86_core_soft_cpu_read_linear(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, void *out_data, lib_u8 size);
/* Caller serializes debug operations against execution. Machine lifecycle
 * admission belongs to the board; register validation belongs to the CPU. */
lib_status x86_core_soft_cpu_debug_capture_snapshot(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_snapshot_point point,
    x86_core_base_cpu_debug_cpu_snapshot *out_snapshot);
lib_status x86_core_soft_cpu_debug_capture_instruction(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_debug_instruction_observation *out_observation);
lib_status x86_core_soft_cpu_debug_read_register(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_debug_register register_id, lib_u32 *out_value);
/* Register publication is atomic after read-only validation. A physical
 * provider failure during commit retains its accepted write prefix; callers
 * must not replay it. Descriptor effects use the live CPU cache owner. */
lib_status x86_core_soft_cpu_debug_patch_registers(
    x86_core_base_machine_cpu_execution_context *context,
    const x86_core_base_cpu_debug_register_patch *patch);
lib_i32 x86_core_soft_cpu_write_linear(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, const void *in_data, lib_u8 size);
lib_i32 x86_core_soft_cpu_get_code_default_size(
    const x86_core_base_machine_cpu_execution_context *context);
lib_u32 x86_core_soft_cpu_get_code_base(
    const x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_set_watchpoint(x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_watchpoint kind, lib_u32 linear);
void x86_core_soft_cpu_clear_watchpoint(x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_watchpoint kind);
void x86_core_soft_cpu_get_watchpoint(const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_watchpoint kind, lib_u8 *out_enabled,
    lib_u32 *out_linear);

/* Within a refresh this reports live instruction preparation; after successful
 * selection it copies the retained facts across asynchronous entry until
 * refresh/reset. Providers that read those facts keep retention enabled. */
void x86_core_soft_cpu_execution_copy_observation(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_instruction_observation *observation);

void x86_core_soft_cpu_execution_context_bind_diagnostic_provider(
    x86_core_base_machine_cpu_execution_context *context,
    const x86_core_soft_cpu_execution_diagnostic_provider *provider,
    void *provider_context);

void x86_core_soft_cpu_execution_context_bind_fpu(
    x86_core_base_machine_cpu_execution_context *context, x86_core_base_machine_fpu *fpu);

void x86_core_soft_cpu_execution_context_bind_external_cycle_provider(
    x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_external_cycle_provider provider, void *provider_context);

void x86_core_soft_cpu_execution_reserve_prefetch(
    x86_core_base_machine_cpu_execution_context *context);

void x86_core_soft_cpu_execution_advance_prefetch_reservation(
    x86_core_base_machine_cpu_execution_context *context);

/* Serialized out-of-execution code replacement also abandons a partial
 * block's bus lock. Instruction-internal and preview invalidation do not. */
void x86_core_soft_cpu_execution_invalidate_prefetch(
    x86_core_base_machine_cpu_execution_context *context);

/* Owning executor thread, CLK running only. Physical external-write snoop
 * ignores A20M, respects NW and changes only matching cache valid bits, not
 * tags/data. Board logic must not issue EADS while CLK is stopped. */
void x86_core_soft_cpu_signal_cache_write(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_size bytes);

/* A board decode change replaces cached bytes, not a snooped memory write.
 * Discard the old view even with NW set; never execute or advance time. */
void x86_core_soft_cpu_execution_invalidate_memory_view(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 physical, lib_size bytes);

void x86_core_soft_cpu_execution_refresh(
    x86_core_base_machine_cpu_execution_context *context);

lib_u8 x86_core_soft_cpu_execution_consume_instruction_fault_delivery(
    x86_core_base_machine_cpu_execution_context *context);

x86_core_soft_cpu_instruction_metadata x86_core_soft_cpu_instruction_metadata_get(
    x86_core_soft_cpu_instruction_space space, lib_u8 opcode, lib_u8 modrm);

lib_u8 x86_core_soft_cpu_instruction_lexeme_scan(
    const lib_u8 *bytes, lib_u8 available_bytes,
    x86_core_base_cpu_profile profile, lib_u8 code_32,
    x86_core_soft_cpu_instruction_lexeme *out_lexeme);

lib_u8 x86_core_soft_cpu_execution_preview_lexeme(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_instruction_lexeme *out_lexeme);

/* Timing is selected before asynchronous interrupt entry overwrites decode
 * state. Zero ticks means this refresh has no classified retirement. */
x86_core_soft_cpu_timing_result x86_core_soft_cpu_capture_timing(
    const x86_core_base_machine_cpu_execution_context *context);
/* Shared checked accumulation for timing selection and the retained run loop. */
lib_i32 x86_core_soft_cpu_timing_add_ticks(lib_u64 *value,
    lib_u64 delta);
/* Zero means no finite static bound, including SX provider/FIFO latency and
 * V30's unrestricted prefix stream and external waiting.
 * The executor must transport actual completion through its budget owner. */
lib_u64 x86_core_soft_cpu_timing_maximum_ticks(
    x86_core_base_cpu_profile profile,
    const x86_core_base_cpu_instruction_timing *timing);

#ifdef __cplusplus
}
#endif

#endif
