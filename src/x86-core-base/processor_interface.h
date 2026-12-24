#ifndef X86_CORE_BASE_PROCESSOR_INTERFACE_H
#define X86_CORE_BASE_PROCESSOR_INTERFACE_H
#include "lib/types/scalar_interface.h"
#include "x86-core-base/sx_image_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Processor configuration and copied observations. No execution context,
 * instruction decoder or software bus callbacks cross this boundary. */
typedef struct x86_core_base_cpu_entry_plan_state {
    lib_u16 cs;
    lib_u16 ds;
    lib_u16 es;
    lib_u16 ss;
    lib_u16 ip;
    lib_u16 sp;
    lib_u32 eax;
    lib_u32 ebx;
    lib_u32 ecx;
    lib_u32 edx;
    lib_u32 esi;
    lib_u32 edi;
    lib_u32 ebp;
    lib_u32 eflags;
} x86_core_base_cpu_entry_plan_state;

/* Am386SXLV L2 save image. The two transfer ranges exclude the hole
 * between ES.limit and CR2. Transfer words in ascending physical order. */
enum {
    X86_CORE_BASE_SXLV_SAVE_BASE = 0x60000u,
    X86_CORE_BASE_SXLV_BYTES = 0x128u,
    X86_CORE_BASE_SXLV_DWORDS = X86_CORE_BASE_SXLV_BYTES / 4u,
    X86_CORE_BASE_SXLV_SELECTORS = 0x34u / 4u,
    X86_CORE_BASE_SXLV_IDTR = 0x64u / 4u,
    X86_CORE_BASE_SXLV_GDTR = 0x70u / 4u,
    X86_CORE_BASE_SXLV_EXTENDED = 0x100u / 4u,
    X86_CORE_BASE_SXLV_PENDING = 0x118u / 4u,
    X86_CORE_BASE_SXLV_DEBUG = 0x11cu / 4u,
    X86_CORE_BASE_SXLV_RESTART = 0x124u / 4u
};

static inline lib_u16 x86_core_base_sxlv_next_word(lib_u16 offset)
{
    return offset == 0xcau ? 0x100u : offset + 2u;
}

/* TR, LDTR, GS, FS, DS, SS, CS, ES. Each record holds shifted
 * attributes, base and expanded limit, in that order. */
static inline lib_u32 *x86_core_base_sxlv_descriptor(lib_u32 *image, lib_u8 index)
{
    static const lib_u8 offsets[] = {0x54u, 0x78u, 0x84u, 0x90u,
        0x9cu, 0xa8u, 0xb4u, 0xc0u};
    return image + offsets[index] / 4u;
}

/* An external-cycle address is only comparable within its named CPU space.
 * This is shared by profile configuration and the Core CPU lifecycle. */
typedef enum x86_core_base_cpu_external_cycle_space {
    X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY = 0,
    X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT
} x86_core_base_cpu_external_cycle_space;

typedef enum x86_core_base_cpu_profile {
    X86_CORE_BASE_CPU_PROFILE_DEFAULT = 0,
    X86_CORE_BASE_CPU_PROFILE_8086,
    X86_CORE_BASE_CPU_PROFILE_8088,
    X86_CORE_BASE_CPU_PROFILE_80186,
    X86_CORE_BASE_CPU_PROFILE_80286,
    X86_CORE_BASE_CPU_PROFILE_80386,
    /* Selected embedded SX model: CPUID 042Bh, VME/SMM, no integrated FPU. */
    X86_CORE_BASE_CPU_PROFILE_80486SX,
    /* Native CPU work is incremental; Machine admission requires qualification. */
    X86_CORE_BASE_CPU_PROFILE_V30,
    /* Am386SXLV ordinary execution. Management mode is separately qualified. */
    X86_CORE_BASE_CPU_PROFILE_AM386SXLV
} x86_core_base_cpu_profile;

/* Strict protected-mode descriptor loading is the architectural default.
 * Optional L2 modes admit only all-zero descriptor data reloads.  The first
 * reuses an existing matching visible cache; the second additionally uses
 * ordinary real-address data attributes when no such cache exists.  Neither
 * mode changes code, stack, nonzero descriptor, system or privilege rules. */
typedef enum x86_core_base_cpu_protected_data_reload_policy {
    X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT = 0,
    X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE,
    X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS
} x86_core_base_cpu_protected_data_reload_policy;

