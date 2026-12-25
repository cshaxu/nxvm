/* Copyright 2012-2014 Neko. */

/* VCPUINS implements 8086+ CPU instruction set. */

#ifndef X86_CORE_SOFT_CPU_INSTRUCTIONS_H
#define X86_CORE_SOFT_CPU_INSTRUCTIONS_H

#ifdef __cplusplus
extern "C" {
#endif
#include "lib/types/scalar_interface.h"
#include "x86-core-base/cpu/decode_interface.h"


#define X86_CORE_SOFT_CPU_INSTRUCTION_MEMORY_ACCESS_CAPACITY 512u

#include "x86-core-soft/cpu/cpu.h"
#include "x86-core-soft/fpu/fpu_interface.h"

typedef enum {
    X86_CORE_SOFT_CPU_ARITHTYPE_NULL,
    X86_CORE_SOFT_CPU_ADD8,X86_CORE_SOFT_CPU_ADD16,X86_CORE_SOFT_CPU_ADD32,
    X86_CORE_SOFT_CPU_OR8,X86_CORE_SOFT_CPU_OR16,X86_CORE_SOFT_CPU_OR32,
    X86_CORE_SOFT_CPU_ADC8,X86_CORE_SOFT_CPU_ADC16,X86_CORE_SOFT_CPU_ADC32,
    X86_CORE_SOFT_CPU_SBB8,X86_CORE_SOFT_CPU_SBB16,X86_CORE_SOFT_CPU_SBB32,
    X86_CORE_SOFT_CPU_AND8,X86_CORE_SOFT_CPU_AND16,X86_CORE_SOFT_CPU_AND32,
    X86_CORE_SOFT_CPU_SUB8,X86_CORE_SOFT_CPU_SUB16,X86_CORE_SOFT_CPU_SUB32,
    X86_CORE_SOFT_CPU_XOR8,X86_CORE_SOFT_CPU_XOR16,X86_CORE_SOFT_CPU_XOR32,
    X86_CORE_SOFT_CPU_CMP8,X86_CORE_SOFT_CPU_CMP16,X86_CORE_SOFT_CPU_CMP32,
    X86_CORE_SOFT_CPU_TEST8,X86_CORE_SOFT_CPU_TEST16,X86_CORE_SOFT_CPU_TEST32
} x86_core_soft_cpu_instruction_data_arithtype;

typedef enum {
    X86_CORE_SOFT_CPU_PREFIX_REP_NONE,
    X86_CORE_SOFT_CPU_PREFIX_REP_REPZ,
    X86_CORE_SOFT_CPU_PREFIX_REP_REPZNZ,
    X86_CORE_SOFT_CPU_PREFIX_REP_REPC,
    X86_CORE_SOFT_CPU_PREFIX_REP_REPNC
} x86_core_soft_cpu_instruction_data_prefix_rep;

typedef enum {
    X86_CORE_SOFT_CPU_PREFIX_SREG_NONE,
    X86_CORE_SOFT_CPU_PREFIX_SREG_CS, X86_CORE_SOFT_CPU_PREFIX_SREG_SS,
    X86_CORE_SOFT_CPU_PREFIX_SREG_DS, X86_CORE_SOFT_CPU_PREFIX_SREG_ES,
    X86_CORE_SOFT_CPU_PREFIX_SREG_FS, X86_CORE_SOFT_CPU_PREFIX_SREG_GS
} x86_core_soft_cpu_instruction_data_prefix_sreg;

typedef lib_u8 x86_core_soft_cpu_instruction_data_prefix;

typedef enum {
    X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE,
    X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_INTR,
    X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT
} x86_core_soft_cpu_interrupt_shadow;

typedef enum x86_core_soft_cpu_wait_state {
    X86_CORE_SOFT_CPU_WAIT_STATE_NONE,
    X86_CORE_SOFT_CPU_WAIT_STATE_TEST,
    X86_CORE_SOFT_CPU_WAIT_STATE_ESC_RESTART
} x86_core_soft_cpu_wait_state;

typedef enum x86_core_soft_cpu_nec_emulation_form {
    X86_CORE_SOFT_CPU_NEC_EMULATION_RESERVED, X86_CORE_SOFT_CPU_NEC_EMULATION_NOP, X86_CORE_SOFT_CPU_NEC_EMULATION_MOV,
    X86_CORE_SOFT_CPU_NEC_EMULATION_MVI, X86_CORE_SOFT_CPU_NEC_EMULATION_LXI, X86_CORE_SOFT_CPU_NEC_EMULATION_STAX,
    X86_CORE_SOFT_CPU_NEC_EMULATION_LDAX, X86_CORE_SOFT_CPU_NEC_EMULATION_INX, X86_CORE_SOFT_CPU_NEC_EMULATION_DCX,
    X86_CORE_SOFT_CPU_NEC_EMULATION_DAD, X86_CORE_SOFT_CPU_NEC_EMULATION_INR, X86_CORE_SOFT_CPU_NEC_EMULATION_DCR,
    X86_CORE_SOFT_CPU_NEC_EMULATION_ALU, X86_CORE_SOFT_CPU_NEC_EMULATION_ALUI, X86_CORE_SOFT_CPU_NEC_EMULATION_ROTATE,
    X86_CORE_SOFT_CPU_NEC_EMULATION_DAA, X86_CORE_SOFT_CPU_NEC_EMULATION_CMA, X86_CORE_SOFT_CPU_NEC_EMULATION_STC,
    X86_CORE_SOFT_CPU_NEC_EMULATION_CMC, X86_CORE_SOFT_CPU_NEC_EMULATION_SHLD, X86_CORE_SOFT_CPU_NEC_EMULATION_LHLD,
    X86_CORE_SOFT_CPU_NEC_EMULATION_STA, X86_CORE_SOFT_CPU_NEC_EMULATION_LDA, X86_CORE_SOFT_CPU_NEC_EMULATION_JUMP,
    X86_CORE_SOFT_CPU_NEC_EMULATION_CALL, X86_CORE_SOFT_CPU_NEC_EMULATION_RETURN, X86_CORE_SOFT_CPU_NEC_EMULATION_RST,
    X86_CORE_SOFT_CPU_NEC_EMULATION_PUSH, X86_CORE_SOFT_CPU_NEC_EMULATION_POP, X86_CORE_SOFT_CPU_NEC_EMULATION_XTHL,
    X86_CORE_SOFT_CPU_NEC_EMULATION_PCHL, X86_CORE_SOFT_CPU_NEC_EMULATION_XCHG, X86_CORE_SOFT_CPU_NEC_EMULATION_SPHL,
    X86_CORE_SOFT_CPU_NEC_EMULATION_HLT, X86_CORE_SOFT_CPU_NEC_EMULATION_EI, X86_CORE_SOFT_CPU_NEC_EMULATION_DI,
    X86_CORE_SOFT_CPU_NEC_EMULATION_PORT, X86_CORE_SOFT_CPU_NEC_EMULATION_ESCAPE
} x86_core_soft_cpu_nec_emulation_form;

x86_core_soft_cpu_nec_emulation_form x86_core_soft_cpu_emulation_form(lib_u8 opcode);
lib_bool x86_core_soft_cpu_emulation_condition(lib_u32 flags, lib_u8 condition);

/* Architectural masks only: provider/internal failures are not fault pairs. */
static inline lib_bool x86_core_soft_cpu_exception_requires_double_fault(
    x86_core_base_cpu_profile profile, lib_u32 first, lib_u32 second)
{
    const lib_u32 contributory = X86_CORE_BASE_VCPUINS_EXCEPT_DE | X86_CORE_BASE_VCPUINS_EXCEPT_TS |
        X86_CORE_BASE_VCPUINS_EXCEPT_NP | X86_CORE_BASE_VCPUINS_EXCEPT_SS | X86_CORE_BASE_VCPUINS_EXCEPT_GP;
    const lib_u32 later_contributory = contributory | X86_CORE_BASE_VCPUINS_EXCEPT_09;

    if (!x86_core_soft_cpu_profile_has_protected_architecture(profile)) return LIB_FALSE;
    if (profile == X86_CORE_BASE_CPU_PROFILE_80286)
        return (first & contributory) != 0u;
    return ((first & later_contributory) != 0u &&
            (second & later_contributory) != 0u) ||
        (first == X86_CORE_BASE_VCPUINS_EXCEPT_PF &&
            ((second & later_contributory) != 0u || second == X86_CORE_BASE_VCPUINS_EXCEPT_PF));
}

typedef struct {
    x86_core_soft_cpu_data_sreg *rsreg;
    lib_u32 offset;
} x86_core_soft_cpu_instruction_data_logical;

typedef struct {
    lib_bool flagWrite;
    lib_u8 byte;
    lib_u32 linear;
} x86_core_soft_cpu_instruction_data_memory;

/* Per-instruction access observations saved across nested entries. */
typedef struct x86_core_soft_cpu_access_timing {
    lib_u32 data_misses;
    lib_u32 missed_reads; /* Completed DATA reads with a physical miss. */
    lib_u32 descriptor_misses;
    lib_u32 missed_descriptors;
    lib_u32 idt_misses;
    lib_u32 pair_misses;
    lib_u32 tss_field_misses;
    lib_u32 missed_tss_fields;
    lib_u32 locked_reads;
    lib_u32 table_misses;
    lib_u32 unaligned_accesses;
    lib_u32 tlb_updates;
    /* Completed walks indexed by attempted A/D updates (zero to two).
     * Writes retain the accepted prefix of failed walks. */
    lib_u32 tlb_walks[3];
    lib_u8 unaccessed_descriptors, task_gate_miss_mask;
    lib_u64 bus_wait_ticks, bus_stall_ticks, bus_service_ticks, bus_invalidation_ticks;
} x86_core_soft_cpu_access_timing;

typedef struct {
    /* prefixes */
    x86_core_soft_cpu_instruction_data_prefix_rep  prefix_rep;
    x86_core_soft_cpu_instruction_data_prefix      prefix_oprsize;
    x86_core_soft_cpu_instruction_data_prefix      prefix_addrsize;
    /* Actual NEC prefix bytes may exceed the bounded diagnostic capture. */
    lib_u32 nec_prefix_bytes;
    lib_u8 nec_opcode, nec_suffix, nec_modrm, nec_repeat_opcode;
    lib_bool nec_lock_prefix;
    x86_core_soft_cpu_data_sreg *roverds, *roverss, *rmovsreg;

    /* execution control */
    lib_u8 flagInsLoop;

    /* memory management */
    x86_core_soft_cpu_instruction_data_logical mrm;
    lib_uptr rrm, rr;
    lib_u64 crm, cr, cimm;
    lib_u8 flagMem; /* if rm is in memory */
    lib_u8 flagLock;
    /* Selected-SX decode facts, reset with this instruction record. */
    lib_u8 timing_ea_base_mask;
    lib_bool timing_ea_indexed;
    lib_bool timing_ea_displacement;
    lib_bool timing_immediate;
    lib_u8 timing_transfer_type;
    lib_u8 timing_transfer_parameters;
    lib_bool timing_invlpg_hit;
    /* Actual destination identity and one adjacent instruction, not value deltas. */
    lib_u8 timing_gpr_writes;
    lib_u8 timing_previous_gpr_writes;
    lib_u16 timing_previous_opcode;
    lib_bool timing_stack_access;
    /* Accepted fetch service: SX2-1 burst or V30 four-clock serialized cycles.
     * Configured external waits remain outside this baseline. */
    lib_u32 timing_fetch_bus_ticks;
    lib_u64 timing_external_wait_ticks;
    lib_bool timing_external_wait_overflow;
    /* Accepted service, excluding Core waits: physical transfers and V30
     * completed prefix decode. Allocation prevents nested failure double charge.
     * Successful nominal rows already contain operand/decode work. Not a clock. */
    lib_u64 timing_transfer_ticks;
    lib_u64 timing_entry_transfer_ticks;
    lib_bool timing_cache_used;
    lib_u32 timing_repeat_previous_misses;
    x86_core_soft_cpu_access_timing access_timing;
    lib_bool memory_lock_active; /* Actual LOCK signal, not lexical prefix. */
    lib_u8 source_lsl_granularity_valid;
    lib_u8 source_lsl_page_granular;

    /* arithmetic operands */
    lib_u64 opr1, opr2, result;
    lib_u32 bit;
    x86_core_soft_cpu_instruction_data_arithtype type;
    lib_u32 udf; /* undefined eflags bits */

    /* exception handler */
    lib_u32 except, excode;

    /* debugger */
    lib_u32 linear;
    lib_u8 flagWR, flagWW, flagWE;
    lib_u32 wrLinear, wwLinear, weLinear;
    lib_u8 watch_hit;
    lib_u8 watch_kind;
    lib_u32 watch_address;

    /* CPU retirement observation */
    lib_u8 flagIgnore;
    lib_u16 msize;
    lib_u8 oplen;
    lib_u8 opcodes[15];
    lib_u16 reccs;
    lib_u32 receip;
    x86_core_soft_cpu_registers oldcpu;
    /* ENTER accepts an 80186 lexical level up to 255 and performs at most 510
     * recorded stack accesses. This is executor bookkeeping for CPU debug
     * breakpoints, not the copied debugger-observation limit. */
    x86_core_soft_cpu_instruction_data_memory mem[X86_CORE_SOFT_CPU_INSTRUCTION_MEMORY_ACCESS_CAPACITY];
    lib_u64 memory_values[X86_CORE_BASE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY];
} x86_core_soft_cpu_instruction_data;

typedef struct x86_core_soft_cpu_instruction x86_core_soft_cpu_instruction;

struct x86_core_soft_cpu_instruction {
    x86_core_soft_cpu_instruction_data data;
    lib_bool dispatch_initialized;
    lib_bool dispatch_v30;
};

#define X86_CORE_SOFT_CPU_TLB_SETS 8u
#define X86_CORE_SOFT_CPU_TLB_WAYS 4u
#define X86_CORE_SOFT_CPU_CACHE_SETS 128u
#define X86_CORE_SOFT_CPU_CACHE_WAYS 4u
#define X86_CORE_SOFT_CPU_CACHE_LINE_DWORDS 4u
#define X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY 4u

typedef struct x86_core_soft_cpu_write_buffer {
    lib_u64 ticks;
    lib_bool cache_hit;
} x86_core_soft_cpu_write_buffer;

typedef struct x86_core_soft_cpu_bus_timing {
    x86_core_soft_cpu_write_buffer writes[X86_CORE_SOFT_CPU_WRITE_BUFFER_CAPACITY];
    /* Predicted service already consumed by the atomic execution owner. */
    lib_u64 service_credit;
    lib_u8 head;
    lib_u8 count;
    lib_bool write_active;
    lib_bool invalid;
} x86_core_soft_cpu_bus_timing;

typedef struct x86_core_soft_cpu_cache_line {
    lib_u32 tag;
    lib_u32 data[X86_CORE_SOFT_CPU_CACHE_LINE_DWORDS];
} x86_core_soft_cpu_cache_line;

typedef struct x86_core_soft_cpu_tlb_entry {
    lib_u32 linear;
    lib_u32 physical;
    lib_u32 attributes;
    lib_bool valid;
} x86_core_soft_cpu_tlb_entry;

/* One composition-owned executor context names the existing CPU and decoder. */
struct x86_core_base_machine_cpu_execution_context {
    x86_core_soft_cpu_registers *cpu;
    x86_core_soft_cpu_instruction *instructions;
    x86_core_base_cpu_instruction_timing instruction_timing;
    x86_core_soft_cpu_timing_result timing_result;
    /* Completed facts survive asynchronous decoder reuse until the next round. */
    x86_core_soft_cpu_instruction_observation completed_observation;
    lib_bool completed_observation_valid;
    lib_bool source_repeat_active;
    lib_u16 source_repeat_cs;
    lib_u32 source_repeat_eip;
    lib_u8 source_repeat_opcode;
    lib_u8 source_repeat_prefix;
    lib_u8 source_repeat_operand_size;
    lib_u8 source_repeat_address_size;
    /* Selected-SX identity includes segment/redundant prefixes, not a second
     * repeat lifecycle. Older profiles retain their existing identity. */
    lib_u8 source_repeat_byte_count;
    lib_u8 source_repeat_bytes[15];
    /* V30 continuation uses effective decode facts, not a bounded byte dump. */
    lib_u32 source_repeat_nec_prefix_bytes;
    x86_core_soft_cpu_data_sreg *source_repeat_nec_segment;
    lib_bool source_repeat_nec_lock_prefix;
    lib_u32 source_repeat_data_misses;
    x86_core_soft_cpu_bus_timing bus_timing;
    lib_bool timing_bus_active;
    const x86_core_soft_cpu_bus_provider *bus;
    void *bus_context;
    const x86_core_soft_cpu_execution_diagnostic_provider *diagnostic_provider;
    void *diagnostic_context;
    x86_core_soft_cpu_external_cycle_provider external_cycle_provider;
    void *external_cycle_context;
    lib_u8 stop_requested;
    lib_u8 debug_pause_requested;
    x86_core_soft_cpu_reset_kind reset_requested;
    lib_u32 smbase;
    lib_bool smm_active;
    lib_bool smi_asserted;
    lib_bool smi_pending;
    x86_core_base_cpu_special_cycle special_cycle;
    lib_bool stop_clock_asserted;
    lib_bool stop_granted;
    lib_bool clock_running;
    lib_bool flush_asserted;
    lib_bool flush_pending;
    lib_bool nmi_asserted;
    lib_bool io_restart_valid;
    lib_u32 io_restart_eip;
    lib_u32 io_restart_esi;
    lib_u32 io_restart_ecx;
    lib_u32 io_restart_edi;
    lib_u8 shutdown_requested;
    /* Resident chip state is independent of the consumable board signal. */
    enum { CPU_SHUTDOWN_NONE, CPU_SHUTDOWN_WAITING,
        CPU_SHUTDOWN_RESET_ONLY, CPU_SHUTDOWN_SMM } shutdown_state;
    /* Delivery without retirement: a synchronous fault or interrupt waking an
     * already halted CPU preserves entry but publishes no instruction tick. */
    lib_u8 instruction_in_progress;
    lib_u8 instruction_fault_delivered;
    /* A committed NEC software entry wins this refresh's arbitration only. */
    lib_bool instruction_software_entry;
    /* REP compare faults restore entry flags, not the last iteration's result. */
    lib_bool repeat_compare_flags_valid;
    lib_u32 repeat_compare_flags;
    /* A 286 automatic ESC wait restores the unretired ESC and sleeps until
     * TEST/BUSY releases. This is distinct from an already retired WAIT or
     * HLT instruction. */
    lib_bool instruction_wait_stall;
    x86_core_soft_cpu_wait_state wait_state;
    lib_u64 wait_poll_remaining_ticks;
    lib_bool instruction_task_switched;
    x86_core_soft_cpu_interrupt_shadow interrupt_shadow;
    lib_bool debug_segment_shadow_before;
    lib_bool nmi_in_service;
    lib_bool nmi_masked;
    lib_bool nmi_pending;
    /* Private CPU-execution state for post-instruction 80386 debug traps. */
    lib_u8 debug_trap_pending;
    lib_u8 debug_tf_before;
    lib_u8 debug_rf_before;
    lib_u32 debug_trap_cause;
    /* A temporary CPU-owned lexical fetch may validate bytes without any
     * architectural, transaction, trace, or diagnostic publication. */
    lib_u8 preview_mode;
    /* Lexical preview borrows its execution owner only for cache/TLB reads. */
    const x86_core_base_machine_cpu_execution_context *preview_memory_source;
    /* NEC hardware permits MD restoration only between BRKEM and RETEM. */
    lib_bool nec_md_write_enabled;
    x86_core_soft_cpu_registers instruction_task_checkpoint;
    x86_core_base_cpu_profile primary_opcode_profile;
    lib_bool primary_opcode_traits_valid;
    lib_u8 primary_opcode_traits[256];
    x86_core_soft_cpu_tlb_entry tlb[X86_CORE_SOFT_CPU_TLB_SETS][X86_CORE_SOFT_CPU_TLB_WAYS];
    lib_u8 tlb_lru[X86_CORE_SOFT_CPU_TLB_SETS];
    x86_core_soft_cpu_cache_line cache[X86_CORE_SOFT_CPU_CACHE_SETS][X86_CORE_SOFT_CPU_CACHE_WAYS];
    lib_u8 cache_valid[X86_CORE_SOFT_CPU_CACHE_SETS]; /* Bit per way, in TR4 order. */
    lib_u8 cache_lru[X86_CORE_SOFT_CPU_CACHE_SETS];
    lib_u32 cache_fill[X86_CORE_SOFT_CPU_CACHE_LINE_DWORDS];
    lib_u32 cache_read[X86_CORE_SOFT_CPU_CACHE_LINE_DWORDS];
    x86_core_base_cpu_memory_access_provenance memory_access_provenance;
    lib_u32 prefetch_linear;
    lib_u32 prefetch_expected_linear;
    lib_u8 prefetch_bytes[15];
    lib_u8 prefetch_count;
    lib_u8 prefetch_capacity;
    lib_u8 prefetch_valid;
    lib_u8 prefetch_expected_valid;
    lib_u8 prefetch_reservation_valid;
    lib_u32 prefetch_reservation_linear;
    lib_u8 prefetch_reservation_count;
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile fpu_profile;
    lib_u8 cpu_80386_cr_mov_ignores_mod;
    x86_core_base_cpu_protected_data_reload_policy protected_data_reload_policy;
    x86_core_base_machine_fpu *fpu;
};

/* An explicit UMOV operand selects the ordinary bus while instruction
 * bytes and other accesses in the same handler use management space. */
#define X86_CORE_SOFT_CPU_AMD_SMM_NORMAL_DATA ((x86_core_base_cpu_memory_access_provenance)0x40u)

static inline x86_core_base_cpu_memory_access_provenance x86_core_soft_cpu_effective_memory_provenance(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    if (!context->smm_active || context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_AM386SXLV)
        return provenance;
    return provenance == X86_CORE_SOFT_CPU_AMD_SMM_NORMAL_DATA ? X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA :
        provenance | X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM;
}

void x86_core_soft_cpu_execution_context_initialize(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_registers *cpu,
    x86_core_soft_cpu_instruction *instructions, const x86_core_soft_cpu_bus_provider *bus,
    void *bus_context);
lib_u8 x86_core_soft_cpu_execution_load_segment(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg,
    lib_u16 selector);
lib_u8 x86_core_soft_cpu_execution_read_linear(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 linear,
    lib_uptr rdata, lib_u8 byte);
lib_u8 x86_core_soft_cpu_execution_write_linear(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 linear,
    lib_uptr rdata, lib_u8 byte);
void x86_core_soft_cpu_execution_reset(
    x86_core_base_machine_cpu_execution_context *context);
void x86_core_soft_cpu_execution_invalidate_tlb(
    x86_core_base_machine_cpu_execution_context *context);
static inline lib_bool x86_core_soft_cpu_instruction_is_prefix(lib_u8 opcode, x86_core_base_cpu_profile profile)
{
    return x86_core_base_cpu_decode_prefix(opcode, x86_core_soft_cpu_profile_has_32bit_architecture(profile),
        profile == X86_CORE_BASE_CPU_PROFILE_V30);
}
lib_u32 x86_core_soft_cpu_instruction_prefix_count(
    const x86_core_base_machine_cpu_execution_context *context, const x86_core_soft_cpu_instruction_data *data);
lib_bool x86_core_soft_cpu_instruction_has_lock_prefix(const x86_core_soft_cpu_instruction_data *data,
    lib_u32 prefixes);
void x86_core_soft_cpu_bus_complete_memory_lock(x86_core_base_machine_cpu_execution_context *context,
    lib_bool commit);
/* One repeat identity/phase owner for CPU-local nominal evaluators. Intel
 * callers pass the decoded prefix count; V30 keeps its NEC prefix identity. */
void x86_core_soft_cpu_source_timing_record_repeat(
    x86_core_base_machine_cpu_execution_context *context, const x86_core_soft_cpu_instruction_data *data,
    lib_u32 prefixes);


#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