/* CPU provenance is independent of the board's physical address decoder. */
typedef enum x86_core_base_cpu_memory_access_provenance {
    X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA = 0,
    X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH,
    X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH,
    X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ,
    X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE,
    /* OR with the access kind for a cycle in the separate SMIADS space. */
    X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM = 0x80
} x86_core_base_cpu_memory_access_provenance;

typedef enum x86_core_base_cpu_cache_operation {
    X86_CORE_BASE_CPU_CACHE_WRITEBACK = 0,
    X86_CORE_BASE_CPU_CACHE_FLUSH
} x86_core_base_cpu_cache_operation;

typedef enum x86_core_base_cpu_special_cycle {
    X86_CORE_BASE_CPU_SPECIAL_NONE = 0,
    X86_CORE_BASE_CPU_SPECIAL_HALT,
    X86_CORE_BASE_CPU_SPECIAL_SHUTDOWN,
    X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT
} x86_core_base_cpu_special_cycle;

/* L2 SX nonburst service and the upper end of 10--20 CLK on release.
 * 273021-001 sections 10.3.1, 10.3.11 and 9.6.4.2. */
enum {
    X86_CORE_BASE_CPU_SPECIAL_SERVICE_TICKS = 2u,
    X86_CORE_BASE_CPU_STOP_RELEASE_TICKS = 20u
};

/* Level 2 costs are relative to one completed executor refresh. Zero keeps the
 * legacy ticks_per_instruction base and disables the corresponding surcharge. */
typedef struct x86_core_base_cpu_instruction_timing {
    lib_u32 base_ticks;
    lib_u32 prefix_surcharge;
    lib_u32 taken_branch_surcharge;
    lib_u32 data_memory_surcharge;
    lib_u32 io_surcharge;
    lib_u32 rep_iteration_surcharge;
} x86_core_base_cpu_instruction_timing;

typedef enum x86_core_base_cpu_retirement_timing_origin {
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_UNATTRIBUTED = 0,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_STRING_IO,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80386_DYNAMIC_MULTIPLY,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_DYNAMIC_ARITHMETIC,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80386_SECONDARY,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80386_PRIVILEGED,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_PRIMARY,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_CONTROL_STACK,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80186_FALLBACK,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80286_FALLBACK,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80386_FALLBACK,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_COMPATIBILITY,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_CONTROL_MODEL,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_80486_SOURCE,
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_L2_80486_MODEL,
    /* NEC section 12 prefetched, zero-wait subtotal, not complete elapsed time. */
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_NOMINAL_SOURCE,
    /* Compatibility aggregate based on8080AF, not measured V30 clocks. */
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_EMULATION_L2,
    /* Nominal plus accepted serialized fetch; Core adds configured waits. */
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_ELAPSED_L2
} x86_core_base_cpu_retirement_timing_origin;

typedef enum x86_core_base_cpu_retirement_repeat_phase {
    X86_CORE_BASE_CPU_RETIREMENT_REPEAT_NONE = 0,
    X86_CORE_BASE_CPU_RETIREMENT_REPEAT_PRIMITIVE,
    X86_CORE_BASE_CPU_RETIREMENT_REPEAT_ZERO_COUNT,
    X86_CORE_BASE_CPU_RETIREMENT_REPEAT_FIRST,
    X86_CORE_BASE_CPU_RETIREMENT_REPEAT_CONTINUATION
} x86_core_base_cpu_retirement_repeat_phase;

/* The timing form is an opaque Core-owned identifier. A classified path
 * without a ledger lookup intentionally reports this sentinel. */
#define X86_CORE_BASE_CPU_RETIREMENT_SOURCE_FORM_UNATTRIBUTED ((lib_u32)-1)

#define X86_CORE_BASE_CPU_TIMING_INPUT_MODRM      (1u << 0)
#define X86_CORE_BASE_CPU_TIMING_INPUT_CONTROL    (1u << 1)
#define X86_CORE_BASE_CPU_TIMING_INPUT_REPEAT     (1u << 2)
#define X86_CORE_BASE_CPU_TIMING_INPUT_MODE       (1u << 3)
#define X86_CORE_BASE_CPU_TIMING_INPUT_SIZE       (1u << 4)
#define X86_CORE_BASE_CPU_TIMING_INPUT_LOCK       (1u << 5)
#define X86_CORE_BASE_CPU_TIMING_INPUT_EFFECTIVE_ADDRESS (1u << 6)
#define X86_CORE_BASE_CPU_TIMING_INPUT_SEGMENT_OVERRIDE (1u << 7)
#define X86_CORE_BASE_CPU_TIMING_INPUT_ODD_WORD   (1u << 8)
#define X86_CORE_BASE_CPU_TIMING_INPUT_REPEAT_PHASE (1u << 9)
#define X86_CORE_BASE_CPU_TIMING_INPUT_GROUP3_OPERAND (1u << 10)
#define X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH     (1u << 11)
#define X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH_TAKEN (1u << 12)
/* Actual SX timing participation, not hardware accuracy or eligibility. */
#define X86_CORE_BASE_CPU_TIMING_INPUT_CACHE      (1u << 13)
#define X86_CORE_BASE_CPU_TIMING_INPUT_FETCH      (1u << 14)
#define X86_CORE_BASE_CPU_TIMING_INPUT_MEMORY     (1u << 15)
#define X86_CORE_BASE_CPU_TIMING_INPUT_TRANSLATION (1u << 16)
#define X86_CORE_BASE_CPU_TIMING_INPUT_DECODE     (1u << 17)
#define X86_CORE_BASE_CPU_TIMING_INPUT_BUS        (1u << 18)

const char *x86_core_base_cpu_profile_name(x86_core_base_cpu_profile profile);

typedef struct x86_core_base_cpu_state {
    lib_u16 cs;
    lib_u32 cs_base;
    lib_u32 eip;
    lib_u32 eflags;
    lib_u8 halted;
} x86_core_base_cpu_state;

#define X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY 32u
#define X86_CORE_BASE_CPU_DIAGNOSTIC_BYTES 15u

typedef struct x86_core_base_cpu_execution_point {
    lib_u16 cs;
    lib_u32 cs_base;
    lib_u32 eip;
    lib_u32 linear_pc;
    lib_u8 bytes[X86_CORE_BASE_CPU_DIAGNOSTIC_BYTES];
    lib_u8 byte_count;
} x86_core_base_cpu_execution_point;

/* Bit masks reported by CPU fault snapshots, including non-deliverable stops. */
#define X86_CORE_BASE_VCPUINS_EXCEPT_DE  0x00000001 /* 00 - fault: divide error */
#define X86_CORE_BASE_VCPUINS_EXCEPT_DB  0x00000002 /* 01 - trap/fault: debug exception */
#define X86_CORE_BASE_VCPUINS_EXCEPT_NMI 0x00000004 /* 02 - n/a:   non-maskable interrupt */
#define X86_CORE_BASE_VCPUINS_EXCEPT_BP  0x00000008 /* 03 - trap:  break point */
#define X86_CORE_BASE_VCPUINS_EXCEPT_OF  0x00000010 /* 04 - trap:  overflow exception */
#define X86_CORE_BASE_VCPUINS_EXCEPT_BR  0x00000020 /* 05 - fault: boundary check fail */
#define X86_CORE_BASE_VCPUINS_EXCEPT_UD  0x00000040 /* 06 - fault: invalid opcode */
#define X86_CORE_BASE_VCPUINS_EXCEPT_NM  0x00000080 /* 07 - fault: coprocessor not available */
#define X86_CORE_BASE_VCPUINS_EXCEPT_DF  0x00000100 /* 08 - double fault abort */
#define X86_CORE_BASE_VCPUINS_EXCEPT_09  0x00000200 /* 09 - protected coprocessor segment-overrun abort */
#define X86_CORE_BASE_VCPUINS_EXCEPT_TS  0x00000400 /* 10 - fault: task state segment fail */
#define X86_CORE_BASE_VCPUINS_EXCEPT_NP  0x00000800 /* 11 - fault: segment not present */
#define X86_CORE_BASE_VCPUINS_EXCEPT_SS  0x00001000 /* 12 - fault: stack segment fault */
#define X86_CORE_BASE_VCPUINS_EXCEPT_GP  0x00002000 /* 13 - fault: general protection */
#define X86_CORE_BASE_VCPUINS_EXCEPT_PF  0x00004000 /* 14 - fault: page fault */
#define X86_CORE_BASE_VCPUINS_EXCEPT_15  0x00008000 /* 15 - n/a:   reserved */
#define X86_CORE_BASE_VCPUINS_EXCEPT_MF  0x00010000 /* 16 - fault: x87 fpu floating point error */
#define X86_CORE_BASE_VCPUINS_EXCEPT_AC  0x00020000 /* 17 - fault: alignment check */

#define X86_CORE_BASE_VCPUINS_EXCEPT_FPU_UNSUPPORTED 0x40000000 /* internal FPU model stop */

/* 80386 real-address stack-limit wrap is an architectural shutdown, not an
 * interrupt-deliverable exception. */
#define X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN 0x20000000

#define X86_CORE_BASE_VCPUINS_EXCEPT_CE  0x80000000 /* 31 - internal case error */

typedef struct x86_core_base_cpu_fault_snapshot {
    lib_i32 valid;
    lib_u32 exception_mask;
    lib_u32 exception_code;
    x86_core_base_cpu_execution_point point;
    lib_u32 eax;
    lib_u32 ebx;
    lib_u32 ecx;
    lib_u32 edx;
    lib_u32 cr2;
    lib_u32 esp;
    lib_u16 ss;
    lib_u32 ss_base;
    lib_u32 ebp;
    lib_u32 esi;
    lib_u32 edi;
    lib_u32 eflags;
} x86_core_base_cpu_fault_snapshot;

typedef struct x86_core_base_cpu_diagnostic {
    x86_core_base_cpu_fault_snapshot first_fault;
    x86_core_base_cpu_fault_snapshot first_delivered_exception;
    x86_core_base_cpu_fault_snapshot last_delivered_exception;
    lib_u32 delivered_exception_count;
    x86_core_base_cpu_execution_point recent[X86_CORE_BASE_CPU_DIAGNOSTIC_WINDOW_CAPACITY];
    lib_size recent_count;
} x86_core_base_cpu_diagnostic;

#define X86_CORE_BASE_CPU_DEBUG_INSTRUCTION_BYTES 15u
#define X86_CORE_BASE_VCPU_CR0_PE 0x00000001
#define X86_CORE_BASE_VCPU_CR0_MP 0x00000002
#define X86_CORE_BASE_VCPU_CR0_EM 0x00000004
#define X86_CORE_BASE_VCPU_CR0_TS 0x00000008
#define X86_CORE_BASE_VCPU_CR0_ET 0x00000010
#define X86_CORE_BASE_VCPU_CR0_NE 0x00000020u
#define X86_CORE_BASE_VCPU_CR0_WP 0x00010000u
#define X86_CORE_BASE_VCPU_CR0_AM 0x00040000u
#define X86_CORE_BASE_VCPU_CR0_NW 0x20000000u
#define X86_CORE_BASE_VCPU_CR0_CD 0x40000000u
#define X86_CORE_BASE_VCPU_CR0_PG 0x80000000
#define X86_CORE_BASE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY 32u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_CF 0x00000001u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_PF 0x00000004u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_AF 0x00000010u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_ZF 0x00000040u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_SF 0x00000080u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_TF 0x00000100u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_IF 0x00000200u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_DF 0x00000400u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_OF 0x00000800u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_NT 0x00004000u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_RF 0x00010000u
#define X86_CORE_BASE_CPU_DEBUG_EFLAGS_VM 0x00020000u

typedef enum x86_core_base_cpu_watchpoint {
    X86_CORE_BASE_CPU_WATCH_READ,
    X86_CORE_BASE_CPU_WATCH_WRITE,
    X86_CORE_BASE_CPU_WATCH_EXECUTE
} x86_core_base_cpu_watchpoint;

typedef enum x86_core_base_cpu_debug_watch_kind {
    X86_CORE_BASE_CPU_DEBUG_WATCH_READ,
    X86_CORE_BASE_CPU_DEBUG_WATCH_WRITE,
    X86_CORE_BASE_CPU_DEBUG_WATCH_EXECUTE
} x86_core_base_cpu_debug_watch_kind;

typedef struct x86_core_base_cpu_debug_memory_access {
    lib_i32 write;
    lib_u32 linear;
    lib_u8 bytes;
    lib_u64 data;
} x86_core_base_cpu_debug_memory_access;

typedef struct x86_core_base_cpu_debug_segment_snapshot {
    lib_u16 selector;
    lib_u32 base;
    lib_u32 limit;
    lib_u8 dpl;
    lib_u8 type;
    lib_u8 accessed;
    lib_u8 executable;
    lib_u8 conform;
    lib_u8 readable;
    lib_u8 defsize;
    lib_u8 big;
    lib_u8 expdown;
    lib_u8 writable;
} x86_core_base_cpu_debug_segment_snapshot;

typedef struct x86_core_base_cpu_debug_cpu_snapshot {
    x86_core_base_cpu_debug_segment_snapshot es, cs, ss, ds, fs, gs;
    x86_core_base_cpu_debug_segment_snapshot tr, ldtr, gdtr, idtr;
    lib_u32 cr0, cr2, cr3;
    lib_u32 eax, ecx, edx, ebx, esp, ebp, esi, edi, eip, eflags;
} x86_core_base_cpu_debug_cpu_snapshot;

typedef enum x86_core_base_cpu_snapshot_point {
    X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
    /* Saved decoder entry for the current/last instruction; meaningful only
     * after instruction entry, not after construction or reset alone. */
    X86_CORE_BASE_CPU_SNAPSHOT_INSTRUCTION_ENTRY
} x86_core_base_cpu_snapshot_point;

/* A copied debugger record names only the fields consumed by the retained
 * debugger. It is not a CPU, decoder, or executor layout. */
typedef struct x86_core_base_cpu_debug_instruction_observation {
    lib_u16 cs;
    lib_u16 ss;
    lib_u16 ds;
    lib_u16 es;
    lib_u16 fs;
    lib_u16 gs;
    lib_u32 cs_base;
    lib_u32 ss_base;
    lib_u32 eip;
    lib_u32 esp;
    lib_u32 eax;
    lib_u32 ecx;
    lib_u32 edx;
    lib_u32 ebx;
    lib_u32 ebp;
    lib_u32 esi;
    lib_u32 edi;
    lib_u32 eflags;
    lib_i32 code_default_size;
    lib_u16 instruction_cs;
    lib_u32 instruction_eip;
    lib_u32 instruction_linear;
    lib_u8 instruction_bytes[X86_CORE_BASE_CPU_DEBUG_INSTRUCTION_BYTES];
    lib_u8 instruction_byte_count;
    x86_core_base_cpu_debug_memory_access
        memory_accesses[X86_CORE_BASE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY];
    lib_u8 memory_access_count;
    lib_u8 watch_hit;
    x86_core_base_cpu_debug_watch_kind watch_kind;
    lib_u32 watch_address;
} x86_core_base_cpu_debug_instruction_observation;

typedef enum x86_core_base_cpu_debug_register {
    X86_CORE_BASE_CPU_DEBUG_EAX, X86_CORE_BASE_CPU_DEBUG_ECX, X86_CORE_BASE_CPU_DEBUG_EDX,
    X86_CORE_BASE_CPU_DEBUG_EBX, X86_CORE_BASE_CPU_DEBUG_ESP, X86_CORE_BASE_CPU_DEBUG_EBP,
    X86_CORE_BASE_CPU_DEBUG_ESI, X86_CORE_BASE_CPU_DEBUG_EDI, X86_CORE_BASE_CPU_DEBUG_EIP,
    X86_CORE_BASE_CPU_DEBUG_EFLAGS, X86_CORE_BASE_CPU_DEBUG_ES, X86_CORE_BASE_CPU_DEBUG_CS,
    X86_CORE_BASE_CPU_DEBUG_SS, X86_CORE_BASE_CPU_DEBUG_DS, X86_CORE_BASE_CPU_DEBUG_FS,
    X86_CORE_BASE_CPU_DEBUG_GS, X86_CORE_BASE_CPU_DEBUG_CR0, X86_CORE_BASE_CPU_DEBUG_CR1,
    X86_CORE_BASE_CPU_DEBUG_CR2, X86_CORE_BASE_CPU_DEBUG_CR3, X86_CORE_BASE_CPU_DEBUG_CR4,
    X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT
} x86_core_base_cpu_debug_register;

#define X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(register_id) \
    (1u << (register_id))

/* A patch names precisely the fields it may alter. Core validates the complete
 * requested set against a candidate CPU and commits it only on success. */
typedef struct x86_core_base_cpu_debug_register_patch {
    lib_u32 mask;
    lib_u32 values[X86_CORE_BASE_CPU_DEBUG_REGISTER_COUNT];
} x86_core_base_cpu_debug_register_patch;

typedef enum x86_core_base_fpu_tag {
    X86_CORE_BASE_FPU_TAG_EMPTY = 3,
    X86_CORE_BASE_FPU_TAG_VALID = 0
} x86_core_base_fpu_tag;

typedef enum x86_core_base_fpu_profile {
    X86_CORE_BASE_FPU_PROFILE_NONE = 0,
    X86_CORE_BASE_FPU_PROFILE_8087,
    X86_CORE_BASE_FPU_PROFILE_80287,
    X86_CORE_BASE_FPU_PROFILE_80387
} x86_core_base_fpu_profile;

typedef struct x86_core_base_fpu_state {
    lib_u16 control_word;
    lib_u16 status_word;
    lib_u8 top;
    lib_u8 tags[8];
    lib_i32 pending_unmasked_exception;
} x86_core_base_fpu_state;

#ifdef __cplusplus
}
#endif
#endif
