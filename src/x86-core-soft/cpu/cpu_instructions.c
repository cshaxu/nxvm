#include "lib/types/memory_interface.h"
#include "x86-core-base/cpu/address_interface.h"
#include "x86-core-base/cpu/decode_interface.h"
#include "x86-core-base/cpu/control_interface.h"
#include "x86-core-base/cpu/string_interface.h"
#include "x86-core-base/cpu/alu_interface.h"
#include "x86-core-base/cpu/data_interface.h"
#include "x86-core-base/cpu/shift_interface.h"
#include "x86-core-base/cpu/wide_interface.h"
#include "x86-core-soft/cpu/cpu_instructions.h"
#include "x86-core-soft/cpu/cpu.h"
#include "x86-core-soft/cpu/cpu_trace.h"
#include "x86-core-soft/cpu/cpu_timing.h"

#define X86_CORE_SOFT_CPU_STATE (*context->cpu)
#define X86_CORE_SOFT_CPU_INSTRUCTION_STATE (*context->instructions)

#define X86_CORE_SOFT_CPU_TRACE_ERROR X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except
#define X86_CORE_SOFT_CPU_TRACE_SET_ERROR (X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0xffffffff))

/* Copy while the precise fault/trap state is still owned by CPU execution.
 * The callback may retain the value, never the borrowed snapshot pointer. */
static void x86_core_soft_cpu_diagnostic_publish_snapshot(
    void (*publish)(void *, const x86_core_base_cpu_fault_snapshot *),
    void *opaque, const x86_core_soft_cpu_registers *cpu, const x86_core_soft_cpu_instruction *instructions)
{
    x86_core_base_cpu_fault_snapshot snapshot = {0};

    snapshot.valid = 1;
    snapshot.exception_mask = instructions->data.except;
    snapshot.exception_code = instructions->data.excode;
    snapshot.point.cs = cpu->data.cs.selector;
    snapshot.point.cs_base = cpu->data.cs.base;
    snapshot.point.eip = cpu->data.eip;
    snapshot.point.linear_pc = cpu->data.cs.base + cpu->data.eip;
    if (cpu->data.cs.selector == instructions->data.oldcpu.data.cs.selector &&
        cpu->data.cs.base == instructions->data.oldcpu.data.cs.base &&
        cpu->data.eip == instructions->data.oldcpu.data.eip &&
        cpu->data.tr.selector == instructions->data.oldcpu.data.tr.selector &&
        cpu->data.cr3 == instructions->data.oldcpu.data.cr3) {
        snapshot.point.byte_count = (lib_u8)instructions->data.oplen;
        lib_memory_copy(snapshot.point.bytes, instructions->data.opcodes,
            sizeof(snapshot.point.bytes));
    }
    snapshot.eax = cpu->data.eax;
    snapshot.ebx = cpu->data.ebx;
    snapshot.ecx = cpu->data.ecx;
    snapshot.edx = cpu->data.edx;
    snapshot.cr2 = cpu->data.cr2;
    snapshot.esp = cpu->data.esp;
    snapshot.ss = cpu->data.ss.selector;
    snapshot.ss_base = cpu->data.ss.base;
    snapshot.ebp = cpu->data.ebp;
    snapshot.esi = cpu->data.esi;
    snapshot.edi = cpu->data.edi;
    snapshot.eflags = cpu->data.eflags;
    publish(opaque, &snapshot);
}

void x86_core_soft_cpu_execution_copy_observation(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_instruction_observation *observation)
{
    if (context == LIB_NULL || observation == LIB_NULL) return;
    if (context->completed_observation_valid) {
        *observation = context->completed_observation;
        return;
    }
    *observation = (x86_core_soft_cpu_instruction_observation){0};
    observation->point.cs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    observation->point.cs_base = X86_CORE_SOFT_CPU_STATE.data.cs.base;
    observation->point.eip = X86_CORE_SOFT_CPU_STATE.data.eip;
    observation->point.linear_pc = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear;
    observation->point.byte_count = (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen;
    lib_memory_copy(observation->point.bytes, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes,
        sizeof(observation->point.bytes));
    observation->old_eip = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip;
    observation->nec_emulation_mode = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD) == 0u;
    observation->old_default_size_32 =
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.cs.seg.exec.defsize != 0u;
    observation->eax = X86_CORE_SOFT_CPU_STATE.data.eax;
    observation->dx = X86_CORE_SOFT_CPU_STATE.data.dx;
    observation->cpl = (lib_u8)X86_CORE_SOFT_CPU_STATE.data.cs.dpl;
    observation->protected_mode = (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_PE) != 0u;
    observation->virtual_8086_mode = (X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM) != 0u;
    observation->operand_size_32 = X86_CORE_SOFT_CPU_STATE.data.cs.seg.exec.defsize ^
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_oprsize;
    observation->address_size_32 = X86_CORE_SOFT_CPU_STATE.data.cs.seg.exec.defsize ^
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_addrsize;
    observation->lock_prefix = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD))
        observation->lock_prefix = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_lock_prefix;
    observation->repeat_prefix = (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep;
}

/* indicates functions not implemented */

/* stack pointer size */
#define X86_CORE_SOFT_CPU_GET_STACK_SIZE (X86_CORE_SOFT_CPU_STATE.data.ss.seg.data.big ? 4 : 2)
/* operand size */
#define X86_CORE_SOFT_CPU_GET_OPERAND_SIZE ((X86_CORE_SOFT_CPU_STATE.data.cs.seg.exec.defsize ^ X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_oprsize) ? 4 : 2)
/* address size of the source operand */
#define X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE ((X86_CORE_SOFT_CPU_STATE.data.cs.seg.exec.defsize ^ X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_addrsize) ? 4 : 2)
/* if opcode indicates a prefix */
static void x86_core_soft_cpu_execution_raise_exception(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 exception,
    lib_u32 code)
{
    X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except, exception);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = code;
}
#define X86_CORE_SOFT_CPU_SET_EXCEPT_DE(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_DE, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_PF(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_PF, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_GP(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_GP, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_SS(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_SS, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_UD(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_UD, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_NP(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_NP, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_BR(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_BR, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_TS(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_TS, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_NM(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_NM, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_DF(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_DF, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_MF(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_MF, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_AC(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_AC, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_FPU_UNSUPPORTED(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_FPU_UNSUPPORTED, (n))
#define X86_CORE_SOFT_CPU_SET_EXCEPT_CE(n) x86_core_soft_cpu_execution_raise_exception(context, X86_CORE_BASE_VCPUINS_EXCEPT_CE, (n))

#define X86_CORE_SOFT_CPU_VCPU_DR6_BD 0x00002000u
#define X86_CORE_SOFT_CPU_VCPU_DR6_BS 0x00004000u
#define X86_CORE_SOFT_CPU_VCPU_DR6_BT 0x00008000u
#define X86_CORE_SOFT_CPU_VCPU_DR7_LOCAL_ENABLE_MASK 0x00000155u
#define X86_CORE_SOFT_CPU_VCPU_DR7_GD 0x00002000u
#define X86_CORE_SOFT_CPU_AMD_SMM_SOFTWARE_ENABLE 0x00001000u

static lib_bool x86_core_soft_cpu_amd_umov_opcode(x86_core_base_cpu_profile profile, lib_u8 opcode)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV && opcode >= 0x10u && opcode <= 0x13u;
}

static lib_bool x86_core_soft_cpu_kdf_profile_allows_instruction(x86_core_base_cpu_profile profile,
    x86_core_soft_cpu_instruction_space space, lib_u8 opcode,
    x86_core_soft_cpu_instruction_metadata metadata)
{
    return metadata.valid && (x86_core_soft_cpu_profile_allows_minimum(profile, metadata.minimum_cpu) ||
        (space == X86_CORE_SOFT_CPU_INSTRUCTION_0F && x86_core_soft_cpu_amd_umov_opcode(profile, opcode)) ||
        (space == X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY && opcode == 0xf1u &&
            profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV));
}


static void x86_core_soft_cpu_undefined_opcode(x86_core_base_machine_cpu_execution_context *context);

static void x86_core_soft_cpu_debug_record_watchpoint(
    x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_watchpoint kind, lib_u32 address)
{
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.watch_hit) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.watch_hit = LIB_TRUE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.watch_kind = (lib_u8)kind;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.watch_address = address;
    }
    x86_core_soft_cpu_execution_request_debug_pause(context);
}

/* Incoming writable fields remain canonical; an outgoing FLAGS image also
 * carries the family's fixed bits. Reserved image bits are not stored state. */
static lib_u16 x86_core_soft_cpu_e_real_flags_defined_mask(
    const x86_core_base_machine_cpu_execution_context *context)
{
    if (context == LIB_NULL ||
        !x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile)) {
        return 0x0fd5u | (context != LIB_NULL &&
            context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            context->nec_md_write_enabled ? X86_CORE_SOFT_CPU_NEC_PSW_MD : 0u);
    }
    return 0x7fd5u;
}

static lib_u16 x86_core_soft_cpu_e_real_flags_load_16(
    const x86_core_base_machine_cpu_execution_context *context, lib_u16 flags)
{
    return X86_CORE_SOFT_CPU_MASK_U16((flags &
        x86_core_soft_cpu_e_real_flags_defined_mask(context)) | 0x02u |
        (context != LIB_NULL && context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            !context->nec_md_write_enabled ?
            context->cpu->data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD : 0u));
}

static lib_u16 x86_core_soft_cpu_e_real_flags_image_16(
    const x86_core_base_machine_cpu_execution_context *context, lib_u16 flags)
{
    const lib_u16 fixed = context != LIB_NULL &&
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ? 0x7000u :
        context != LIB_NULL &&
        (x86_core_soft_cpu_profile_has_8086_semantics(context->cpu_profile) ||
         context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80186) ? 0xf000u : 0u;

    return X86_CORE_SOFT_CPU_MASK_U16(x86_core_soft_cpu_e_real_flags_load_16(context, flags) | fixed);
}

static lib_u32 x86_core_soft_cpu_e_eflags_load(
    const x86_core_base_machine_cpu_execution_context *context, lib_u32 flags)
{
    if (context == LIB_NULL ||
        !x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile)) {
        return x86_core_soft_cpu_e_real_flags_load_16(context, X86_CORE_SOFT_CPU_MASK_U16(flags));
    }
    return x86_core_soft_cpu_eflags_normalize(context->cpu_profile, flags);
}

static lib_bool x86_core_soft_cpu_e_vm86_interrupts_virtualized(
    const x86_core_base_machine_cpu_execution_context *context)
{
    return context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_EFLAGS_VM && X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL < 3u &&
        (X86_CORE_SOFT_CPU_STATE.data.cr4 & X86_CORE_SOFT_CPU_VCPU_CR4_VME) != 0u;
}

/* memory management unit */
/* kernel memory accessing */
_Static_assert(lib_offsetof(x86_core_soft_cpu_data, ebx) == lib_offsetof(x86_core_soft_cpu_data, eax) + 4u &&
    lib_offsetof(x86_core_soft_cpu_data, ecx) == lib_offsetof(x86_core_soft_cpu_data, eax) + 8u &&
    lib_offsetof(x86_core_soft_cpu_data, edx) == lib_offsetof(x86_core_soft_cpu_data, eax) + 12u &&
    lib_offsetof(x86_core_soft_cpu_data, esp) == lib_offsetof(x86_core_soft_cpu_data, eax) + 16u &&
    lib_offsetof(x86_core_soft_cpu_data, ebp) == lib_offsetof(x86_core_soft_cpu_data, eax) + 20u &&
    lib_offsetof(x86_core_soft_cpu_data, esi) == lib_offsetof(x86_core_soft_cpu_data, eax) + 24u &&
    lib_offsetof(x86_core_soft_cpu_data, edi) == lib_offsetof(x86_core_soft_cpu_data, eax) + 28u &&
    lib_offsetof(x86_core_soft_cpu_data, eip) == lib_offsetof(x86_core_soft_cpu_data, eax) + 32u,
    "GPR destination slots must match the CPU register image");

/* Record the actual destination even when its value does not change. Byte
 * aliases share their parent GPR; instruction preview and debugger reads do
 * not publish a preceding-instruction dependency. */
static inline lib_uptr x86_core_soft_cpu_kma_gpr_destination(
    x86_core_base_machine_cpu_execution_context *context, lib_uptr reference)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->instruction_in_progress && !context->preview_mode) {
        const lib_uptr offset = reference - X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax);
        static const lib_u8 masks[] = {1u, 8u, 2u, 4u, 16u, 32u, 64u, 128u};

        if (offset < 8u * sizeof(lib_u32))
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes |= masks[offset / sizeof(lib_u32)];
    }
    return reference;
}

#define X86_CORE_SOFT_CPU_WRITE_GPR8(reg) (*(lib_u8 *)x86_core_soft_cpu_kma_gpr_destination(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.reg)))
#define X86_CORE_SOFT_CPU_WRITE_GPR16(reg) (*(lib_u16 *)x86_core_soft_cpu_kma_gpr_destination(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.reg)))
#define X86_CORE_SOFT_CPU_WRITE_GPR32(reg) (*(lib_u32 *)x86_core_soft_cpu_kma_gpr_destination(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.reg)))

/* read content from reference */
static void x86_core_soft_cpu_kma_read_ref(x86_core_base_machine_cpu_execution_context *context, lib_uptr ref, lib_uptr rdata, lib_u8 byte)
{
    lib_memory_copy((void *)x86_core_soft_cpu_kma_gpr_destination(context, rdata), (void *)ref, byte);
}
/* write content to reference */
static void x86_core_soft_cpu_kma_write_ref(x86_core_base_machine_cpu_execution_context *context, lib_uptr ref, lib_uptr rdata, lib_u8 byte)
{
    lib_memory_copy((void *)x86_core_soft_cpu_kma_gpr_destination(context, ref), (void *)rdata, byte);
}
/* Both spaces share accepted-cycle publication. Core computes the extra
 * waits; this observation publishes neither guest time nor physical overlap. */
static lib_u64 x86_core_soft_cpu_kma_publish_external_cycle(
    x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_external_cycle_phase phase,
    x86_core_base_cpu_external_cycle_space space, lib_u32 address,
    lib_u8 byte, lib_u8 write,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    if (context != LIB_NULL && !context->preview_mode && context->timing_bus_active &&
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        phase == X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT) {
        /* One accepted V30 byte/even-word bus cycle. Successful nominal rows
         * already include operands; failure uses the complete accepted prefix. */
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks > LIB_UINT64_MAX - 4u) {
            X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        } else X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks += 4u;
        if (space == X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY &&
            (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
             provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH)) {
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_fetch_bus_ticks > LIB_UINT32_MAX - 4u)
                X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
            else X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_fetch_bus_ticks += 4u;
        }
    }
    if (context != LIB_NULL && !context->preview_mode &&
        context->external_cycle_provider != LIB_NULL) {
        const lib_u64 ticks = context->external_cycle_provider(
            context->external_cycle_context, phase, space, address, byte,
            write, provenance);

        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && context->timing_bus_active &&
            phase == X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT) {
            if (ticks > LIB_UINT64_MAX - X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_ticks)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_overflow = LIB_TRUE;
            else X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_ticks += ticks;
        }
        return ticks;
    }
    return 0u;
}

static lib_i32 x86_core_soft_cpu_kma_is_reset_vector_fetch(
    const x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    if (physical < 0x00fffff0u || context == LIB_NULL || bytes == 0u ||
        (provenance != X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH &&
         provenance != X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) ||
        physical > LIB_UINT32_MAX - (lib_u32)(bytes - 1u)) return 0;

    return context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 ||
        (physical >= 0xfffffff0u && (x86_core_soft_cpu_profile_has_386_semantics(context->cpu_profile) ||
            context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX));
}

static void x86_core_soft_cpu_kma_cache_touch(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set, lib_u8 way);
static void x86_core_soft_cpu_kma_cache_report(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set, lib_u8 way);

/* Preview is synchronous on the CPU owner; the source is never mutated by it. */
static const x86_core_base_machine_cpu_execution_context *x86_core_soft_cpu_kma_read_source(
    const x86_core_base_machine_cpu_execution_context *context)
{
    return context->preview_memory_source != LIB_NULL ?
        context->preview_memory_source : context;
}

static lib_u8 x86_core_soft_cpu_kma_cache_way(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 address)
{
    const lib_u8 set = (address >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
    const x86_core_base_machine_cpu_execution_context *source = x86_core_soft_cpu_kma_read_source(context);
    const lib_u8 valid = source->cache_valid[set];

    if (!valid) return X86_CORE_SOFT_CPU_CACHE_WAYS;
    for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_CACHE_WAYS; ++way)
        if ((valid & (1u << way)) &&
            source->cache[set][way].tag == (address & 0xfffff800u)) return way;
    return X86_CORE_SOFT_CPU_CACHE_WAYS;
}

static lib_u8 x86_core_soft_cpu_kma_cache_replacement(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set)
{
    const lib_u8 lru = context->cache_lru[set];
    for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_CACHE_WAYS; ++way)
        if (!(context->cache_valid[set] & (1u << way))) return way;
    return lru & 1u ? (lib_u8)(2u + ((lru >> 2u) & 1u)) :
        (lib_u8)((lru >> 1u) & 1u);
}

static lib_u8 x86_core_soft_cpu_kma_memory_cache_control(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 attributes)
{
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) return 0u;
    return (attributes & (X86_CORE_SOFT_CPU_MEMORY_CACHE_PWT |
        X86_CORE_SOFT_CPU_MEMORY_CACHE_PCD)) |
        ((X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) != 0u ? X86_CORE_SOFT_CPU_MEMORY_CACHE_PCD : 0u);
}

static void x86_core_soft_cpu_kma_begin_memory_lock(x86_core_base_machine_cpu_execution_context *context)
{
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active) return;
    if ((context->bus->begin_memory_lock != LIB_NULL) !=
        (context->bus->complete_memory_lock != LIB_NULL))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0u));
    x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
    if (context->bus->begin_memory_lock != LIB_NULL &&
        context->bus->begin_memory_lock(context->bus_context) != LIB_STATUS_OK)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0u));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active = LIB_TRUE;
}

/* A completed bus transfer is the sole external-read publication path. */
static void x86_core_soft_cpu_kma_read_bus(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_uptr rdata, lib_u8 byte,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u32 attributes)
{
    lib_status memory_status;
    provenance = x86_core_soft_cpu_effective_memory_provenance(context, provenance);
    const lib_bool reset_fetch = !(provenance & X86_CORE_BASE_CPU_MEMORY_ACCESS_SMM) &&
        x86_core_soft_cpu_kma_is_reset_vector_fetch(context, physical, byte, provenance);
    physical = x86_core_soft_cpu_profile_external_address(context->cpu_profile, physical);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode)
        x86_core_soft_cpu_bus_prepare_read(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active);
    x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN,
        X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_FALSE, provenance);
    memory_status = context->bus->read_memory(context->bus_context, physical,
        (void *)rdata, byte, provenance, context->preview_mode,
        reset_fetch,
        x86_core_soft_cpu_kma_memory_cache_control(context, attributes));
    if (memory_status != LIB_STATUS_OK) {
        x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL,
            X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_FALSE, provenance);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical));
    }
    const lib_u64 wait_ticks = x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT,
        X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_FALSE, provenance);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode) {
        x86_core_soft_cpu_bus_read_complete(context, physical, byte, wait_ticks);
        if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
            provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH)
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_fetch_bus_ticks +=
                1u + ((physical & 3u) + byte + 3u) / 4u;
    }
}

/* The 16-bit bus transfers one aligned word or a single byte lane. */
static lib_u8 x86_core_soft_cpu_kma_word_bus_part(lib_u32 physical, lib_u8 remaining)
{
    return remaining >= 2u && (physical & 1u) == 0u ? 2u : 1u;
}

/* Cache eligibility affects fills, not hits in an already resident line. */
static void x86_core_soft_cpu_kma_read_physical(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_uptr rdata, lib_u8 byte,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u32 attributes)
{
    /* The processor owns the width of its external physical-address bus.
     * Board A20 routing remains in the memory owner and is applied afterwards.
     * In particular, the 80286 reset fetch at FFFFF0h wraps at 16 MiB rather
     * than falling into a synthetic 25th address bit. */
    if (!x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile)) {
        physical &= 0x000fffffu;
    } else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286) {
        physical &= 0x00ffffffu;
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV) {
        const lib_bool nec = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30;
        const lib_u32 span_limit = nec ? 0x00100000u : 0x00fffff0u;

        const lib_bool observe_only = context->preview_mode;
        const lib_bool span_allowed = observe_only ? !nec :
            context->external_cycle_provider == LIB_NULL && (!nec || !context->timing_bus_active);
        if (span_allowed && context->bus->read_prefetch_span != LIB_NULL &&
            provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH && byte >= 3u &&
            !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active &&
            x86_core_soft_cpu_effective_memory_provenance(context, provenance) == provenance &&
            physical < span_limit && byte <= span_limit - physical &&
            context->bus->read_prefetch_span(context->bus_context, physical,
                (void *)rdata, byte, observe_only)) {
            return;
        }
        for (lib_u8 done = 0u; done < byte;) {
            const lib_u32 address = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ?
                (physical + done) & 0x000fffffu : physical + done;
            const lib_u8 part = x86_core_soft_cpu_kma_word_bus_part(address, byte - done);

            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_bus(context, address, rdata + done,
                part, provenance, attributes));
            done += part;
        }
        return;
    }
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_bus(context, physical, rdata, byte, provenance, attributes));
        return;
    }
    for (lib_u8 done = 0u; done < byte;) {
        x86_core_soft_cpu_cache_memory memory = {.address = physical + done};
        const x86_core_soft_cpu_cache_query query =
            x86_core_soft_cpu_kma_is_reset_vector_fetch(context, physical + done, 1u, provenance) ?
                X86_CORE_SOFT_CPU_CACHE_RESET_LOOKUP : X86_CORE_SOFT_CPU_CACHE_LOOKUP;
        lib_u8 way, part, offset, set;
        lib_bool missed;

        if (context->bus->query_cache_memory != LIB_NULL &&
            context->bus->query_cache_memory(context->bus_context, physical + done,
                query, &memory) != LIB_STATUS_OK)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical + done));
        offset = memory.address & 15u;
        part = byte - done;
        if (part > 16u - offset) part = 16u - offset;
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_bus(context, memory.address,
                rdata + done, part, provenance, attributes));
            if (!context->preview_mode && provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA)
                ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.locked_reads;
            done += part;
            continue;
        }
        set = (memory.address >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
        way = x86_core_soft_cpu_kma_cache_way(context, memory.address);
        missed = way == X86_CORE_SOFT_CPU_CACHE_WAYS;
        if (way == X86_CORE_SOFT_CPU_CACHE_WAYS && !context->preview_mode &&
            query == X86_CORE_SOFT_CPU_CACHE_LOOKUP &&
            (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) == 0u &&
            (attributes & X86_CORE_SOFT_CPU_MEMORY_CACHE_PCD) == 0u &&
            context->bus->query_cache_memory != LIB_NULL &&
            context->bus->query_cache_memory(context->bus_context, physical + done,
                X86_CORE_SOFT_CPU_CACHE_FILL_PROBE, &memory) != LIB_STATUS_OK)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical + done));
        if (way != X86_CORE_SOFT_CPU_CACHE_WAYS) {
            lib_memory_copy((void *)(rdata + done),
                (const lib_u8 *)x86_core_soft_cpu_kma_read_source(context)->cache[set][way].data + offset, part);
            if (!context->preview_mode) {
                x86_core_soft_cpu_kma_cache_touch(context, set, way);
                if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA ||
                    provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ)
                    x86_core_soft_cpu_kma_cache_report(context, set, way);
            }
        } else if (!context->preview_mode && memory.fill_enabled &&
            (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) == 0u && (attributes & 0x10u) == 0u) {
            lib_u32 data[X86_CORE_SOFT_CPU_CACHE_LINE_DWORDS];
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_bus(context, memory.address & ~15u,
                (lib_uptr)data, sizeof(data), provenance, attributes));
            way = x86_core_soft_cpu_kma_cache_replacement(context, set);
            context->cache[set][way].tag = memory.address & 0xfffff800u;
            context->cache_valid[set] |= 1u << way;
            lib_memory_copy(context->cache[set][way].data, data, sizeof(data));
            lib_memory_copy(context->cache_fill, data, sizeof(data));
            x86_core_soft_cpu_kma_cache_touch(context, set, way);
            x86_core_soft_cpu_kma_cache_report(context, set, way);
            lib_memory_copy((void *)(rdata + done), (const lib_u8 *)data + offset, part);
        } else {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_bus(context, memory.address,
                rdata + done, part, provenance, attributes));
        }
        if (missed && !context->preview_mode) {
            if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA)
                ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
            else if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ)
                ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.table_misses;
        }
        done += part;
    }
}

static void x86_core_soft_cpu_kma_write_bus(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_uptr rdata, lib_u8 byte,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u32 attributes)
{
    provenance = x86_core_soft_cpu_effective_memory_provenance(context, provenance);
    physical = x86_core_soft_cpu_profile_external_address(context->cpu_profile, physical);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode)
        x86_core_soft_cpu_bus_prepare_write(context);
    x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN,
        X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_TRUE, provenance);
    if (context->bus->write_memory(context->bus_context, physical,
            (const void *)rdata, byte, provenance,
            x86_core_soft_cpu_kma_memory_cache_control(context, attributes)) != LIB_STATUS_OK) {
        x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL,
            X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_TRUE, provenance);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical));
    }
    const lib_u64 wait_ticks = x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT,
        X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY, physical, byte, LIB_TRUE, provenance);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode) {
        const lib_bool buffered = (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) == 0u;
        const lib_bool hit = buffered && x86_core_soft_cpu_kma_cache_way(context, physical) != X86_CORE_SOFT_CPU_CACHE_WAYS;

        x86_core_soft_cpu_bus_write_complete(context, physical, byte, wait_ticks, hit, buffered);
    }
}

/* write content to physical */
static void x86_core_soft_cpu_kma_write_physical(x86_core_base_machine_cpu_execution_context *context, lib_u32 physical, lib_uptr rdata, lib_u8 byte, x86_core_base_cpu_memory_access_provenance provenance, lib_u32 attributes)
{
    if (!x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile)) {
        physical &= 0x000fffffu;
    } else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286) {
        physical &= 0x00ffffffu;
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV) {
        for (lib_u8 done = 0u; done < byte;) {
            const lib_u32 address = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ?
                (physical + done) & 0x000fffffu : physical + done;
            const lib_u8 part = x86_core_soft_cpu_kma_word_bus_part(address, byte - done);

            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_bus(context, address, rdata + done,
                part, provenance, attributes));
            done += part;
        }
        return;
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        for (lib_u8 done = 0u; done < byte;) {
            x86_core_soft_cpu_cache_memory memory = {.address = physical + done};
            lib_u8 way, part, offset, set;

            if (context->bus->query_cache_memory != LIB_NULL &&
                context->bus->query_cache_memory(context->bus_context,
                    physical + done, X86_CORE_SOFT_CPU_CACHE_LOOKUP, &memory) != LIB_STATUS_OK)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical + done));
            offset = memory.address & 15u;
            part = byte - done;
            if (part > 16u - offset) part = 16u - offset;
            set = (memory.address >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
            way = x86_core_soft_cpu_kma_cache_way(context, memory.address);
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active || way == X86_CORE_SOFT_CPU_CACHE_WAYS ||
                (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_NW) == 0u) {
                x86_core_soft_cpu_kma_write_bus(context, memory.address,
                    rdata + done, part, provenance, attributes);
                if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
                    if (way != X86_CORE_SOFT_CPU_CACHE_WAYS)
                        context->cache_valid[set] &= ~(1u << way);
                    return;
                }
            }
            if (way != X86_CORE_SOFT_CPU_CACHE_WAYS) {
                lib_memory_copy((lib_u8 *)context->cache[set][way].data + offset,
                    (const void *)(rdata + done), part);
                x86_core_soft_cpu_kma_cache_touch(context, set, way);
                x86_core_soft_cpu_kma_cache_report(context, set, way);
            }
            done += part;
        }
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_bus(context, physical, rdata, byte, provenance, attributes));
}

/* Invalidating does not erase the tag or data arrays (Intel 273021-001 B.2.5). */
static void x86_core_soft_cpu_kma_cache_invalidate(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_bus_invalidate(context);
    lib_memory_set(context->cache_valid, 0u, sizeof(context->cache_valid));
    lib_memory_set(context->cache_lru, 0u, sizeof(context->cache_lru));
}

static void x86_core_soft_cpu_exec_final(x86_core_base_machine_cpu_execution_context *context);
static lib_bool x86_core_soft_cpu_e_timing_charge(x86_core_base_machine_cpu_execution_context *context, lib_u64 ticks);

static lib_bool x86_core_soft_cpu_system_flush_pending(x86_core_base_machine_cpu_execution_context *context)
{
    if ((!context->flush_pending && !context->flush_asserted) ||
        context->stop_granted || !context->clock_running) return LIB_FALSE;
    if (X86_CORE_SOFT_CPU_STATE.data.flagHalt && !context->smi_pending &&
        (context->nmi_masked || context->nmi_in_service || !context->nmi_pending) &&
        (!X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) ||
         !context->bus->interrupt_pending(context->bus_context))) return LIB_FALSE;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !x86_core_soft_cpu_e_timing_charge(context, 1u)) {
        x86_core_soft_cpu_exec_final(context);
        return LIB_TRUE;
    }
    x86_core_soft_cpu_kma_cache_invalidate(context);
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    context->flush_pending = LIB_FALSE;
    return LIB_TRUE;
}

static void x86_core_soft_cpu_kma_cache_touch(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set, lib_u8 way)
{
    lib_u8 lru = context->cache_lru[set];

    if (context->timing_bus_active && !context->preview_mode)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_cache_used = LIB_TRUE;
    if (way < 2u)
        lru = (lru & 4u) | 1u | (way == 0u ? 2u : 0u);
    else
        lru = (lru & 2u) | (way == 2u ? 4u : 0u);
    context->cache_lru[set] = lru;
}

static void x86_core_soft_cpu_kma_cache_test(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 command)
{
    const lib_u8 set = (command >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
    const lib_u8 way = (command >> 2u) & (X86_CORE_SOFT_CPU_CACHE_WAYS - 1u);
    x86_core_soft_cpu_cache_line *line = &context->cache[set][way];

    X86_CORE_SOFT_CPU_STATE.data.tr5 = command & 0x7ffu;
    switch (command & 3u) {
    case 0u:
        break;
    case 1u:
        x86_core_soft_cpu_bus_invalidate(context);
        line->tag = X86_CORE_SOFT_CPU_STATE.data.tr4 & 0xfffff800u;
        if (X86_CORE_SOFT_CPU_STATE.data.tr4 & 0x400u) context->cache_valid[set] |= 1u << way;
        else context->cache_valid[set] &= ~(1u << way);
        lib_memory_copy(line->data, context->cache_fill, sizeof(line->data));
        x86_core_soft_cpu_kma_cache_touch(context, set, way);
        break;
    case 2u:
        if (context->timing_bus_active && !context->preview_mode)
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_cache_used = LIB_TRUE;
        x86_core_soft_cpu_kma_cache_report(context, set, way);
        break;
    case 3u:
        x86_core_soft_cpu_kma_cache_invalidate(context);
        break;
    }
}

static void x86_core_soft_cpu_kma_cache_report(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set, lib_u8 way)
{
    const x86_core_soft_cpu_cache_line *line = &context->cache[set][way];
    const lib_u8 valid = context->cache_valid[set];

    X86_CORE_SOFT_CPU_STATE.data.tr4 = line->tag | ((valid & (1u << way)) ? 0x400u : 0u) |
        ((lib_u32)context->cache_lru[set] << 7u) | ((lib_u32)valid << 3u);
    lib_memory_copy(context->cache_read, line->data, sizeof(line->data));
}

static void x86_core_soft_cpu_kma_invalidate_cache_range(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_size bytes)
{
    lib_u64 end, remaining;

    if (context == LIB_NULL || bytes == 0u ||
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) return;
    x86_core_soft_cpu_bus_invalidate(context);
    remaining = (lib_u64)LIB_UINT32_MAX + 1u - physical;
    end = (lib_u64)physical + (bytes > remaining ? remaining : bytes);
    if ((end - (physical & ~15u)) / 16u < X86_CORE_SOFT_CPU_CACHE_SETS) {
        for (lib_u64 address = physical & ~15u; address < end; address += 16u) {
            const lib_u8 set = (address >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
            for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_CACHE_WAYS; ++way)
                if (context->cache[set][way].tag == ((lib_u32)address & 0xfffff800u))
                    context->cache_valid[set] &= ~(1u << way);
        }
    } else {
        for (lib_u8 set = 0u; set < X86_CORE_SOFT_CPU_CACHE_SETS; ++set) {
            if (!context->cache_valid[set]) continue;
            for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_CACHE_WAYS; ++way) {
                x86_core_soft_cpu_cache_line *line = &context->cache[set][way];
                const lib_u32 address = line->tag | ((lib_u32)set << 4u);
                if ((lib_u64)address < end && (lib_u64)address + 16u > physical)
                    context->cache_valid[set] &= ~(1u << way);
            }
        }
    }
}

void x86_core_soft_cpu_signal_cache_write(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 physical, lib_size bytes)
{
    if (context == LIB_NULL || (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_NW) != 0u) return;
    x86_core_soft_cpu_kma_invalidate_cache_range(context, physical, bytes);
}

void x86_core_soft_cpu_execution_invalidate_memory_view(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 physical, lib_size bytes)
{
    if (context == LIB_NULL || bytes == 0u) return;
    x86_core_soft_cpu_kma_invalidate_cache_range(context, physical, bytes);
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
}

void x86_core_soft_cpu_execution_invalidate_tlb(
    x86_core_base_machine_cpu_execution_context *context)
{
    for (lib_u8 set = 0u; set < X86_CORE_SOFT_CPU_TLB_SETS; ++set)
        for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_TLB_WAYS; ++way)
            context->tlb[set][way].valid = LIB_FALSE;
}

static lib_u8 x86_core_soft_cpu_kma_tlb_way(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear)
{
    const lib_u8 set = (linear >> 12u) & (X86_CORE_SOFT_CPU_TLB_SETS - 1u);

    const x86_core_base_machine_cpu_execution_context *source = x86_core_soft_cpu_kma_read_source(context);
    for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_TLB_WAYS; ++way) {
        const x86_core_soft_cpu_tlb_entry *entry = &source->tlb[set][way];
        if (entry->valid && entry->linear == (linear & X86_CORE_SOFT_CPU_VCPU_CR3_BASE))
            return way;
    }
    return X86_CORE_SOFT_CPU_TLB_WAYS;
}

/* Three-bit tree replacement, shared by ordinary and test-register access. */
static lib_u8 x86_core_soft_cpu_kma_tlb_replacement(lib_u8 lru)
{
    return lru & 1u ? (lib_u8)(2u + ((lru >> 2u) & 1u)) :
        (lib_u8)((lru >> 1u) & 1u);
}

static void x86_core_soft_cpu_kma_tlb_touch(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 set, lib_u8 way)
{
    lib_u8 *lru = &context->tlb_lru[set];

    if (way < 2u)
        *lru = (lib_u8)((*lru & 4u) | 1u | (way == 0u ? 2u : 0u));
    else
        *lru = (lib_u8)((*lru & 2u) | (way == 2u ? 4u : 0u));
}

static void x86_core_soft_cpu_kma_tlb_fill(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, lib_u32 physical, lib_u32 attributes, lib_u8 way)
{
    const lib_u8 set = (linear >> 12u) & (X86_CORE_SOFT_CPU_TLB_SETS - 1u);

    /* A preceding page commit may have replaced the prepared hit. */
    if (way >= X86_CORE_SOFT_CPU_TLB_WAYS || !context->tlb[set][way].valid ||
        context->tlb[set][way].linear != (linear & X86_CORE_SOFT_CPU_VCPU_CR3_BASE))
        way = x86_core_soft_cpu_kma_tlb_way(context, linear);

    if (way == X86_CORE_SOFT_CPU_TLB_WAYS &&
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) {
        for (lib_u8 candidate = 0u; candidate < X86_CORE_SOFT_CPU_TLB_WAYS; ++candidate)
            if (!context->tlb[set][candidate].valid) {
                way = candidate;
                break;
            }
    }
    if (way == X86_CORE_SOFT_CPU_TLB_WAYS)
        way = x86_core_soft_cpu_kma_tlb_replacement(context->tlb_lru[set]);
    context->tlb[set][way] = (x86_core_soft_cpu_tlb_entry) {
        .linear = linear & X86_CORE_SOFT_CPU_VCPU_CR3_BASE,
        .physical = physical & X86_CORE_SOFT_CPU_VCPU_CR3_BASE,
        .attributes = attributes, .valid = LIB_TRUE};
    x86_core_soft_cpu_kma_tlb_touch(context, set, way);
}

static void x86_core_soft_cpu_kma_tlb_test(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 command)
{
    const lib_u8 set = (command >> 12u) & (X86_CORE_SOFT_CPU_TLB_SETS - 1u);
    const lib_u32 linear = command & X86_CORE_SOFT_CPU_VCPU_CR3_BASE;
    const lib_u32 data = X86_CORE_SOFT_CPU_STATE.data.tr7;
    const lib_bool is_486 = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
    const lib_bool valid = (command & 0x800u) != 0u;
    lib_u8 way, matches = 0u, found = 0u;

    X86_CORE_SOFT_CPU_STATE.data.tr6 = command & 0xffffffe1u;
    if (!(command & 1u))
    {
        way = data & 0x10u ? (lib_u8)((data >> 2u) & 3u) :
            x86_core_soft_cpu_kma_tlb_replacement(context->tlb_lru[set]);
        context->tlb[set][way] = (x86_core_soft_cpu_tlb_entry) {
            .linear = linear, .physical = data & X86_CORE_SOFT_CPU_VCPU_CR3_BASE,
            .attributes = ((command & 0x400u) ? 0x40u : 0u) |
                ((command & 0x100u) ? 4u : 0u) |
                ((command & 0x40u) ? 2u : 0u) |
                ((is_486 && (data & 0x800u)) ? 0x10u : 0u) |
                ((is_486 && (data & 0x400u)) ? 8u : 0u),
            .valid = valid};
        x86_core_soft_cpu_kma_tlb_touch(context, set, way);
        return;
    }
    for (way = 0u; way < X86_CORE_SOFT_CPU_TLB_WAYS; ++way)
    {
        const x86_core_soft_cpu_tlb_entry *entry = &context->tlb[set][way];
        lib_bool match = entry->linear == linear && entry->valid == valid;
        const lib_u32 bits[] = {0x40u, 4u, 2u};
        const lib_u8 shifts[] = {9u, 7u, 5u};

        for (lib_u8 bit = 0u; bit < 3u; ++bit) {
            const lib_u8 pair = (command >> shifts[bit]) & 3u;
            if (!(pair & ((entry->attributes & bits[bit]) ? 2u : 1u)))
                match = LIB_FALSE;
        }
        if (match) { found = way; ++matches; }
    }
    /* Duplicate tags and invalid-tag initialization are not defined tests. */
    X86_CORE_SOFT_CPU_STATE.data.tr7 = is_486 ? (data & ~0x390u) |
        ((lib_u32)context->tlb_lru[set] << 7u) : data & 0xfffff00cu;
    if (matches == 1u)
    {
        const x86_core_soft_cpu_tlb_entry *entry = &context->tlb[set][found];
        const lib_u32 attributes = entry->attributes;

        X86_CORE_SOFT_CPU_STATE.data.tr6 = linear | (valid ? 0x800u : 0u) | 1u |
            ((attributes & 0x40u) ? 0x400u : 0x200u) |
            ((attributes & 4u) ? 0x100u : 0x80u) |
            ((attributes & 2u) ? 0x40u : 0x20u);
        X86_CORE_SOFT_CPU_STATE.data.tr7 = entry->physical |
            ((is_486 && (attributes & 0x10u)) ? 0x800u : 0u) |
            ((is_486 && (attributes & 8u)) ? 0x400u : 0u) |
            (is_486 ? (lib_u32)context->tlb_lru[set] << 7u : 0u) |
            0x10u | ((lib_u32)found << 2u);
        x86_core_soft_cpu_kma_tlb_touch(context, set, found);
    }
}

typedef struct x86_core_soft_cpu_kma_linear_translation {
    lib_u32 physical;
    lib_u32 linear;
    lib_u32 attributes;
    lib_u32 ppde;
    lib_u32 ppte;
    lib_u32 cpde;
    lib_u32 cpte;
    lib_u8 paging;
    lib_u8 pde_accessed;
    lib_u8 vpl;
    lib_u8 tlb_way;
    lib_u8 timing_update_attempts;
} x86_core_soft_cpu_kma_linear_translation;

/* The locked second read, not a cached first value, owns the A/D update. */
static void x86_core_soft_cpu_kma_update_page_entry(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_kma_linear_translation *translation, lib_bool directory, lib_u8 write)
{
    const lib_u32 physical = directory ? translation->ppde : translation->ppte;
    const lib_u32 attributes = directory ? X86_CORE_SOFT_CPU_STATE.data.cr3 : translation->cpde;
    const lib_u32 required = directory || !write ? 0x20u : 0x60u;
    const lib_bool user = translation->vpl == 3u;
    const lib_bool owns_lock = !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active;
    x86_core_soft_cpu_cache_memory memory = {.address = physical};
    lib_u32 entry = 0u;
    lib_u8 set, way;

    if (context->bus->query_cache_memory != LIB_NULL &&
        context->bus->query_cache_memory(context->bus_context, physical,
            X86_CORE_SOFT_CPU_CACHE_LOOKUP, &memory) != LIB_STATUS_OK)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(physical));
    set = (memory.address >> 4u) & (X86_CORE_SOFT_CPU_CACHE_SETS - 1u);
    way = x86_core_soft_cpu_kma_cache_way(context, memory.address);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_begin_memory_lock(context));
    ++translation->timing_update_attempts;

    x86_core_soft_cpu_kma_read_bus(context, memory.address, X86_CORE_SOFT_CPU_REFERENCE_OF(entry), 4u,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ, attributes);
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && !X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_PRESENT(entry)) {
        X86_CORE_SOFT_CPU_STATE.data.cr2 = translation->linear;
        X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(0, write, user));
    }
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && !directory &&
        ((user && !X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_US(entry)) ||
         (write && (user || (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_WP) != 0u) &&
          !X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_WRITABLE(entry)))) {
        X86_CORE_SOFT_CPU_STATE.data.cr2 = translation->linear;
        X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, write, user));
    }
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && (entry & required) != required) {
        entry |= required;
        x86_core_soft_cpu_kma_write_bus(context, memory.address, X86_CORE_SOFT_CPU_REFERENCE_OF(entry), 4u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE, attributes);
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.tlb_updates;
        if (way != X86_CORE_SOFT_CPU_CACHE_WAYS) {
            x86_core_soft_cpu_cache_line *line = &context->cache[set][way];
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) context->cache_valid[set] &= ~(1u << way);
            else if (context->cache_valid[set] & (1u << way)) {
                lib_memory_copy((lib_u8 *)line->data + (memory.address & 15u),
                    &entry, sizeof(entry));
                x86_core_soft_cpu_kma_cache_touch(context, set, way);
                x86_core_soft_cpu_kma_cache_report(context, set, way);
            }
        }
    }
    if (owns_lock) x86_core_soft_cpu_bus_complete_memory_lock(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == 0u);
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
        if (directory) translation->cpde = entry;
        else translation->cpte = entry;
    }
}

/* Validate a linear page translation without publishing page-table side effects. */
static void x86_core_soft_cpu_kma_prepare_physical_linear(x86_core_base_machine_cpu_execution_context *context, lib_u32 linear, lib_u8 byte, lib_u8 write, lib_u8 vpl, x86_core_soft_cpu_kma_linear_translation *translation)
{
    lib_u32 ppde, ppte; /* page table entries */
    lib_u32 cpde, cpte;
    *translation = (x86_core_soft_cpu_kma_linear_translation) {.tlb_way = X86_CORE_SOFT_CPU_TLB_WAYS};
    translation->linear = linear;
    translation->vpl = vpl;
    if (x86_core_base_cpu_address_offset(linear) > X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_PAGE_SIZE - byte))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_PAGING)
    {
        translation->physical = linear;
        translation->paging = LIB_FALSE;
        return;
    }
    const lib_u8 set = (linear >> 12u) & (X86_CORE_SOFT_CPU_TLB_SETS - 1u);
    const lib_u8 way = x86_core_soft_cpu_kma_tlb_way(context, linear);

    if (way != X86_CORE_SOFT_CPU_TLB_WAYS)
    {
        const x86_core_soft_cpu_tlb_entry *entry = &x86_core_soft_cpu_kma_read_source(context)->tlb[set][way];
        const lib_bool user = vpl == 3u;
        const lib_bool protected_write = user ||
            (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
             (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_WP) != 0u);

        if ((user && !X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_US(entry->attributes)) ||
            (write && protected_write && !X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_WRITABLE(entry->attributes)))
        {
            X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, write, user)));
        }
        /* A first write to a clean translation must publish the page-table
         * Dirty bit through the ordinary walk, not a stored host pointer. */
        if (!write || (entry->attributes & 0x40u) != 0u)
        {
            translation->physical = entry->physical + x86_core_base_cpu_address_offset(linear);
            translation->attributes = entry->attributes;
            translation->paging = LIB_TRUE;
            translation->tlb_way = way;
            return;
        }
    }
    ppde = x86_core_base_cpu_address_directory(X86_CORE_SOFT_CPU_STATE.data.cr3, linear);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, ppde, X86_CORE_SOFT_CPU_REFERENCE_OF(cpde), 4, X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ, X86_CORE_SOFT_CPU_STATE.data.cr3));
    if (!X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_PRESENT(cpde))
    {
        X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(0, write, (vpl == 3))));
        return;
    }
    /* The 80386 sets the directory Accessed bit while walking its
     * second-level page table (80386 PRM 5.3.4.3), even when that walk later
     * finds a protection violation in the page-table entry. */
    if (!context->preview_mode) {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            (cpde & 0x20u) == 0u) {
            translation->ppde = ppde;
            translation->cpde = cpde;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_update_page_entry(context, translation, LIB_TRUE, write));
            cpde = translation->cpde;
        } else if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) {
            X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_A(cpde);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, ppde,
                X86_CORE_SOFT_CPU_REFERENCE_OF(cpde), 4,
                X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE, X86_CORE_SOFT_CPU_STATE.data.cr3));
        }
        translation->pde_accessed = LIB_TRUE;
    }
    if (vpl == 0x03 || (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_WP) != 0u))
    {
        if (vpl == 0x03 && !X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_US(cpde))
        {
            X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, write, 1)));
            return;
        }
        if (write && !X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_WRITABLE(cpde))
        {
            X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, 1, vpl == 3)));
            return;
        }
    }
    ppte = x86_core_base_cpu_address_table(cpde, linear);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, ppte, X86_CORE_SOFT_CPU_REFERENCE_OF(cpte), 4, X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_READ, cpde));
    if (!X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_PRESENT(cpte))
    {
        X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(0, write, (vpl == 3))));
        return;
    }
    if (vpl == 0x03 || (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_WP) != 0u))
    {
        if (vpl == 0x03 && !X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_US(cpte))
        {
            X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, write, 1)));
            return;
        }
        if (write && !X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_WRITABLE(cpte))
        {
            X86_CORE_SOFT_CPU_STATE.data.cr2 = linear;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_PF(X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(1, 1, vpl == 3)));
            return;
        }
    }
    translation->physical = x86_core_base_cpu_address_physical(cpte, linear, 4095u);
    translation->ppde = ppde;
    translation->ppte = ppte;
    translation->cpde = cpde;
    translation->cpte = cpte;
    translation->paging = LIB_TRUE;
    translation->attributes = (cpte & 0x58u) | ((cpde & cpte) & 6u);
}

/* Publish A/D only after the complete checked access has been preflighted. */
static void x86_core_soft_cpu_kma_commit_physical_linear(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_kma_linear_translation *translation, lib_u8 write)
{
    if (context->preview_mode || !translation->paging)
    {
        return;
    }
    if (translation->tlb_way < X86_CORE_SOFT_CPU_TLB_WAYS)
    {
        x86_core_soft_cpu_kma_tlb_fill(context, translation->linear, translation->physical,
            translation->attributes, translation->tlb_way);
        return;
    }
    if (!translation->pde_accessed) {
        X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_A(translation->cpde);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, translation->ppde,
            X86_CORE_SOFT_CPU_REFERENCE_OF(translation->cpde), 4,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE, X86_CORE_SOFT_CPU_STATE.data.cr3));
    }
    const lib_u32 required = write ? 0x60u : 0x20u;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (translation->cpte & required) != required) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_update_page_entry(context, translation, LIB_FALSE, write));
        translation->physical = x86_core_base_cpu_address_physical(translation->cpte, translation->linear, 4095u);
        translation->attributes = (translation->cpte & 0x58u) |
            ((translation->cpde & translation->cpte) & 6u);
    } else if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) {
        X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_A(translation->cpte);
        if (write)
            X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_D(translation->cpte);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, translation->ppte,
            X86_CORE_SOFT_CPU_REFERENCE_OF(translation->cpte), 4, X86_CORE_BASE_CPU_MEMORY_ACCESS_PAGE_TABLE_WRITE, translation->cpde));
    }
    x86_core_soft_cpu_kma_tlb_fill(context, translation->linear, translation->physical,
        translation->attributes | (write ? 0x40u : 0u), X86_CORE_SOFT_CPU_TLB_WAYS);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.tlb_walks[translation->timing_update_attempts];
}

/* Translate and publish a single checked linear page access. */
static lib_u32 x86_core_soft_cpu_kma_physical_linear(x86_core_base_machine_cpu_execution_context *context, lib_u32 linear, lib_u8 byte, lib_u8 write, lib_u8 vpl, lib_u32 *out_attributes)
{
    x86_core_soft_cpu_kma_linear_translation translation;

    /* Callers have already checked that this transfer fits one page. */
    if (!X86_CORE_SOFT_CPU_IS_PAGING) {
        if (out_attributes != LIB_NULL) *out_attributes = 0u;
        return linear;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(x86_core_soft_cpu_kma_prepare_physical_linear(context, linear,
        byte, write, vpl, &translation));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(x86_core_soft_cpu_kma_commit_physical_linear(context,
        &translation, write));
    if (out_attributes != LIB_NULL) *out_attributes = translation.attributes;
    return translation.physical;
}
/* translate logical to linear - segmentation mechanism */
static lib_u32 x86_core_soft_cpu_kma_linear_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_u8 byte, lib_u8 write, lib_u8 force)
{
    lib_u32 linear;
    lib_u32 upper;
    lib_u64 lower;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 && !X86_CORE_SOFT_CPU_GET_CR0_PE &&
        (rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_CODE || rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_STACK ||
         rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_DATA)) {
        /* No segment protection. A data operand continues in physical order
         * (source-graded L2 at FFFF); instruction-pointer wrap is separate. */
        return rsreg->base + offset;
    }
    switch (rsreg->sregtype)
    {
    case X86_CORE_SOFT_CPU_SREG_CODE:
        if (!rsreg->flagValid)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (!force)
            {
                if (write)
                {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                }
                if (!rsreg->seg.exec.readable)
                {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                }
            }
        }
        lower = 0x00000000;
        upper = rsreg->limit;
        break;
    case X86_CORE_SOFT_CPU_SREG_STACK:
        if (!rsreg->flagValid)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (rsreg->seg.executable || !rsreg->seg.data.writable)
                X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        }
        if (rsreg->seg.data.expdown)
        {
            lower = (lib_u64)rsreg->limit + 1u;
            upper = rsreg->seg.data.big ? 0xffffffff : 0x0000ffff;
        }
        else
        {
            lower = 0x00000000;
            upper = rsreg->limit;
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_DATA:
        if (!rsreg->flagValid)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(rsreg->selector))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
            if (rsreg->seg.executable && !rsreg->seg.exec.readable)
                X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
            if (!force)
            {
                if (write)
                {
                    if (rsreg->seg.executable)
                    {
                        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                    }
                    else
                    {
                        if (!rsreg->seg.data.writable)
                        {
                            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                        }
                    }
                }
            }
        }
        if (rsreg->seg.data.expdown)
        {
            lower = (lib_u64)rsreg->limit + 1u;
            upper = rsreg->seg.data.big ? 0xffffffff : 0x0000ffff;
        }
        else
        {
            lower = 0x00000000;
            upper = rsreg->limit;
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_GDTR:
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        lower = 0x00000000;
        upper = rsreg->limit;
        break;
    case X86_CORE_SOFT_CPU_SREG_IDTR:
        lower = 0x00000000;
        upper = !x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) ?
            0x03ffu : rsreg->limit;
        break;
    case X86_CORE_SOFT_CPU_SREG_LDTR:
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(rsreg->selector))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (!rsreg->flagValid || X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(rsreg->selector))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        lower = 0x00000000;
        upper = rsreg->limit;
        break;
    case X86_CORE_SOFT_CPU_SREG_TR:
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (!rsreg->flagValid || X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(rsreg->selector))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(rsreg->selector))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
        lower = 0x00000000;
        upper = rsreg->limit;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO;
    }
    linear = (rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_IDTR &&
        !x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) ? 0u : rsreg->base) + offset;
    if (offset < lower || offset > upper || (byte != 0u &&
        (lib_u32)(byte - 1u) > upper - offset))
    {
        switch (rsreg->sregtype)
        {
        case X86_CORE_SOFT_CPU_SREG_STACK:
            if (!X86_CORE_SOFT_CPU_IS_PROTECTED &&
                context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            else X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
            break;
        case X86_CORE_SOFT_CPU_SREG_TR:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(rsreg->selector & 0xfffcu));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            break;
        }
    }
    return linear;
}
/* All accesses retain their range for hardware breakpoints. Only values
 * visible in the debugger's bounded observation need to be copied. */
static void x86_core_soft_cpu_kma_record_access(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, lib_uptr buffer, lib_u8 bytes, lib_bool write)
{
    x86_core_soft_cpu_instruction_data *data = &context->instructions->data;
    const lib_u16 index = data->msize;
    if (index >= X86_CORE_SOFT_CPU_INSTRUCTION_MEMORY_ACCESS_CAPACITY) return;
    data->mem[index].flagWrite = write;
    data->mem[index].linear = linear;
    data->mem[index].byte = bytes;
    if (index < X86_CORE_BASE_CPU_DEBUG_MEMORY_ACCESS_CAPACITY) {
        data->memory_values[index] = 0u;
        if (bytes == 1u)
            lib_memory_copy(&data->memory_values[index], (const void *)buffer, 1u);
        else if (bytes == 2u)
            lib_memory_copy(&data->memory_values[index], (const void *)buffer, 2u);
        else if (bytes == 4u)
            lib_memory_copy(&data->memory_values[index], (const void *)buffer, 4u);
        else
            lib_memory_copy(&data->memory_values[index], (const void *)buffer, bytes);
    }
    if (write ? data->flagWW : data->flagWR) {
        const lib_u32 watch = write ? data->wwLinear : data->wrLinear;
        if (watch >= linear && watch < linear + bytes)
            x86_core_soft_cpu_debug_record_watchpoint(context,
                write ? X86_CORE_BASE_CPU_WATCH_WRITE : X86_CORE_BASE_CPU_WATCH_READ, watch);
    }
    ++data->msize;
}
/* Keep the two-page transaction outside ordinary transfer frames. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
static void x86_core_soft_cpu_kma_transfer_cross_page(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, lib_uptr buffer, lib_u8 bytes, lib_u8 vpl, lib_bool write)
{
    const lib_u8 first = X86_CORE_SOFT_CPU_GET_PAGE_SIZE - x86_core_base_cpu_address_offset(linear);
    const lib_u8 second = bytes - first;
    lib_u32 physical1 = linear, physical2 = linear + first;
    lib_u32 attributes1 = 0u, attributes2 = 0u;

    if (X86_CORE_SOFT_CPU_IS_PAGING) {
        x86_core_soft_cpu_kma_linear_translation translation1, translation2;

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_prepare_physical_linear(context,
            linear, first, write, vpl, &translation1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_prepare_physical_linear(context,
            linear + first, second, write, vpl, &translation2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_commit_physical_linear(context, &translation1, write));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_commit_physical_linear(context, &translation2, write));
        physical1 = translation1.physical;
        physical2 = translation2.physical;
        attributes1 = translation1.attributes;
        attributes2 = translation2.attributes;
    }
    if (write) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, physical1,
            buffer, first, context->memory_access_provenance, attributes1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, physical2,
            buffer + first, second, context->memory_access_provenance, attributes2));
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, physical1,
            buffer, first, context->memory_access_provenance, attributes1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, physical2,
            buffer + first, second, context->memory_access_provenance, attributes2));
    }
}
/* read content from logical */
static void x86_core_soft_cpu_kma_read_linear(x86_core_base_machine_cpu_execution_context *context, lib_u32 linear, lib_uptr rdata, lib_u8 byte, lib_u8 vpl)
{
    const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
    if (x86_core_base_cpu_address_offset(linear) > X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_PAGE_SIZE - byte)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_transfer_cross_page(context, linear, rdata,
            byte, vpl, LIB_FALSE));
    } else {
        lib_u32 physical, attributes;

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(physical = x86_core_soft_cpu_kma_physical_linear(context, linear,
            byte, 0, vpl, &attributes));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, physical, rdata,
            byte, context->memory_access_provenance, attributes));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        !context->preview_mode && context->memory_access_provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA) {
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses != misses)
            ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads;
        if ((byte == 2u || byte == 4u) && (linear & (byte - 1u)) != 0u)
            ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.unaligned_accesses;
    }
}
/* write content to logical */
static void x86_core_soft_cpu_kma_write_linear(x86_core_base_machine_cpu_execution_context *context, lib_u32 linear, lib_uptr rdata, lib_u8 byte, lib_u8 vpl)
{
    if (x86_core_base_cpu_address_offset(linear) > X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_PAGE_SIZE - byte)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_transfer_cross_page(context, linear, rdata,
            byte, vpl, LIB_TRUE));
    } else {
        lib_u32 physical, attributes;

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(physical = x86_core_soft_cpu_kma_physical_linear(context, linear,
            byte, 1, vpl, &attributes));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, physical, rdata,
            byte, context->memory_access_provenance, attributes));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        !context->preview_mode && context->memory_access_provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA &&
        (byte == 2u || byte == 4u) && (linear & (byte - 1u)) != 0u)
        ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.unaligned_accesses;
}
static lib_u8 x86_core_soft_cpu_kma_real_legacy_segment_wrap(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 offset,
    lib_u8 byte)
{
    return offset <= 0x0000ffffu && (lib_u32)byte > 0x00010000u - offset &&
        context != LIB_NULL && !X86_CORE_SOFT_CPU_GET_CR0_PE &&
        (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_8086 ||
         context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_8088 ||
         context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80186 ||
         (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
          (context->memory_access_provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH ||
           context->memory_access_provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH)));
}
/* Intel486 PRM 9.4/9.9.16: segment checks precede #AC, which precedes
 * operand paging. Implicit supervisor references and fetches are exempt. */
static void x86_core_soft_cpu_kma_check_alignment(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear, lib_u8 byte, lib_u8 vpl, lib_u8 force)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        X86_CORE_SOFT_CPU_GET_CR0_PE && !force && vpl == 3u &&
        (X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_AC) != 0u &&
        (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_AM) != 0u &&
        (byte == 2u || byte == 4u || byte == 8u) &&
        (linear & (byte - 1u)) != 0u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_AC(0));
}
/* read content from logical */
static void x86_core_soft_cpu_kma_read_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_uptr rdata, lib_u8 byte, lib_u8 vpl, lib_u8 force)
{
    lib_u32 linear;
    if (x86_core_soft_cpu_kma_real_legacy_segment_wrap(context, offset, byte)) {
        const lib_u8 first = (lib_u8)(0x00010000u - offset);

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, rsreg, offset,
            rdata, first, vpl, force));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, rsreg, 0u,
            rdata + first, byte - first, vpl, force));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(linear = x86_core_soft_cpu_kma_linear_logical(context, rsreg, offset, byte, 0, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context, linear, byte, vpl, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_linear(context, linear, rdata, byte, vpl));
    if (!force) x86_core_soft_cpu_kma_record_access(context, linear, rdata, byte, LIB_FALSE);
}
/* write content to logical */
static void x86_core_soft_cpu_kma_write_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_uptr rdata, lib_u8 byte, lib_u8 vpl, lib_u8 force)
{
    lib_u32 linear;
    if (x86_core_soft_cpu_kma_real_legacy_segment_wrap(context, offset, byte)) {
        const lib_u8 first = (lib_u8)(0x00010000u - offset);

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, rsreg, offset,
            rdata, first, vpl, force));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, rsreg, 0u,
            rdata + first, byte - first, vpl, force));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(linear = x86_core_soft_cpu_kma_linear_logical(context, rsreg, offset, byte, 1, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context, linear, byte, vpl, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_linear(context, linear, rdata, byte, vpl));
    if (!force) x86_core_soft_cpu_kma_record_access(context, linear, rdata, byte, LIB_TRUE);
}
/* test logical accessing */
static void x86_core_soft_cpu_kma_test_linear(x86_core_base_machine_cpu_execution_context *context, lib_u32 linear, lib_u8 byte, lib_u8 write, lib_u8 vpl)
{
    lib_u8 byte1, byte2;
    if (x86_core_base_cpu_address_offset(linear) > X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_PAGE_SIZE - byte))
    {
        byte1 = X86_CORE_SOFT_CPU_GET_PAGE_SIZE - x86_core_base_cpu_address_offset(linear);
        byte2 = byte - byte1;
        {
            x86_core_soft_cpu_kma_linear_translation translation1, translation2;

            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_prepare_physical_linear(context,
                linear, byte1, write, vpl, &translation1));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_prepare_physical_linear(context,
                linear + byte1, byte2, write, vpl, &translation2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_commit_physical_linear(context,
                &translation1, write));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_commit_physical_linear(context,
                &translation2, write));
        }
    }
    else
    {
        byte1 = byte;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_physical_linear(context, linear, byte1, write, vpl, LIB_NULL));
    }
}
static void x86_core_soft_cpu_kma_test_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_u8 byte, lib_u8 write, lib_u8 force)
{
    if (x86_core_soft_cpu_kma_real_legacy_segment_wrap(context, offset, byte)) {
        const lib_u8 first = (lib_u8)(0x00010000u - offset);

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, rsreg, offset,
            first, write, force));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, rsreg, 0u,
            byte - first, write, force));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_linear_logical(context, rsreg, offset, byte, write, force));
}
static void x86_core_soft_cpu_kma_test_access(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_u8 byte, lib_u8 write, lib_u8 vpl, lib_u8 force)
{
    lib_u32 linear;
    if (x86_core_soft_cpu_kma_real_legacy_segment_wrap(context, offset, byte)) {
        const lib_u8 first = (lib_u8)(0x00010000u - offset);

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, rsreg, offset,
            first, write, vpl, force));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, rsreg, 0u,
            byte - first, write, vpl, force));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(linear = x86_core_soft_cpu_kma_linear_logical(context, rsreg, offset, byte, write, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context, linear, byte, vpl, force));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_linear(context, linear, byte, write, vpl));
}

/* general memory accessing */
static void x86_core_soft_cpu_m_read_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, rsreg, offset, rdata, byte, X86_CORE_SOFT_CPU_GET_CPL, 0));
    (void)x86_core_soft_cpu_kma_gpr_destination(context, rdata);
}
static void x86_core_soft_cpu_m_write_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, rsreg, offset, rdata, byte, X86_CORE_SOFT_CPU_GET_CPL, 0));
}
static void x86_core_soft_cpu_m_test_access(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_u8 byte, lib_u8 write)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, rsreg, offset, byte, write, X86_CORE_SOFT_CPU_GET_CPL, 0));
}
static void x86_core_soft_cpu_m_test_logical(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u32 offset, lib_u8 byte, lib_u8 write)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, rsreg, offset, byte, write, 0));
}

static void x86_core_soft_cpu_m_read_rm(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = 0;
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), byte));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), byte));
}
/* A modifying operand must pass write checks before its first data read.
 * Register forms retain the ordinary register read and need no memory probe. */
static void x86_core_soft_cpu_m_read_rmw(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte,
    lib_bool implicit_lock)
{
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
            byte, LIB_TRUE));
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            (implicit_lock || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_begin_memory_lock(context));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, byte));
}
/* Validate the whole logical operand before either scalar transfer. Keep the
 * original bus phases and the sole early-family segment-wrap policy. */
static void x86_core_soft_cpu_m_read_pair(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 first, lib_u8 second)
{
    const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
    lib_u64 low;
    const lib_bool wraps = x86_core_soft_cpu_kma_real_legacy_segment_wrap(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset, first + second);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
        first + second, 0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base + X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
        first, X86_CORE_SOFT_CPU_GET_CPL, 0u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base + X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset + first,
        second, X86_CORE_SOFT_CPU_GET_CPL, 0u));
    if (!wraps)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_linear(context,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base + X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
            first + second, 0u, X86_CORE_SOFT_CPU_GET_CPL));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, first));
    low = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset += first;
    if (wraps)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset =
            X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, second));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = low | (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm << (first * 8u));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.pair_misses += X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses - misses;
}
static void x86_core_soft_cpu_m_write_rm(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), byte));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), byte));
}

/* A masked-zero 486 shift checks its destination but performs no write. */
static void x86_core_soft_cpu_m_write_shift(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 byte, lib_u8 count)
{
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
        (count & 31u) != 0u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, byte));
}

/* segment accessing unit: _s_ */
/* kernel segment accessing */
/* 386/486 descriptor-table bases are linear addresses, subject to paging. */
static void x86_core_soft_cpu_ksa_read_table(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *rtable, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    const lib_u32 base = rtable->sregtype == X86_CORE_SOFT_CPU_SREG_IDTR &&
        !x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) ? 0u :
        rtable->base;

    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_linear(context, base + offset,
            rdata, byte, 0u));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_physical(context, base + offset,
            rdata, byte, context->memory_access_provenance, 0u));
}
static void x86_core_soft_cpu_ksa_write_table(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *rtable, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_linear(context, rtable->base + offset,
            rdata, byte, 0u));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_physical(context, rtable->base + offset,
            rdata, byte, context->memory_access_provenance, 0u));
}
static void x86_core_soft_cpu_ksa_read_idt(x86_core_base_machine_cpu_execution_context *context, lib_u8 intid, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            X86_CORE_SOFT_CPU_MASK_U16(intid * 4 + 3) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.idtr.limit))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_table(context,
            &X86_CORE_SOFT_CPU_STATE.data.idtr, intid * 4u, rdata, 4u));
    }
    else
    {
        if (X86_CORE_SOFT_CPU_MASK_U16(intid * 8 + 7) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.idtr.limit))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_table(context,
            &X86_CORE_SOFT_CPU_STATE.data.idtr, intid * 8u, rdata, 8u));
    }
}
/* Called after the owning GDT/LDT route has checked its selector and limit. */
static void x86_core_soft_cpu_ksa_read_descriptor(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *table, lib_u32 offset, lib_uptr rdata)
{
    const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
    const lib_u32 reads = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads;

    if (table->sregtype == X86_CORE_SOFT_CPU_SREG_LDTR)
        x86_core_soft_cpu_kma_read_logical(context, table, offset, rdata, 8u, 0u, 1u);
    else
        x86_core_soft_cpu_ksa_read_table(context, table, offset, rdata, 8u);
    if (!context->preview_mode) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.descriptor_misses += X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses - misses;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_descriptors += X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads - reads;
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads != reads) {
            lib_u64 descriptor;

            lib_memory_copy(&descriptor, (const void *)rdata, sizeof(descriptor));
            if (X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor))
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.task_gate_miss_mask |= 1u;
        }
    }
}

static void x86_core_soft_cpu_ksa_read_ldt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_STATE.data.ldtr.flagValid ||
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.ldtr.limit))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_descriptor(context,
            &X86_CORE_SOFT_CPU_STATE.data.ldtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ldtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata, 8, 0x00, 1));
}
static void x86_core_soft_cpu_ksa_read_gdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.gdtr.limit))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_descriptor(context,
            &X86_CORE_SOFT_CPU_STATE.data.gdtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_table(context,
            &X86_CORE_SOFT_CPU_STATE.data.gdtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata, 8u));
}
static void x86_core_soft_cpu_ksa_read_xdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_ldt(context, selector, rdata));
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_gdt(context, selector, rdata));
    }
}
static void x86_core_soft_cpu_ksa_write_ldt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.ldtr.limit))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ldtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata, 8, 0x00, 1));
}
static void x86_core_soft_cpu_ksa_write_gdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.gdtr.limit))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_table(context,
        &X86_CORE_SOFT_CPU_STATE.data.gdtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata, 8u));
}
static void x86_core_soft_cpu_ksa_test_write_xdt(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector);
static void x86_core_soft_cpu_ksa_write_xdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    lib_u64 *descriptor = (lib_u64 *)rdata;
    const lib_bool unaccessed = X86_CORE_SOFT_CPU_IS_DESC_USER(*descriptor) && !X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(*descriptor);

    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    /* User descriptors are written only to set Accessed. System descriptors
     * use this route for distinct updates, including the TSS busy bit. */
    if (X86_CORE_SOFT_CPU_IS_DESC_USER(*descriptor))
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(*descriptor))
        {
            return;
        }
        X86_CORE_SOFT_CPU_SET_DESC_USER_ACCESSED(*descriptor);
    }
    if (context->preview_mode)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_test_write_xdt(context, selector));
        return;
    }
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_ldt(context, selector, rdata));
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_gdt(context, selector, rdata));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && unaccessed)
        ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.unaccessed_descriptors;
}
static void x86_core_soft_cpu_ksa_test_write_xdt(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
    {
        if (X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) >
            X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.ldtr.limit))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ldtr,
            X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), 8, 1, 0x00, 1));
    }
    else
    {
        if (X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) >
            X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.gdtr.limit))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.gdtr,
                X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), 8, 1, 0x00, 1));
    }
}
static void x86_core_soft_cpu_ksa_prepare_code_sreg(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector, lib_u8 cpl, x86_core_soft_cpu_data_sreg *rsreg,
    lib_u64 descriptor)
{
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
        !X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_test_write_xdt(context, selector));
    rsreg->flagValid = LIB_TRUE;
    rsreg->selector = (selector & ~X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL) | cpl;
    rsreg->sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
    rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
    rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
    rsreg->limit = (lib_u32)(X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ?
        ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) :
        X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor));
    rsreg->accessed = LIB_TRUE;
    rsreg->seg.executable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor);
    rsreg->seg.exec.defsize = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE32(descriptor);
    rsreg->seg.exec.conform = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor);
    rsreg->seg.exec.readable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor);
}
static void x86_core_soft_cpu_ksa_prepare_stack_sreg(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector, lib_u8 cpl, x86_core_soft_cpu_data_sreg *rsreg,
    lib_u64 descriptor)
{
    if (!X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor) || X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) != cpl ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != cpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(selector & 0xfffcu));
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
        !X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_test_write_xdt(context, selector));
    rsreg->flagValid = LIB_TRUE;
    rsreg->selector = selector;
    rsreg->sregtype = X86_CORE_SOFT_CPU_SREG_STACK;
    rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
    rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
    rsreg->limit = (lib_u32)(X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ?
        ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) :
        X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor));
    rsreg->accessed = LIB_TRUE;
    rsreg->seg.executable = LIB_FALSE;
    rsreg->seg.data.big = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_BIG(descriptor);
    rsreg->seg.data.expdown = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_EXP_DOWN(descriptor);
    rsreg->seg.data.writable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor);
}
/* Clearing PE retains the protected caches. The Am386SXLV real-address
 * data reload also retains the previous limit, as required by HIMEM's
 * extended-memory copy. VM86 and protected compatibility loads keep their
 * existing limits. */
static void x86_core_soft_cpu_ksa_load_real_sreg(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *rsreg,
    lib_u16 selector, lib_u8 vm86)
{
    rsreg->flagValid = LIB_TRUE;
    rsreg->selector = selector;
    rsreg->base = (lib_u32)selector << 4u;
    if (context->smm_active && !X86_CORE_SOFT_CPU_GET_CR0_PE) return;
    if (X86_CORE_SOFT_CPU_GET_CR0_PE || vm86 || rsreg->sregtype != X86_CORE_SOFT_CPU_SREG_DATA ||
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_AM386SXLV)
        rsreg->limit = 0x0000ffffu;
    rsreg->dpl = vm86 ? 3u : 0u;
    rsreg->accessed = LIB_TRUE;
    rsreg->seg.executable = rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_CODE;
    if (rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_CODE) {
        rsreg->seg.exec.defsize = LIB_FALSE;
        rsreg->seg.exec.conform = LIB_FALSE;
        rsreg->seg.exec.readable = LIB_TRUE;
    } else {
        rsreg->seg.data.big = LIB_FALSE;
        rsreg->seg.data.expdown = LIB_FALSE;
        rsreg->seg.data.writable = LIB_TRUE;
    }
}

static lib_bool x86_core_soft_cpu_ksa_compatible_data_reload(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *target,
    lib_u16 selector, lib_u64 descriptor)
{
    x86_core_soft_cpu_data_sreg *const visible[] = {
        &X86_CORE_SOFT_CPU_STATE.data.es, &X86_CORE_SOFT_CPU_STATE.data.ds, &X86_CORE_SOFT_CPU_STATE.data.ss,
        &X86_CORE_SOFT_CPU_STATE.data.fs, &X86_CORE_SOFT_CPU_STATE.data.gs
    };

    if (descriptor != 0u ||
        (context->protected_data_reload_policy !=
             X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE &&
         context->protected_data_reload_policy !=
             X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS))
        return LIB_FALSE;
    for (lib_size index = 0u; index < sizeof(visible) / sizeof(visible[0]); ++index) {
        if (visible[index] == target || !visible[index]->flagValid ||
            visible[index]->sregtype != X86_CORE_SOFT_CPU_SREG_DATA || visible[index]->seg.executable ||
            visible[index]->selector != selector) continue;
        *target = *visible[index];
        target->sregtype = X86_CORE_SOFT_CPU_SREG_DATA;
        target->selector = selector;
        return LIB_TRUE;
    }
    if (context->protected_data_reload_policy ==
        X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_VISIBLE_CACHE_OR_REAL_ADDRESS) {
        x86_core_soft_cpu_ksa_load_real_sreg(context, target, selector, LIB_FALSE);
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static void x86_core_soft_cpu_ksa_check_direct_code(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector, lib_u64 descriptor)
{
    if (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor) ? X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) > X86_CORE_SOFT_CPU_GET_CPL :
        (X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != X86_CORE_SOFT_CPU_GET_CPL || X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_CPL))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
}
static void x86_core_soft_cpu_ksa_load_code_descriptor(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *rsreg, lib_u16 selector, lib_u64 descriptor)
{
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
    rsreg->flagValid = LIB_TRUE;
    rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
    if (X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(descriptor))
        rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
    rsreg->limit = (lib_u32)((X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) : (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor))));
    rsreg->accessed = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor);
    rsreg->seg.executable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor);
    rsreg->seg.exec.defsize = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE32(descriptor);
    rsreg->seg.exec.conform = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor);
    rsreg->seg.exec.readable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor);
    rsreg->selector = (selector & ~X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL) | X86_CORE_SOFT_CPU_GET_CPL;
}
static void x86_core_soft_cpu_ksa_load_sreg(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u16 selector)
{
    lib_u64 descriptor = 0u;
    switch (rsreg->sregtype)
    {
    case X86_CORE_SOFT_CPU_SREG_CODE:
        /* note: privilege checking not performed */
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_code_descriptor(context, rsreg, selector, descriptor));
        }
        else
        {
            x86_core_soft_cpu_ksa_load_real_sreg(context, rsreg, selector,
                X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_EFLAGS_VM);
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_DATA:
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector))
            {
                rsreg->flagValid = LIB_FALSE;
                rsreg->selector = selector;
            }
            else
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
                if (x86_core_soft_cpu_ksa_compatible_data_reload(context, rsreg, selector, descriptor)) {
                    return;
                }
                if (!X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) && !X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor))
                {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
                }
                if (X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) || X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(descriptor))
                {
                    if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
                        X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor))
                    {
                        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
                    }
                }
                if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
                {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
                }
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
                rsreg->flagValid = LIB_TRUE;
                rsreg->selector = selector;
                rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
                rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
                rsreg->limit = (lib_u32)((X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) : (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor))));
                rsreg->accessed = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor);
                rsreg->seg.executable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor);
                if (rsreg->seg.executable)
                {
                    rsreg->seg.exec.defsize = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE32(descriptor);
                    rsreg->seg.exec.conform = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor);
                    rsreg->seg.exec.readable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor);
                }
                else
                {
                    rsreg->seg.data.big = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_BIG(descriptor);
                    rsreg->seg.data.expdown = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_EXP_DOWN(descriptor);
                    rsreg->seg.data.writable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor);
                }
            }
        }
        else
        {
            x86_core_soft_cpu_ksa_load_real_sreg(context, rsreg, selector,
                X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_EFLAGS_VM);
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_STACK:
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
            if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) != X86_CORE_SOFT_CPU_GET_CPL)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            if (!X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
            }
            if (X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != X86_CORE_SOFT_CPU_GET_CPL)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
            }
            if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(selector & 0xfffcu));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            rsreg->flagValid = LIB_TRUE;
            rsreg->selector = selector;
            rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
            rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
            rsreg->limit = (lib_u32)((X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) : (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor))));
            rsreg->accessed = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor);
            rsreg->seg.executable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor);
            rsreg->seg.data.big = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_BIG(descriptor);
            rsreg->seg.data.expdown = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_EXP_DOWN(descriptor);
            rsreg->seg.data.writable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor);
        }
        else
        {
            x86_core_soft_cpu_ksa_load_real_sreg(context, rsreg, selector,
                X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_EFLAGS_VM);
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_TR:
        if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_GET_CPL)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
        if (!X86_CORE_SOFT_CPU_IS_DESC_TSS_AVL(descriptor))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
        }
        if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
        }
        X86_CORE_SOFT_CPU_SET_DESC_TSS_BUSY(descriptor);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
        rsreg->flagValid = LIB_TRUE;
        rsreg->selector = selector;
        rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
        rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
        rsreg->limit = (lib_u32)((X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12 | 0x0fff) : (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor))));
        rsreg->sys.type = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor);
        break;
    case X86_CORE_SOFT_CPU_SREG_LDTR:
        if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_GET_CPL)
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector))
        {
            rsreg->flagValid = LIB_FALSE;
            rsreg->selector = selector;
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            if (!X86_CORE_SOFT_CPU_IS_DESC_LDT(descriptor))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
            }
            if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
            }
            rsreg->flagValid = LIB_TRUE;
            rsreg->selector = selector;
            rsreg->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
            rsreg->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
            rsreg->limit = (lib_u32)((X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12 | 0x0fff) : (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor))));
            rsreg->sys.type = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor);
        }
        break;
    case X86_CORE_SOFT_CPU_SREG_GDTR:
    case X86_CORE_SOFT_CPU_SREG_IDTR:
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}

/* regular segment accessing */
static lib_u8 x86_core_soft_cpu_s_check_selector(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector)
{
    /* 0 = succ, 1 = fail */
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector) ||
        (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector) && !X86_CORE_SOFT_CPU_STATE.data.ldtr.flagValid))
    {
        return LIB_TRUE;
    }
    if (X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) + 7) >
        (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector) ? X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_STATE.data.ldtr.limit) : X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_STATE.data.gdtr.limit)))
    {
        return LIB_TRUE;
    }
    return LIB_FALSE;
}
static void x86_core_soft_cpu_s_read_idt(x86_core_base_machine_cpu_execution_context *context, lib_u8 intid, lib_uptr rdata)
{
    const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
    x86_core_soft_cpu_ksa_read_idt(context, intid, rdata);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode) {
        const lib_u32 accepted = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses - misses;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.idt_misses += accepted;
        if (accepted != 0u && X86_CORE_SOFT_CPU_GET_CR0_PE && !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            lib_u64 descriptor;
            lib_memory_copy(&descriptor, (const void *)rdata, sizeof(descriptor));
            if (X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor)) X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.task_gate_miss_mask |= 1u;
        }
    }
}
static void x86_core_soft_cpu_s_read_xdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_xdt(context, selector, rdata));
}
static void x86_core_soft_cpu_s_read_tss(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses;
    const lib_u32 reads = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads;
    x86_core_soft_cpu_kma_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.tr, offset, rdata, byte, 0, 1);
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && !context->preview_mode) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.tss_field_misses += X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.data_misses - misses;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_tss_fields += X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_reads - reads;
    }
}
static void x86_core_soft_cpu_s_read_es(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.es, offset, rdata, byte));
}
static void x86_core_soft_cpu_s_read_cs(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
        offset = X86_CORE_SOFT_CPU_MASK_U16(offset);
    lib_u32 linear = X86_CORE_SOFT_CPU_STATE.data.cs.base + offset;
    lib_u32 prefetch_offset;
    lib_u32 instruction_offset = offset - X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.receip;
    const lib_bool protected_arch = x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile);
    const lib_u8 length_limit = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 ? 10u : 15u;
    if (!protected_arch) instruction_offset = X86_CORE_SOFT_CPU_MASK_U16(instruction_offset);
    const lib_u32 instruction_end = instruction_offset + byte;
    const lib_bool instruction_wraps = instruction_end < instruction_offset;
    if (protected_arch && (instruction_wraps || instruction_end > length_limit)) {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (context->prefetch_valid && linear >= context->prefetch_linear &&
        (prefetch_offset = linear - context->prefetch_linear) <=
            context->prefetch_count && byte <= context->prefetch_count -
            prefetch_offset) {
        lib_memory_copy((void *)rdata, context->prefetch_bytes + prefetch_offset,
            byte);
        /* ExecPrefetch recorded this suffix. A crossing fetch can extend
         * the record and replace part of it, so require the original end. */
        const lib_u32 start = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear - context->prefetch_linear;
        if (start + instruction_offset == prefetch_offset &&
            start + X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen == context->prefetch_count)
            return;
    } else {
        const x86_core_base_cpu_memory_access_provenance previous = context->memory_access_provenance;
        context->memory_access_provenance = X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH;
        x86_core_soft_cpu_kma_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.cs, offset, rdata, byte,
            X86_CORE_SOFT_CPU_GET_CPL, 1);
        context->memory_access_provenance = previous;
    }
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && !instruction_wraps &&
        instruction_end <= sizeof(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes)) {
        lib_memory_copy(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes + instruction_offset,
            (const void *)rdata, byte);
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen < instruction_end)
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen = instruction_end;
    }
}
static void x86_core_soft_cpu_s_read_ss(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss, offset, rdata, byte));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->instruction_in_progress && !context->preview_mode)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_stack_access = LIB_TRUE;
}
static void x86_core_soft_cpu_s_write_xdt(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector, lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_write_xdt(context, selector, rdata));
}
static void x86_core_soft_cpu_s_write_tss(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.tr,
        offset, rdata, byte, 0, 1));
}
static void x86_core_soft_cpu_s_write_es(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.es, offset, rdata, byte));
}
static void x86_core_soft_cpu_s_write_ss(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss, offset, rdata, byte));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->instruction_in_progress && !context->preview_mode)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_stack_access = LIB_TRUE;
}
static void x86_core_soft_cpu_s_test_tss(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.tr, offset, byte, 0, 1));
}
static void x86_core_soft_cpu_s_test_cs(x86_core_base_machine_cpu_execution_context *context, lib_u32 offset, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.cs, offset, byte, 0, 1));
}
static void x86_core_soft_cpu_s_test_ss_push(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            X86_CORE_SOFT_CPU_STATE.data.sp && X86_CORE_SOFT_CPU_STATE.data.sp < byte)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ss, x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 0u - byte, 16u), byte, 1));
        break;
    case 4:
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            X86_CORE_SOFT_CPU_STATE.data.esp && X86_CORE_SOFT_CPU_STATE.data.esp < byte)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ss, x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, 0u - byte, 32u), byte, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
/* Ordinary instruction admission checks segments only. Page/provider effects
 * stay ordered at the scalar transfer; inner gates retain translated probes. */
static void x86_core_soft_cpu_s_test_ss_frame(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 width, lib_u16 elements, lib_u16 allocation, lib_bool write)
{
    const lib_u8 bits = X86_CORE_SOFT_CPU_GET_STACK_SIZE == 2 ? 16u : 32u;
    lib_u32 stack = x86_core_base_cpu_data_field(X86_CORE_SOFT_CPU_STATE.data.esp, 0u, bits);
    lib_u16 index;

    for (index = 0u; index < elements; ++index)
    {
        if (write)
        {
            if (X86_CORE_SOFT_CPU_IS_PROTECTED && stack && stack < width)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
            stack = x86_core_base_cpu_address_add(stack, 0u - width, bits);
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
            stack, width, write));
        if (!write) stack = x86_core_base_cpu_address_add(stack, width, bits);
    }
    if (X86_CORE_SOFT_CPU_IS_PROTECTED && allocation)
    {
        if (stack && stack < allocation)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        stack = x86_core_base_cpu_address_add(stack, 0u - allocation, bits);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
            stack, 0u, LIB_TRUE));
    }
}

static void x86_core_soft_cpu_s_test_stack_frame_16(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *stack, lib_u16 sp, lib_u8 words,
    lib_u8 cpl)
{
    lib_u8 index;

    for (index = 0; index < words; ++index)
    {
        if (sp && sp < 2u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        sp = x86_core_base_cpu_address_add(sp, 0u - 2u, 16u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, stack, sp, 2u, 1,
            cpl, 1));
    }
}
static void x86_core_soft_cpu_s_test_stack_frame_32(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *stack, lib_u32 esp, lib_u8 dwords,
    lib_u8 cpl)
{
    lib_u8 index;

    for (index = 0u; index < dwords; ++index)
    {
        if (stack->seg.data.big) {
            if (esp && esp < 4u)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
            esp = x86_core_base_cpu_address_add(esp, 0u - 4u, 32u);
        }
        else {
            lib_u16 sp = X86_CORE_SOFT_CPU_MASK_U16(esp);

            if (sp && sp < 4u)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
            esp = x86_core_base_cpu_address_add(sp, 0u - 4u, 16u);
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, stack, esp, 4u, 1,
            cpl, 1));
    }
}
static void x86_core_soft_cpu_s_test_ss_pop(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ss, X86_CORE_SOFT_CPU_STATE.data.sp, byte, 0));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ss, X86_CORE_SOFT_CPU_STATE.data.esp, byte, 0));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_s_test_ss_iret_pop_286(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 offset;

    /* Intel's 80286 IRET real-mode exception is tied to an individual pop
     * beginning at FFFFh.  Its three words may therefore start at FFFEh,
     * 0000h, and 0002h.  RET and other stack instructions retain their own
     * documented boundary rules through the general frame preflight. */
    for (offset = 0u; offset < 6u; offset += 2u) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
            x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, offset, 16u), 2u, 0));
    }
}
static void x86_core_soft_cpu_s_peek_ss_pop(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 offset, lib_uptr rdata, lib_u8 byte)
{
    lib_u32 cesp;

    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        cesp = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.sp + offset);
        break;
    case 4:
        cesp = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, offset, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_ss(context, cesp, rdata, byte));
}
static void x86_core_soft_cpu_s_load_sreg(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_u16 selector)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, rsreg, selector));
}
static void x86_core_soft_cpu_s_load_gdtr(x86_core_base_machine_cpu_execution_context *context, lib_u32 base, lib_u16 limit, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_STATE.data.gdtr.limit = limit;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_STATE.data.gdtr.base = X86_CORE_SOFT_CPU_MASK_U24(base);
        break;
    case 4:
        X86_CORE_SOFT_CPU_STATE.data.gdtr.base = X86_CORE_SOFT_CPU_MASK_U32(base);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_s_load_idtr(x86_core_base_machine_cpu_execution_context *context, lib_u32 base, lib_u16 limit, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_STATE.data.idtr.limit = limit;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_STATE.data.idtr.base = X86_CORE_SOFT_CPU_MASK_U24(base);
        break;
    case 4:
        X86_CORE_SOFT_CPU_STATE.data.idtr.base = X86_CORE_SOFT_CPU_MASK_U32(base);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_s_load_ldtr(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector)
{
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.ldtr, selector));
}
static void x86_core_soft_cpu_s_load_tr(x86_core_base_machine_cpu_execution_context *context, lib_u16 selector)
{
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(selector & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.tr, selector));
}
static void x86_core_soft_cpu_s_load_cr0_msw(x86_core_base_machine_cpu_execution_context *context, lib_u16 msw)
{
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        X86_CORE_SOFT_CPU_STATE.data.cr0 = (X86_CORE_SOFT_CPU_STATE.data.cr0 & 0xfffffff0) | (msw & 0x000f);
    }
    else
    {
        X86_CORE_SOFT_CPU_STATE.data.cr0 = (X86_CORE_SOFT_CPU_STATE.data.cr0 & 0xfffffff0) | (msw & 0x000e) | 0x01;
    }
}
static void x86_core_soft_cpu_s_write_cr0(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 value)
{
    lib_u32 mutable_mask = X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_MP |
        X86_CORE_BASE_VCPU_CR0_EM | X86_CORE_BASE_VCPU_CR0_TS | X86_CORE_BASE_VCPU_CR0_ET | X86_CORE_BASE_VCPU_CR0_PG;
    const lib_bool is486 = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX;

    if (is486)
    {
        mutable_mask |= X86_CORE_BASE_VCPU_CR0_NE | X86_CORE_BASE_VCPU_CR0_WP | X86_CORE_BASE_VCPU_CR0_AM |
            X86_CORE_BASE_VCPU_CR0_NW | X86_CORE_BASE_VCPU_CR0_CD;
        /* Intel486 developer manual Tables 4-2 and 4-3. */
        if (((value & X86_CORE_BASE_VCPU_CR0_PG) && !(value & X86_CORE_BASE_VCPU_CR0_PE)) ||
            ((value & X86_CORE_BASE_VCPU_CR0_NW) && !(value & X86_CORE_BASE_VCPU_CR0_CD)))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        /* ET is fixed at one. Unspecified reserved bits retain no data;
         * they are not an additional architectural fault condition. */
        value = (value & mutable_mask) | X86_CORE_BASE_VCPU_CR0_ET;
    }
    else if ((value & ~mutable_mask) != (X86_CORE_SOFT_CPU_STATE.data.cr0 & ~mutable_mask))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    if (X86_CORE_SOFT_CPU_BIT_IS_SET(value, X86_CORE_BASE_VCPU_CR0_PG) &&
        !X86_CORE_SOFT_CPU_BIT_IS_SET(value, X86_CORE_BASE_VCPU_CR0_PE))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    /* On 80386 a privileged MOV CR0 may clear PE. The following far jump
     * supplies the real-address CS cache transition. A PG change also
     * invalidates bytes fetched through the former translation context. */
    if ((X86_CORE_SOFT_CPU_STATE.data.cr0 ^ value) & X86_CORE_BASE_VCPU_CR0_PG) {
        x86_core_soft_cpu_execution_invalidate_prefetch(context);
        x86_core_soft_cpu_execution_invalidate_tlb(context);
    }
    X86_CORE_SOFT_CPU_STATE.data.cr0 = value;
}
static void x86_core_soft_cpu_s_write_cr3(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 value)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
    {
        /* The directory base is page aligned; PWT and PCD remain controls. */
        value &= X86_CORE_SOFT_CPU_VCPU_CR3_BASE | X86_CORE_SOFT_CPU_VCPU_CR3_PWT | X86_CORE_SOFT_CPU_VCPU_CR3_PCD;
    }
    else if (value & ~X86_CORE_SOFT_CPU_VCPU_CR3_BASE)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    /* A new directory changes the translation context of queued bytes. */
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    x86_core_soft_cpu_execution_invalidate_tlb(context);
    X86_CORE_SOFT_CPU_STATE.data.cr3 = value;
}
static void x86_core_soft_cpu_s_load_cs(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.cs, newcs));
}
/* portid accessing unit */
/* kernel portid accessing */
static void x86_core_soft_cpu_kpa_test_iomap(x86_core_base_machine_cpu_execution_context *context, lib_u16 portid, lib_u8 byte)
{
    lib_u16 iomap_base;
    lib_u32 bitmap_offset;
    lib_u32 checked_port;
    lib_u8 bitmap_byte;

    if (byte != 1u && byte != 2u && byte != 4u) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
    }
    if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) ||
        !X86_CORE_SOFT_CPU_STATE.data.tr.flagValid ||
        X86_CORE_SOFT_CPU_STATE.data.tr.sys.type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (X86_CORE_SOFT_CPU_MASK_U32(portid) + byte > (lib_u32)LIB_UINT16_MAX + 1u) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    if (X86_CORE_SOFT_CPU_STATE.data.tr.limit < 0x67u) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 0x66u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(iomap_base), 2u));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        lib_u16 bitmap;
        bitmap_offset = X86_CORE_SOFT_CPU_MASK_U32(iomap_base) + (portid >> 3u);
        if (bitmap_offset + 1u > X86_CORE_SOFT_CPU_STATE.data.tr.limit) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, bitmap_offset,
            X86_CORE_SOFT_CPU_REFERENCE_OF(bitmap), 2u));
        if (((bitmap >> (portid & 7u)) & ((1u << byte) - 1u)) != 0u) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        return;
    }
    for (checked_port = portid; checked_port < X86_CORE_SOFT_CPU_MASK_U32(portid) +
            byte; ++checked_port) {
        bitmap_offset = X86_CORE_SOFT_CPU_MASK_U32(iomap_base) +
            (checked_port >> 3u);
        if (bitmap_offset > X86_CORE_SOFT_CPU_STATE.data.tr.limit) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, bitmap_offset,
            X86_CORE_SOFT_CPU_REFERENCE_OF(bitmap_byte), 1u));
        if (X86_CORE_SOFT_CPU_BIT_IS_SET(bitmap_byte, 1u << (checked_port & 7u))) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
    }
}
static void x86_core_soft_cpu_kpa_test_mode(x86_core_base_machine_cpu_execution_context *context, lib_u16 portid, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_GET_CR0_PE && (X86_CORE_SOFT_CPU_GET_CPL > (lib_u8)X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL || X86_CORE_SOFT_CPU_GET_EFLAGS_VM))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kpa_test_iomap(context, portid, byte));
    }
}
static void x86_core_soft_cpu_smm_record_io(x86_core_base_machine_cpu_execution_context *context)
{
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) return;
    context->io_restart_valid = LIB_TRUE;
    context->io_restart_eip = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip;
    context->io_restart_esi = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.esi;
    context->io_restart_ecx = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.ecx;
    context->io_restart_edi = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.edi;
}

/* Port operands use the same low-byte-first register layout as split cycles. */
static void x86_core_soft_cpu_p_transfer_cycle(x86_core_base_machine_cpu_execution_context *context, lib_bool write,
    lib_u16 portid, lib_uptr rdata, lib_u8 byte)
{
    lib_u32 value = 0u;
    lib_bool buffered = LIB_FALSE;

    if (write) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_ref(context, rdata, X86_CORE_SOFT_CPU_REFERENCE_OF(value), byte));
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            (X86_CORE_SOFT_CPU_STATE.data.cr0 & X86_CORE_BASE_VCPU_CR0_CD) == 0u &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep != X86_CORE_SOFT_CPU_PREFIX_REP_NONE) {
            const lib_u8 opcode = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[
                x86_core_soft_cpu_instruction_prefix_count(context, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data)];

            buffered = opcode == 0x6eu || opcode == 0x6fu;
        }
        if (buffered) x86_core_soft_cpu_bus_prepare_write(context);
        else x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
    } else {
        x86_core_soft_cpu_bus_prepare_read(context, LIB_TRUE);
    }
    x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN,
        X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT, portid, byte, write,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA);
    if (context->bus->ports.transfer(context->bus_context, portid, byte,
            write, &value) != LIB_STATUS_OK) {
        x86_core_soft_cpu_kma_publish_external_cycle(context, X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL,
            X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT, portid, byte, write,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(portid));
    }
    if (!write)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, rdata, X86_CORE_SOFT_CPU_REFERENCE_OF(value), byte));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagIgnore = LIB_TRUE;
    x86_core_soft_cpu_smm_record_io(context);
    context->bus->ports.complete(context->bus_context, portid, byte, write);
    const lib_u64 wait_ticks = x86_core_soft_cpu_kma_publish_external_cycle(context,
        X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT, X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT,
        portid, byte, write, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA);
    if (write)
        x86_core_soft_cpu_bus_write_complete(context, 0u, byte, wait_ticks, LIB_FALSE, buffered);
    else
        x86_core_soft_cpu_bus_read_complete(context, 0u, byte, wait_ticks);
}

static void x86_core_soft_cpu_p_transfer(x86_core_base_machine_cpu_execution_context *context, lib_bool write,
    lib_u16 portid, lib_uptr rdata, lib_u8 byte)
{
    const lib_bool sxlv = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kpa_test_mode(context, portid, byte));
    if (byte != 1u && byte != 2u && byte != 4u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
    if (sxlv || (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            byte == 2u && (portid & 1u))) {
        /* SXLV stages reads until all lanes succeed. V30 exposes each accepted byte. */
        lib_u32 value = 0u;
        const lib_bool staged = sxlv && !write;
        const lib_uptr operand = staged ? X86_CORE_SOFT_CPU_REFERENCE_OF(value) : rdata;
        for (lib_u8 done = 0u; done < byte;) {
            const lib_u16 port = (lib_u16)(portid + done);
            const lib_u8 part = x86_core_soft_cpu_kma_word_bus_part(port, byte - done);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer_cycle(context, write, port, operand + done, part));
            done += part;
        }
        if (staged)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, rdata, X86_CORE_SOFT_CPU_REFERENCE_OF(value), byte));
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer_cycle(context, write, portid, rdata, byte));
    }
}

/* decoding unit */
/* kernel decoding function */
static lib_bool x86_core_soft_cpu_kdf_is_nec_escape(x86_core_base_cpu_profile profile, lib_u8 opcode)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        (opcode == 0x66u || opcode == 0x67u || (opcode >= 0xd8u && opcode <= 0xdfu));
}

static lib_bool x86_core_soft_cpu_kdf_conversion_literal_valid(x86_core_base_cpu_profile profile,
    lib_u8 literal)
{
    return profile != X86_CORE_BASE_CPU_PROFILE_V30 || literal == 0x0au;
}

static void x86_core_soft_cpu_kdf_skip(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_STATE.data.eip += byte);
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U16(
            X86_CORE_SOFT_CPU_STATE.data.eip + byte));
    context->prefetch_expected_linear = X86_CORE_SOFT_CPU_STATE.data.cs.base + X86_CORE_SOFT_CPU_STATE.data.eip;
    context->prefetch_expected_valid = LIB_TRUE;
}
static void x86_core_soft_cpu_kdf_code(x86_core_base_machine_cpu_execution_context *context, lib_uptr rdata, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, rdata, byte));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_skip(context, byte));
}
/* ModR/M register numbers follow encoding order, not CPU image order.
 * Word and dword registers share an address. Byte codes 4..7 name AH..BH. */
static lib_uptr x86_core_soft_cpu_kdf_gpr(x86_core_soft_cpu_data *cpu, lib_u8 code, lib_u8 width)
{
    static const lib_u8 wide[] = {
        lib_offsetof(x86_core_soft_cpu_data, eax), lib_offsetof(x86_core_soft_cpu_data, ecx),
        lib_offsetof(x86_core_soft_cpu_data, edx), lib_offsetof(x86_core_soft_cpu_data, ebx),
        lib_offsetof(x86_core_soft_cpu_data, esp), lib_offsetof(x86_core_soft_cpu_data, ebp),
        lib_offsetof(x86_core_soft_cpu_data, esi), lib_offsetof(x86_core_soft_cpu_data, edi)
    };
    static const lib_u8 bytes[] = {
        lib_offsetof(x86_core_soft_cpu_data, al), lib_offsetof(x86_core_soft_cpu_data, cl),
        lib_offsetof(x86_core_soft_cpu_data, dl), lib_offsetof(x86_core_soft_cpu_data, bl),
        lib_offsetof(x86_core_soft_cpu_data, ah), lib_offsetof(x86_core_soft_cpu_data, ch),
        lib_offsetof(x86_core_soft_cpu_data, dh), lib_offsetof(x86_core_soft_cpu_data, bh)
    };

    return (lib_uptr)cpu + (width == 1u ? bytes[code] : wide[code]);
}

static void x86_core_soft_cpu_kdf_modrm_register(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 code, lib_u8 width, lib_uptr *reference, lib_u64 *value)
{
    const lib_uptr address = x86_core_soft_cpu_kdf_gpr(&X86_CORE_SOFT_CPU_STATE.data, code, width);

    /* These destinations are decoded operands, never architectural writes. */
    switch (width) {
    case 1u: lib_memory_copy(value, (const void *)address, 1u); break;
    case 2u: lib_memory_copy(value, (const void *)address, 2u); break;
    case 4u: lib_memory_copy(value, (const void *)address, 4u); break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(width));
        return;
    }
    *reference = address;
}

static void x86_core_soft_cpu_kdf_modrm_with_mod_quirk(x86_core_base_machine_cpu_execution_context *context, lib_u8 regbyte, lib_u8 rmbyte, lib_u8 ignore_mod)
{
    lib_u32 displacement = 0u;
    lib_u8 modrm = 0u;
    lib_u8 sib = 0u;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_modrm = modrm;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem = LIB_TRUE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg = LIB_NULL;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset = 0;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = 0;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)LIB_NULL;
    /* The normal architecture requires MOD=11 for MOV CR. Selected original
     * 80386 silicon instead takes only the r/m register bits: no effective
     * address, SIB, displacement, or memory operation is decoded. */
    if (!ignore_mod && x86_core_base_cpu_decode_mod(modrm) != 3u) {
        const lib_u8 width = X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE;
        if (x86_core_base_cpu_decode_sib(modrm, width)) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(sib), 1u));
        }
        const x86_core_base_cpu_decode_ea ea = x86_core_base_cpu_decode_address(modrm, sib, width);
        if (ea.displacement) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(displacement), ea.displacement));
        }
        const lib_u32 base = ea.base == X86_CORE_BASE_CPU_DECODE_NONE ? 0u :
            *(const lib_u32 *)x86_core_soft_cpu_kdf_gpr(&X86_CORE_SOFT_CPU_STATE.data, ea.base, 4u);
        const lib_u32 index = ea.index == X86_CORE_BASE_CPU_DECODE_NONE ? 0u :
            *(const lib_u32 *)x86_core_soft_cpu_kdf_gpr(&X86_CORE_SOFT_CPU_STATE.data, ea.index, 4u);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset = x86_core_base_cpu_decode_offset(ea, base, index, displacement, width);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg = ea.base == 4u || ea.base == 5u ?
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_indexed = ea.index != X86_CORE_BASE_CPU_DECODE_NONE;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_displacement = ea.displacement != 0u;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_base_mask = ea.base == X86_CORE_BASE_CPU_DECODE_NONE ?
                0u : (lib_u8)(1u << ea.base);
        }
    }
    if (ignore_mod || x86_core_base_cpu_decode_mod(modrm) == 3u) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem = LIB_FALSE;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm_register(context, x86_core_base_cpu_decode_rm(modrm), rmbyte,
            &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
    }
    if (regbyte == 0u) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = x86_core_base_cpu_decode_reg(modrm);
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm_register(context, x86_core_base_cpu_decode_reg(modrm), regbyte,
            &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr));
    }
}
static void x86_core_soft_cpu_kdf_modrm(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 regbyte, lib_u8 rmbyte)
{
    x86_core_soft_cpu_kdf_modrm_with_mod_quirk(context, regbyte, rmbyte, LIB_FALSE);
}

static void x86_core_soft_cpu_kdf_modrm_creg(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_kdf_modrm_with_mod_quirk(context, 0, 4,
        context->cpu_80386_cr_mov_ignores_mod);
}
static void x86_core_soft_cpu_d_imm(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm = 0;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), byte));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_immediate = LIB_TRUE;
}
static void x86_core_soft_cpu_d_opcode_imm(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    /* A complete prefetched pair cannot fault between opcode and immediate.
     * Keep the intermediate IP for wrapped, prefixed or bus-visible reads. */
    if (byte == 1u && context->prefetch_valid && X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen >= 2u &&
        X86_CORE_SOFT_CPU_STATE.data.eip == X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.receip &&
        (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) || X86_CORE_SOFT_CPU_STATE.data.eip < 0xffffu) &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear - context->prefetch_linear +
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen == context->prefetch_count) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[1];
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_immediate = LIB_TRUE;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_skip(context, 2u));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_skip(context, 1u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, byte));
}
static void x86_core_soft_cpu_d_moffs(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem = LIB_TRUE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset = 0;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset), 2));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_code(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset), 4));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_d_modrm_sreg(x86_core_base_machine_cpu_execution_context *context, lib_u8 rmbyte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm(context, 0, rmbyte));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = LIB_NULL;
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.es;
        break;
    case 1:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.cs;
        break;
    case 2:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.ss;
        break;
    case 3:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.ds;
        break;
    case 4:
        if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.fs;
        break;
    case 5:
        if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg = &X86_CORE_SOFT_CPU_STATE.data.gs;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    }
}
static void x86_core_soft_cpu_d_modrm_ea(x86_core_base_machine_cpu_execution_context *context, lib_u8 regbyte, lib_u8 rmbyte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm(context, regbyte, rmbyte));
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
}
static void x86_core_soft_cpu_d_modrm_table_memory(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 modrm)
{
    /* Reject a register form before the six-byte memory operand is decoded. */
    if (x86_core_base_cpu_decode_mod(modrm) == 3)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, 0, 6));
}
/* Store one six-byte SGDT/SIDT pseudo-descriptor after a complete write check.
 * The 80286 manual calls byte six undefined, but physical 80286 software
 * observes FF there to distinguish a 286 from a 386.  Later processors keep
 * the complete 32-bit table base in this six-byte form. */
static void x86_core_soft_cpu_m_write_table_pseudo_descriptor(
    x86_core_base_machine_cpu_execution_context *context, lib_u16 limit,
    lib_u32 base)
{
    lib_u8 image[6];
    image[0] = X86_CORE_SOFT_CPU_MASK_U8(limit);
    image[1] = X86_CORE_SOFT_CPU_MASK_U8(limit >> 8u);
    image[2] = X86_CORE_SOFT_CPU_MASK_U8(base);
    image[3] = X86_CORE_SOFT_CPU_MASK_U8(base >> 8u);
    image[4] = X86_CORE_SOFT_CPU_MASK_U8(base >> 16u);
    image[5] = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 ?
        0xffu : X86_CORE_SOFT_CPU_MASK_U8(base >> 24u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
        6, LIB_TRUE));
    /* PRM 9.9.16: the dword base follows the word limit; an address
     * 2 modulo 4 aligns both fields of the stored pseudo-descriptor. */
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base +
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset + 2u, 4u, X86_CORE_SOFT_CPU_GET_CPL, 0u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
        6, LIB_TRUE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
        (lib_uptr)image, 6));
}
static void x86_core_soft_cpu_d_modrm(x86_core_base_machine_cpu_execution_context *context, lib_u8 regbyte, lib_u8 rmbyte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm(context, regbyte, rmbyte));
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem && X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
}

/* execution control unit: _e_ */
/* kernel execution control */
static void x86_core_soft_cpu_kec_push(x86_core_base_machine_cpu_execution_context *context, lib_uptr rdata, lib_u8 byte)
{
    lib_u32 cesp;
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            X86_CORE_SOFT_CPU_STATE.data.sp && X86_CORE_SOFT_CPU_STATE.data.sp < byte)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        cesp = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 0u - byte, 16u);
        break;
    case 4:
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            X86_CORE_SOFT_CPU_STATE.data.esp && X86_CORE_SOFT_CPU_STATE.data.esp < byte)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(0));
        cesp = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, 0u - byte, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_ss(context, cesp, rdata, byte));
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 0u - byte, 16u);
        break;
    case 4:
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, 0u - byte, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_kec_pop(x86_core_base_machine_cpu_execution_context *context, lib_uptr rdata, lib_u8 byte)
{
    lib_u32 cesp;
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        cesp = X86_CORE_SOFT_CPU_STATE.data.sp;
        break;
    case 4:
        cesp = X86_CORE_SOFT_CPU_STATE.data.esp;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_ss(context, cesp, rdata, byte));
    if (rdata != X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esp))
    {
        switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, byte, 16u);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, byte, 32u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_kec_call_far(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte, lib_u64 descriptor)
{
    lib_u32 oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    x86_core_soft_cpu_data_sreg ccs = X86_CORE_SOFT_CPU_STATE.data.cs;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 4));
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_code_descriptor(context, &ccs, newcs, descriptor));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ip), 2));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 8));
        neweip = X86_CORE_SOFT_CPU_MASK_U32(neweip);
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_code_descriptor(context, &ccs, newcs, descriptor));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eip), 4));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    X86_CORE_SOFT_CPU_STATE.data.cs = ccs;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
}
static void x86_core_soft_cpu_kec_call_near(x86_core_base_machine_cpu_execution_context *context, lib_u32 neweip, lib_u8 byte)
{
    switch (byte)
    {
    case 2:
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_cs(context, neweip, 0x01));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ip), 2));
        break;
    case 4:
        neweip = X86_CORE_SOFT_CPU_MASK_U32(neweip);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_cs(context, neweip, 0x01));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eip), 4));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
}
static void x86_core_soft_cpu_kec_jmp_far(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte, lib_u64 descriptor)
{
    x86_core_soft_cpu_data_sreg ccs = X86_CORE_SOFT_CPU_STATE.data.cs;
    switch (byte)
    {
    case 2:
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        break;
    case 4:
        neweip = X86_CORE_SOFT_CPU_MASK_U32(neweip);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_code_descriptor(context, &ccs, newcs, descriptor));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
    X86_CORE_SOFT_CPU_STATE.data.cs = ccs;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
}
static void x86_core_soft_cpu_kec_jmp_near(x86_core_base_machine_cpu_execution_context *context, lib_u32 neweip, lib_u8 byte)
{
    switch (byte)
    {
    case 2:
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        break;
    case 4:
        neweip = X86_CORE_SOFT_CPU_MASK_U32(neweip);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_cs(context, neweip, 0x01));
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
}
static void x86_core_soft_cpu_kec_ret_far(x86_core_base_machine_cpu_execution_context *context, lib_u32 newcs, lib_u32 neweip, lib_u16 parambyte, lib_u16 byte, lib_u64 descriptor)
{
    x86_core_soft_cpu_data_sreg ccs = X86_CORE_SOFT_CPU_STATE.data.cs;
    switch (byte)
    {
    case 2:
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        break;
    case 4:
        neweip = X86_CORE_SOFT_CPU_MASK_U32(neweip);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_code_descriptor(context, &ccs, newcs, descriptor));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
    X86_CORE_SOFT_CPU_STATE.data.cs = ccs;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, parambyte, 16u);
        break;
    case 4:
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, parambyte, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_kec_ret_near(x86_core_base_machine_cpu_execution_context *context, lib_u16 parambyte, lib_u8 byte)
{
    lib_u32 neweip = 0;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_cs(context, neweip, 0x01));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_cs(context, neweip, 0x01));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, parambyte, 16u);
        break;
    case 4:
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, parambyte, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
/* sub execution routine */
static void x86_core_soft_cpu_ser_call_far_real(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_call_far(context, newcs, neweip, byte, 0u));
}
static void x86_core_soft_cpu_ser_check_call_gate_stack_sreg(
    x86_core_base_machine_cpu_execution_context *context, lib_u16 selector,
    lib_u8 target_cpl, lib_uptr out_descriptor)
{
    lib_u64 descriptor;

    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector) ||
        X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) != target_cpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor) ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != target_cpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_SS(selector & 0xfffcu));
    lib_memory_copy((void *)out_descriptor, (void *)X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor),
        sizeof(descriptor));
}
static void x86_core_soft_cpu_ser_call_far_call_gate_32(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 gate_selector, lib_u64 gate_desc)
{
    lib_u64 code_desc;
    lib_u64 ss_desc;
    lib_u16 newcs;
    lib_u16 newss;
    lib_u16 oldcs;
    lib_u16 oldss;
    lib_u32 newesp;
    lib_u32 oldeip;
    lib_u32 oldesp;
    lib_u32 oldcs_frame;
    lib_u32 oldss_frame;
    lib_u32 parameters[31];
    lib_u8 oldcpl;
    lib_u8 target_cpl;
    lib_u8 parameter_count;
    lib_u8 index;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED || X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE32(gate_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    if (X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < oldcpl ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(gate_selector))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(gate_selector & 0xfffcu));
    newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newcs))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > oldcpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    target_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc);
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    oldss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
    oldeip = X86_CORE_SOFT_CPU_STATE.data.eip;
    oldesp = X86_CORE_SOFT_CPU_STATE.data.esp;
    oldcs_frame = oldcs;
    oldss_frame = oldss;
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, target_cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    if (target_cpl < oldcpl) {
        if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid || X86_CORE_SOFT_CPU_STATE.data.tr.sys.type !=
            X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_tss(context, 4u, 6u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 8u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newss), 2u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_check_call_gate_stack_sreg(context, newss,
            target_cpl, X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        parameter_count = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_CALL_COUNT(gate_desc);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_parameters = parameter_count;
        newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss,
            target_cpl, &newss_cache, ss_desc));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_stack_frame_32(context, &newss_cache,
            newesp, (lib_u8)(4u + parameter_count), target_cpl));
        for (index = 0u; index < parameter_count; ++index)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
                (lib_u32)index * 4u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(parameters[index]), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
            X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
        X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
        if (newss_cache.seg.data.big)
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = newesp;
        else
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(newesp);
        X86_CORE_SOFT_CPU_MAKE_CPL(target_cpl);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldss_frame),
            4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldesp),
            4u));
        for (index = parameter_count; index > 0u; --index)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(parameters[index - 1u]), 4u));
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs_frame), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldeip), 4u));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
}
static void x86_core_soft_cpu_ser_call_far_call_gate(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 gate_selector, lib_u8 byte, lib_u64 gate_desc)
{
    lib_u64 code_desc;
    lib_u64 ss_desc;
    lib_u16 newcs;
    lib_u16 newss;
    lib_u16 newsp;
    lib_u32 newesp = 0;
    lib_u16 oldss;
    lib_u16 oldsp;
    lib_u16 oldcs;
    lib_u16 oldip;
    lib_u16 parameters[31];
    lib_u8 oldcpl;
    lib_u8 target_cpl;
    lib_u8 parameter_count;
    lib_u8 index;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (byte == 4u) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_call_far_call_gate_32(context,
            gate_selector, gate_desc));
        return;
    }
    if (byte != 2u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE16(gate_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    if (X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < oldcpl ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(gate_selector)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(gate_selector & 0xfffcu));
    }
    newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newcs)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    }
    target_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc);
    if (target_cpl > oldcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    oldss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
    oldsp = X86_CORE_SOFT_CPU_STATE.data.sp;
    oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    oldip = X86_CORE_SOFT_CPU_STATE.data.ip;
    parameter_count = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_CALL_COUNT(gate_desc);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_parameters = parameter_count;
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, target_cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    if (target_cpl < oldcpl) {
        if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
        }
        switch (X86_CORE_SOFT_CPU_STATE.data.tr.sys.type) {
        case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 2u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newsp), 2u));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newss), 2u));
            break;
        case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 8u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newss), 2u));
            if (newesp > 0xffffu) {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
            }
            newsp = X86_CORE_SOFT_CPU_MASK_U16(newesp);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_check_call_gate_stack_sreg(context, newss,
            target_cpl, X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss,
            target_cpl, &newss_cache, ss_desc));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_stack_frame_16(context, &newss_cache,
            newsp, (lib_u8)(4u + parameter_count), target_cpl));
        for (index = 0u; index < parameter_count; ++index)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
                (lib_u32)index * 2u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(parameters[index]), 2u));

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
            X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
        X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = newsp;
        X86_CORE_SOFT_CPU_MAKE_CPL(target_cpl);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldss), 2u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldsp), 2u));
        for (index = parameter_count; index > 0u; --index)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(parameters[index - 1u]), 2u));
    }
    else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldip), 2u));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.ip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
}
static void x86_core_soft_cpu_ser_task_switch_tss(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u8 nested, lib_u8 check_tss_privilege, const lib_u64 *captured_descriptor);
static void x86_core_soft_cpu_ser_task_return_tss(x86_core_base_machine_cpu_execution_context *context);

static void x86_core_soft_cpu_ser_task_gate_descriptor(
    x86_core_base_machine_cpu_execution_context *context, lib_u64 descriptor,
    lib_u16 gate_error, lib_u8 check_privilege,
    lib_u8 nested)
{
    lib_u16 target_selector;

    if (!X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (check_privilege && X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) < X86_CORE_SOFT_CPU_GET_CPL)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_error));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(gate_error));
    target_selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(descriptor));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(target_selector) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(target_selector))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(target_selector & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_switch_tss(context, target_selector,
        nested, LIB_FALSE, LIB_NULL));
}

static void x86_core_soft_cpu_ser_task_gate_target(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 gate_selector, lib_u8 nested, lib_u64 descriptor)
{

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED || X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor))
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(gate_selector))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_gate_descriptor(context, descriptor,
        gate_selector & 0xfffcu, LIB_TRUE, nested));
}

static void x86_core_soft_cpu_ser_call_far_task_gate(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u64 descriptor)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_gate_target(context, newcs, LIB_TRUE, descriptor));
}

static void x86_core_soft_cpu_ser_call_far_tss(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u64 descriptor)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_switch_tss(context, newcs, LIB_TRUE,
        LIB_TRUE, &descriptor));
}
static void x86_core_soft_cpu_ser_int_real(x86_core_base_machine_cpu_execution_context *context, lib_u8 intid,
    lib_u8 byte, lib_bool disable_interrupts)
{
    lib_u16 cip;
    lib_u16 oldflags;
    lib_u32 vector;
    lib_u32 oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
        X86_CORE_SOFT_CPU_MASK_U16(intid * 4 + 3) > X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.idtr.limit))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_DF(0));
    }
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 6));
        oldflags = x86_core_soft_cpu_e_real_flags_image_16(context, X86_CORE_SOFT_CPU_STATE.data.flags);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldflags), 2));
        if (disable_interrupts) {
            X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
            X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
            X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ip), 2));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, 12));
        {
            lib_u32 frame_flags =
                (X86_CORE_SOFT_CPU_STATE.data.eflags & ~x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile)) | 0x02u;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(frame_flags), 4));
        }
        X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
        X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
        X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eip), 4));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_idt(context, intid, X86_CORE_SOFT_CPU_REFERENCE_OF(vector)));
    cip = X86_CORE_SOFT_CPU_MASK_U16(vector);
    /* The word target belongs to the CS reloaded below, not the old cache. */
    X86_CORE_SOFT_CPU_STATE.data.eip = cip;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_cs(context, X86_CORE_SOFT_CPU_MASK_U16(vector >> 16)));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
        X86_CORE_SOFT_CPU_STATE.data.eflags |= X86_CORE_SOFT_CPU_NEC_PSW_MD;
        /* A committed entry restarts REP even if its target aliases the old code. */
        context->source_repeat_active = LIB_FALSE;
        if (context->instruction_in_progress)
            context->instruction_software_entry = LIB_TRUE;
        /* Accepted entry clears BRK; a lower-priority outgoing step cannot
         * immediately nest inside the newly entered handler. */
        if (disable_interrupts) {
            context->debug_trap_pending = LIB_FALSE;
            context->debug_trap_cause = 0u;
        }
    }
}
static lib_u16 x86_core_soft_cpu_ser_idt_error_code(lib_u8 intid)
{
    /* Entry wrappers add EXT for failed hardware/exception delivery. */
    return X86_CORE_SOFT_CPU_MASK_U16(intid * 8u + 2u);
}
static void x86_core_soft_cpu_ser_int_protected_16(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u64 gate_desc, lib_u8 software_origin, lib_u8 error_frame)
{
    lib_u64 code_desc;
    lib_u64 ss_desc;
    lib_u16 newcs;
    lib_u16 newss;
    lib_u16 newsp;
    lib_u32 newesp;
    lib_u16 oldss;
    lib_u16 oldsp;
    lib_u16 oldcs;
    lib_u16 oldip;
    lib_u16 oldflags;
    lib_u16 error_code;
    lib_u8 oldcpl;
    lib_u8 target_cpl;
    lib_u8 frame_words;
    lib_u8 interrupt_gate;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED || X86_CORE_SOFT_CPU_MASK_U16(intid * 8u + 7u) >
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.idtr.limit)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    }
    interrupt_gate = X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_16;
    if (!interrupt_gate && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_16) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    }
    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    if (software_origin && X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < oldcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    }
    newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    target_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc);
    if (target_cpl > oldcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }

    oldss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
    oldsp = X86_CORE_SOFT_CPU_STATE.data.sp;
    oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    oldip = X86_CORE_SOFT_CPU_STATE.data.ip;
    oldflags = X86_CORE_SOFT_CPU_STATE.data.flags;
    error_code = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode);
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, target_cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    frame_words = (lib_u8)(3u + (error_frame ? 1u : 0u));
    if (target_cpl < oldcpl) {
        if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
        }
        switch (X86_CORE_SOFT_CPU_STATE.data.tr.sys.type) {
        case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 2u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newsp), 2u));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newss), 2u));
            break;
        case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 8u,
                X86_CORE_SOFT_CPU_REFERENCE_OF(newss), 2u));
            if (newesp > 0xffffu) {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
            }
            newsp = X86_CORE_SOFT_CPU_MASK_U16(newesp);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
            break;
        }
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newss) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newss) ||
            X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newss) != target_cpl) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(newss & 0xfffcu));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newss,
            X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss,
            target_cpl, &newss_cache, ss_desc));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_stack_frame_16(context, &newss_cache,
            newsp, (lib_u8)(frame_words + 2u), target_cpl));

        /* All faulting reads and writes are preflighted before CPU mutation. */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
            X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
        X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = newsp;
        X86_CORE_SOFT_CPU_MAKE_CPL(target_cpl);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldss), 2u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldsp), 2u));
    }
    else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context,
            (lib_u8)(frame_words * 2u)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldflags), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldip), 2u));
    if (error_frame) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(error_code),
            2u));
    }
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.ip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
    if (interrupt_gate) X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_NT;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
}
static void x86_core_soft_cpu_ser_int_protected_32_outer(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u64 gate_desc, lib_u64 code_desc, lib_u8 software_origin,
    lib_u8 error_frame)
{
    lib_u64 ss_desc;
    lib_u16 newcs;
    lib_u16 newss;
    lib_u16 oldcs;
    lib_u16 oldss;
    lib_u16 oldes;
    lib_u16 oldds;
    lib_u16 oldfs;
    lib_u16 oldgs;
    lib_u32 newesp;
    lib_u32 oldeip;
    lib_u32 oldesp;
    lib_u32 oldeflags;
    lib_u32 oldcs_frame;
    lib_u32 oldss_frame;
    lib_u32 oldes_frame;
    lib_u32 oldds_frame;
    lib_u32 oldfs_frame;
    lib_u32 oldgs_frame;
    lib_u32 error_code;
    lib_u8 oldcpl;
    lib_u8 target_cpl;
    lib_u8 frame_dwords;
    lib_u8 interrupt_gate;
    lib_u8 vm86_origin;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;

    interrupt_gate = X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32;
    if (!interrupt_gate && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    vm86_origin = X86_CORE_SOFT_CPU_GET_EFLAGS_VM;
    if (vm86_origin) {
        oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
        oldss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
        oldes = X86_CORE_SOFT_CPU_STATE.data.es.selector;
        oldds = X86_CORE_SOFT_CPU_STATE.data.ds.selector;
        oldfs = X86_CORE_SOFT_CPU_STATE.data.fs.selector;
        oldgs = X86_CORE_SOFT_CPU_STATE.data.gs.selector;
        oldeip = X86_CORE_SOFT_CPU_STATE.data.eip;
        oldesp = X86_CORE_SOFT_CPU_STATE.data.esp;
        oldeflags = X86_CORE_SOFT_CPU_STATE.data.eflags;
        oldcs_frame = oldcs;
        oldss_frame = oldss;
        oldes_frame = oldes;
        oldds_frame = oldds;
        oldfs_frame = oldfs;
        oldgs_frame = oldgs;
        /* Descriptor and target-stack validation use protected semantics. */
        X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM);
    }
    if (software_origin && X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < oldcpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) || X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > oldcpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    target_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc);
    if (target_cpl >= oldcpl)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid || X86_CORE_SOFT_CPU_STATE.data.tr.sys.type !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_tss(context, 4u, 6u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 4u, X86_CORE_SOFT_CPU_REFERENCE_OF(newesp),
        4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 8u, X86_CORE_SOFT_CPU_REFERENCE_OF(newss),
        2u));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newss) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newss) ||
        X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newss) != target_cpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(newss & 0xfffcu));

    if (!vm86_origin) {
        oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
        oldss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
        oldeip = X86_CORE_SOFT_CPU_STATE.data.eip;
        oldesp = X86_CORE_SOFT_CPU_STATE.data.esp;
        oldeflags = X86_CORE_SOFT_CPU_STATE.data.eflags;
        oldcs_frame = oldcs;
        oldss_frame = oldss;
    }
    error_code = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode);
    frame_dwords = (lib_u8)(5u + (vm86_origin ? 4u : 0u) +
        (error_frame ? 1u : 0u));
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, target_cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss, target_cpl,
        &newss_cache, ss_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_stack_frame_32(context, &newss_cache,
        newesp, frame_dwords, target_cpl));

    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
    if ((context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && vm86_origin) ||
        newss_cache.seg.data.big)
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = newesp;
    else
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(newesp);
    X86_CORE_SOFT_CPU_MAKE_CPL(target_cpl);
    if (vm86_origin) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldgs_frame), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldfs_frame), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldds_frame), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldes_frame), 4u));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldss_frame), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldesp), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldeflags), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs_frame), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldeip), 4u));
    if (error_frame)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(error_code),
            4u));
    if (vm86_origin) {
        lib_memory_set(&X86_CORE_SOFT_CPU_STATE.data.es, 0, sizeof(X86_CORE_SOFT_CPU_STATE.data.es));
        lib_memory_set(&X86_CORE_SOFT_CPU_STATE.data.ds, 0, sizeof(X86_CORE_SOFT_CPU_STATE.data.ds));
        lib_memory_set(&X86_CORE_SOFT_CPU_STATE.data.fs, 0, sizeof(X86_CORE_SOFT_CPU_STATE.data.fs));
        lib_memory_set(&X86_CORE_SOFT_CPU_STATE.data.gs, 0, sizeof(X86_CORE_SOFT_CPU_STATE.data.gs));
    }
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
    if (interrupt_gate) X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_NT;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
}
static void x86_core_soft_cpu_ser_int_protected_32_same(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u64 gate_desc, lib_u8 software_origin,
    lib_u8 error_frame)
{
    lib_u64 code_desc;
    lib_u16 newcs;
    lib_u16 oldcs;
    lib_u32 oldeip;
    lib_u32 oldeflags;
    lib_u32 oldcs_frame;
    lib_u32 error_code;
    lib_u8 oldcpl;
    lib_u8 interrupt_gate;
    x86_core_soft_cpu_data_sreg newcs_cache;

    interrupt_gate = X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32;
    if (!interrupt_gate && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    if (software_origin && X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < oldcpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) || X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > oldcpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) < oldcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected_32_outer(context, intid,
            gate_desc, code_desc, software_origin, error_frame));
        return;
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));

    oldcs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    oldeip = X86_CORE_SOFT_CPU_STATE.data.eip;
    oldeflags = X86_CORE_SOFT_CPU_STATE.data.eflags;
    oldcs_frame = oldcs;
    error_code = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode);
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, oldcpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_push(context, error_frame ? 16u : 12u));

    /* Descriptor access and each frame write are preflighted before state publish. */
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldeflags), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldcs_frame), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(oldeip), 4u));
    if (error_frame)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(error_code), 4u));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
    if (interrupt_gate) X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_NT;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
}
static void x86_core_soft_cpu_ser_int_protected(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u8 byte, lib_u8 software_origin,
    lib_u8 flagext, lib_bool *out_task_entry)
{
    lib_u64 gate_desc;

    if (out_task_entry != LIB_NULL) *out_task_entry = LIB_FALSE;
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    if (byte != 2u && byte != 4u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
    if (X86_CORE_SOFT_CPU_MASK_U16(intid * 8u + 7u) >
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.idtr.limit))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_idt(context, intid,
        X86_CORE_SOFT_CPU_REFERENCE_OF(gate_desc)));
    /* VM86 uses a task gate or a 32-bit interrupt/trap gate. */
    if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32 && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32 && X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc) !=
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TASKGATE)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
    /* An unavailable target-stack facility is an architectural task fault. */
    if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM && (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid ||
        X86_CORE_SOFT_CPU_STATE.data.tr.sys.type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
    switch (X86_CORE_SOFT_CPU_GET_DESC_TYPE(gate_desc)) {
    case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_16:
    case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_16:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected_16(context, intid,
            gate_desc, software_origin, flagext));
        break;
    case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32:
    case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32:
        if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected_32_same(context, intid,
            gate_desc, software_origin, flagext));
        break;
    case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TASKGATE:
        if (out_task_entry != LIB_NULL) *out_task_entry = LIB_TRUE;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_gate_descriptor(context, gate_desc,
            x86_core_soft_cpu_ser_idt_error_code(intid), software_origin, LIB_TRUE));
        if (flagext) {
            const lib_u32 error = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(error),
                X86_CORE_SOFT_CPU_STATE.data.tr.sys.type == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY ? 2u : 4u));
        }
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(x86_core_soft_cpu_ser_idt_error_code(intid)));
        break;
    }
}
static void x86_core_soft_cpu_ser_ret_far_real(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u16 parambyte, lib_u16 byte)
{
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_ret_far(context, newcs, neweip, parambyte, byte, 0u));
}
static void x86_core_soft_cpu_ser_ret_far_same(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u16 parambyte, lib_u16 byte, lib_u64 descriptor)
{
    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_ret_far(context, newcs, neweip, parambyte, byte, descriptor));
}
static void x86_core_soft_cpu_ser_return_outer_cleanup_sreg(x86_core_soft_cpu_data_sreg *rsreg,
    lib_u8 target_cpl)
{
    if (rsreg->flagValid &&
        (!rsreg->seg.executable || !rsreg->seg.exec.conform) &&
        rsreg->dpl < target_cpl) {
        rsreg->flagValid = LIB_FALSE;
        rsreg->selector = 0u;
    }
}

static void x86_core_soft_cpu_ser_return_outer_cleanup_sregs(
    x86_core_base_machine_cpu_execution_context *context, lib_u8 target_cpl)
{
    x86_core_soft_cpu_ser_return_outer_cleanup_sreg(&X86_CORE_SOFT_CPU_STATE.data.ds, target_cpl);
    x86_core_soft_cpu_ser_return_outer_cleanup_sreg(&X86_CORE_SOFT_CPU_STATE.data.es, target_cpl);
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile)) {
        x86_core_soft_cpu_ser_return_outer_cleanup_sreg(&X86_CORE_SOFT_CPU_STATE.data.fs, target_cpl);
        x86_core_soft_cpu_ser_return_outer_cleanup_sreg(&X86_CORE_SOFT_CPU_STATE.data.gs, target_cpl);
    }
}

static void x86_core_soft_cpu_ser_ret_far_outer(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u32 neweip, lib_u16 parambyte,
    lib_u16 byte, lib_u64 code_desc)
{
    lib_u64 ss_desc;
    lib_u16 newss;
    lib_u32 newesp;
    lib_u32 xs_sel;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;
    lib_u8 target_cpl;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    target_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs);
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
            (lib_u32)parambyte + 4u, X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 2u));
        xs_sel = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
            (lib_u32)parambyte + 6u, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 2u));
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        newesp = X86_CORE_SOFT_CPU_MASK_U16(newesp);
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
            (lib_u32)parambyte + 8u, X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
        xs_sel = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context,
            (lib_u32)parambyte + 12u, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 4u));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    newss = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newss) ||
        X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newss) != target_cpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newss & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss, target_cpl,
        &newss_cache, ss_desc));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(code_desc) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) &&
            X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) != target_cpl) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(code_desc) &&
            X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > target_cpl))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, target_cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        neweip, 1u, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
    if (newss_cache.seg.data.big)
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(newesp, parambyte, 32u);
    else
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(newesp, parambyte, 16u);
    X86_CORE_SOFT_CPU_MAKE_CPL(target_cpl);
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    x86_core_soft_cpu_ser_return_outer_cleanup_sregs(context, target_cpl);
}
static void x86_core_soft_cpu_ser_jmp_far_real(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_jmp_far(context, newcs, neweip, byte, 0u));
}
static void x86_core_soft_cpu_ser_jmp_far_call_gate(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 gate_selector, lib_u64 gate_desc)
{
    lib_u64 code_desc;
    lib_u16 target_selector;
    lib_u8 cpl;
    lib_u8 gate32;
    x86_core_soft_cpu_data_sreg newcs_cache;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    /* The 80386 extends the same-privilege JMP gate route to both 16- and
     * 32-bit call gates.  It transfers directly to the target: no return
     * frame, stack switch, or parameter copy is performed. */
    gate32 = X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE32(gate_desc);
    if (!X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE16(gate_desc) && !gate32)
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    cpl = X86_CORE_SOFT_CPU_GET_CPL;
    if (X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < cpl ||
        X86_CORE_SOFT_CPU_GET_DESC_DPL(gate_desc) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(gate_selector)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(gate_selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(gate_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(gate_selector & 0xfffcu));
    }
    target_selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(gate_desc));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(target_selector) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(target_selector)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(target_selector & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, target_selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) || X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) != cpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(target_selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(target_selector & 0xfffcu));
    }
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, target_selector,
        cpl, &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache,
        gate32 ? X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)) :
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc)), 1u, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, target_selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    if (gate32) X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U32(
        X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
    else X86_CORE_SOFT_CPU_STATE.data.ip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(gate_desc));
}
static void x86_core_soft_cpu_ser_jmp_far_task_gate(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u64 descriptor)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_gate_target(context, newcs, LIB_FALSE, descriptor));
}
typedef struct x86_core_soft_cpu_task_switch_state_16 {
    lib_u16 ip;
    lib_u16 flags;
    lib_u16 ax;
    lib_u16 cx;
    lib_u16 dx;
    lib_u16 bx;
    lib_u16 sp;
    lib_u16 bp;
    lib_u16 si;
    lib_u16 di;
    lib_u16 es;
    lib_u16 cs;
    lib_u16 ss;
    lib_u16 ds;
    lib_u16 ldtr;
} x86_core_soft_cpu_task_switch_state_16;

static void x86_core_soft_cpu_s_task_cache_descriptor(x86_core_soft_cpu_data_sreg *cache,
    lib_u16 selector, lib_u64 descriptor,
    x86_core_soft_cpu_data_sreg_type sregtype)
{
    lib_memory_set(cache, 0, sizeof(*cache));
    cache->flagValid = LIB_TRUE;
    cache->selector = selector;
    cache->sregtype = sregtype;
    cache->base = (lib_u32)X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor);
    cache->limit = (lib_u32)(X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ?
        (X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12u | 0x0fffu) :
        X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor));
    cache->dpl = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor);
    if (sregtype == X86_CORE_SOFT_CPU_SREG_TR || sregtype == X86_CORE_SOFT_CPU_SREG_LDTR) {
        cache->sys.type = (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor);
    } else if (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor)) {
        cache->accessed = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor);
        cache->seg.executable = LIB_TRUE;
        cache->seg.exec.defsize = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE32(descriptor);
        cache->seg.exec.conform = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor);
        cache->seg.exec.readable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor);
    } else {
        cache->accessed = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor);
        cache->seg.executable = LIB_FALSE;
        cache->seg.data.big = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_BIG(descriptor);
        cache->seg.data.expdown = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_EXP_DOWN(descriptor);
        cache->seg.data.writable = (lib_u8)X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor);
    }
}

/* A task switch installs selector values before the corresponding descriptor
 * checks.  Keep an unavailable cache explicit until its own check succeeds;
 * late task-switch faults must retain that incoming-task image. */
static void x86_core_soft_cpu_s_task_set_unavailable(x86_core_soft_cpu_data_sreg *cache,
    lib_u16 selector, x86_core_soft_cpu_data_sreg_type sregtype)
{
    lib_memory_set(cache, 0, sizeof(*cache));
    cache->selector = selector;
    cache->sregtype = sregtype;
}

static void x86_core_soft_cpu_s_task_checkpoint(
    x86_core_base_machine_cpu_execution_context *context)
{
    context->instruction_task_checkpoint = X86_CORE_SOFT_CPU_STATE;
    context->instruction_task_switched = LIB_TRUE;
}

static void x86_core_soft_cpu_s_task_prepare_ldtr(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector, x86_core_soft_cpu_data_sreg *out_cache)
{
    lib_u64 descriptor;

    lib_memory_set(out_cache, 0, sizeof(*out_cache));
    out_cache->sregtype = X86_CORE_SOFT_CPU_SREG_LDTR;
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector)) {
        out_cache->selector = selector;
        return;
    }
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_LDT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
    x86_core_soft_cpu_s_task_cache_descriptor(out_cache, selector, descriptor, X86_CORE_SOFT_CPU_SREG_LDTR);
}

static void x86_core_soft_cpu_s_task_read_selector(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *ldtr, lib_u16 selector,
    lib_uptr rdata)
{
    if (!X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, selector, rdata));
        return;
    }
    if (!ldtr->flagValid || X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) +
        7u) > X86_CORE_SOFT_CPU_MASK_U16(ldtr->limit))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_read_descriptor(context,
            ldtr, X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, ldtr,
            X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector), rdata, 8u, 0u, LIB_TRUE));
}

static void x86_core_soft_cpu_s_task_validate_data_selector(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *ldtr,
    lib_u16 selector, x86_core_soft_cpu_data_sreg_type sregtype, lib_u8 cpl,
    x86_core_soft_cpu_data_sreg *out_cache)
{
    lib_u64 descriptor = 0u;

    if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM) {
        lib_memory_set(out_cache, 0, sizeof(*out_cache));
        out_cache->sregtype = sregtype;
        x86_core_soft_cpu_ksa_load_real_sreg(context, out_cache, selector, LIB_TRUE);
        return;
    }
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector)) {
        if (sregtype == X86_CORE_SOFT_CPU_SREG_STACK)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
        lib_memory_set(out_cache, 0, sizeof(*out_cache));
        out_cache->selector = selector;
        out_cache->sregtype = sregtype;
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_read_selector(context, ldtr, selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
    if (sregtype == X86_CORE_SOFT_CPU_SREG_STACK) {
        if (!X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor) ||
            X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) != cpl ||
            X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != cpl)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    } else if ((!X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) && !X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor)) ||
        ((X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) || X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(descriptor)) &&
            (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
             cpl > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor)))) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
    }
    x86_core_soft_cpu_s_task_cache_descriptor(out_cache, selector, descriptor, sregtype);
}

static void x86_core_soft_cpu_s_task_validate_code_selector(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *ldtr,
    lib_u16 selector, lib_u32 eip, lib_u8 cpl,
    x86_core_soft_cpu_data_sreg *out_cache)
{
    lib_u64 descriptor;

    if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM) {
        lib_memory_set(out_cache, 0, sizeof(*out_cache));
        out_cache->sregtype = X86_CORE_SOFT_CPU_SREG_CODE;
        x86_core_soft_cpu_ksa_load_real_sreg(context, out_cache, selector, LIB_TRUE);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, out_cache, eip, 1u,
            LIB_FALSE, LIB_TRUE));
        return;
    }
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector) || X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) != cpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_read_selector(context, ldtr, selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != cpl) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) > cpl)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(selector & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(selector & 0xfffcu));
    }
    x86_core_soft_cpu_s_task_cache_descriptor(out_cache, selector, descriptor, X86_CORE_SOFT_CPU_SREG_CODE);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, out_cache, eip, 1u,
        LIB_FALSE, LIB_TRUE));
}

typedef struct x86_core_soft_cpu_task_switch_sreg_32 {
    lib_u16 selector;
    lib_u16 reserved;
} x86_core_soft_cpu_task_switch_sreg_32;

#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CR3_OFFSET 0x1cu
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS_BACKLINK_OFFSET 0x00u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EIP_OFFSET 0x20u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EFLAGS_OFFSET 0x24u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EAX_OFFSET 0x28u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ECX_OFFSET 0x2cu
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EDX_OFFSET 0x30u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EBX_OFFSET 0x34u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ESP_OFFSET 0x38u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EBP_OFFSET 0x3cu
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ESI_OFFSET 0x40u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EDI_OFFSET 0x44u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ES_OFFSET 0x48u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CS_OFFSET 0x4cu
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_SS_OFFSET 0x50u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_DS_OFFSET 0x54u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_FS_OFFSET 0x58u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_GS_OFFSET 0x5cu
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_LDTR_OFFSET 0x60u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_DEBUG_TRAP_OFFSET 0x64u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_STATE_BYTES 0x48u
#define X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_INCOMING_BYTES 0x4au

typedef struct x86_core_soft_cpu_task_switch_state_32 {
    lib_u32 cr3;
    lib_u32 eip;
    lib_u32 eflags;
    lib_u32 eax;
    lib_u32 ecx;
    lib_u32 edx;
    lib_u32 ebx;
    lib_u32 esp;
    lib_u32 ebp;
    lib_u32 esi;
    lib_u32 edi;
    x86_core_soft_cpu_task_switch_sreg_32 es;
    x86_core_soft_cpu_task_switch_sreg_32 cs;
    x86_core_soft_cpu_task_switch_sreg_32 ss;
    x86_core_soft_cpu_task_switch_sreg_32 ds;
    x86_core_soft_cpu_task_switch_sreg_32 fs;
    x86_core_soft_cpu_task_switch_sreg_32 gs;
    x86_core_soft_cpu_task_switch_sreg_32 ldtr;
} x86_core_soft_cpu_task_switch_state_32;

_Static_assert(sizeof(x86_core_soft_cpu_task_switch_sreg_32) == 4u,
    "80386 TSS selector slots are four bytes");
_Static_assert(sizeof(x86_core_soft_cpu_task_switch_state_32) == X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_STATE_BYTES,
    "80386 TSS saved-state image spans 0x1c through 0x63");
_Static_assert(offsetof(x86_core_soft_cpu_task_switch_state_32, cr3) == 0u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, eip) == 4u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, eflags) == 8u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, eax) == 12u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ecx) == 16u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, edx) == 20u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ebx) == 24u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, esp) == 28u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ebp) == 32u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, esi) == 36u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, edi) == 40u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, es) == 44u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, cs) == 48u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ss) == 52u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ds) == 56u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, fs) == 60u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, gs) == 64u &&
    offsetof(x86_core_soft_cpu_task_switch_state_32, ldtr) == 68u,
    "80386 TSS image fields retain their named offsets");

static void x86_core_soft_cpu_e_except_n(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 exid, lib_u8 byte);

static void x86_core_soft_cpu_s_task_write_state_32(x86_core_base_machine_cpu_execution_context *context,
    const x86_core_soft_cpu_task_switch_state_32 *state)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CR3_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->cr3), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EIP_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->eip), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EFLAGS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->eflags), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EAX_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->eax), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ECX_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ecx), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EDX_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->edx), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EBX_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ebx), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ESP_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->esp), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EBP_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ebp), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ESI_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->esi), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_EDI_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->edi), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_ES_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->es.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->cs.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_SS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ss.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_DS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ds.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_FS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->fs.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_GS_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->gs.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_LDTR_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ldtr.selector), 2u));
}
static void x86_core_soft_cpu_s_task_write_state_16(x86_core_base_machine_cpu_execution_context *context,
    const x86_core_soft_cpu_task_switch_state_16 *state)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x0eu,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ip), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x10u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->flags), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x12u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ax), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x14u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->cx), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x16u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->dx), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x18u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->bx), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x1au,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->sp), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x1cu,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->bp), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x1eu,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->si), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x20u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->di), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x22u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->es), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x24u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->cs), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x26u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ss), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x28u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ds), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_tss(context, 0x2au,
        X86_CORE_SOFT_CPU_REFERENCE_OF(state->ldtr), 2u));
}

/* A task switch may save a 286-format TSS and load a 386-format TSS, or the
 * reverse.  The processor selects each image from its own descriptor; it does
 * not require the outgoing and incoming TSS formats to match.  Keep the two
 * architectural layouts explicit, but stage their common transition before
 * the first descriptor, TSS, or CPU-state publication. */
static void x86_core_soft_cpu_ser_task_transition_tss_plan(
    x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs,
    lib_u8 nested, lib_u8 returning, lib_u8 old_is_32,
    lib_u8 new_is_32, lib_u8 check_tss_privilege, const lib_u64 *captured_descriptor)
{
    lib_u64 old_descriptor;
    lib_u64 new_descriptor;
    x86_core_soft_cpu_data_sreg newtr;
    x86_core_soft_cpu_data_sreg newldtr;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;
    x86_core_soft_cpu_data_sreg newds_cache;
    x86_core_soft_cpu_data_sreg newes_cache;
    x86_core_soft_cpu_data_sreg newfs_cache;
    x86_core_soft_cpu_data_sreg newgs_cache;
    x86_core_soft_cpu_task_switch_state_16 incoming16;
    x86_core_soft_cpu_task_switch_state_16 outgoing16;
    x86_core_soft_cpu_task_switch_state_32 incoming32;
    x86_core_soft_cpu_task_switch_state_32 outgoing32;
    lib_u16 backlink;
    lib_u16 debug_trap = 0u;
    lib_u8 incoming_cpl;

    if (!X86_CORE_SOFT_CPU_GET_CR0_PE || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newcs))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(X86_CORE_SOFT_CPU_STATE.data.tr.selector))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, X86_CORE_SOFT_CPU_STATE.data.tr.selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(old_descriptor)));
    if ((old_is_32 && !X86_CORE_SOFT_CPU_IS_DESC_TSS32BUSY(old_descriptor)) ||
        (!old_is_32 && !X86_CORE_SOFT_CPU_IS_DESC_TSS16BUSY(old_descriptor)) ||
        !X86_CORE_SOFT_CPU_IS_DESC_PRESENT(old_descriptor) || X86_CORE_SOFT_CPU_STATE.data.tr.limit <
        (old_is_32 ? 0x67u : 0x2bu))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(X86_CORE_SOFT_CPU_STATE.data.tr.selector & 0xfffcu));
    if (captured_descriptor != LIB_NULL)
        new_descriptor = *captured_descriptor;
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
            X86_CORE_SOFT_CPU_REFERENCE_OF(new_descriptor)));
    if ((new_is_32 && ((returning && !X86_CORE_SOFT_CPU_IS_DESC_TSS32BUSY(new_descriptor)) ||
        (!returning && (!X86_CORE_SOFT_CPU_IS_DESC_TSS32AVL(new_descriptor) ||
            X86_CORE_SOFT_CPU_IS_DESC_TSS32BUSY(new_descriptor))))) ||
        (!new_is_32 && ((returning && !X86_CORE_SOFT_CPU_IS_DESC_TSS16BUSY(new_descriptor)) ||
        (!returning && (!X86_CORE_SOFT_CPU_IS_DESC_TSS16AVL(new_descriptor) ||
            X86_CORE_SOFT_CPU_IS_DESC_TSS16BUSY(new_descriptor))))) ||
        (check_tss_privilege && (X86_CORE_SOFT_CPU_GET_DESC_DPL(new_descriptor) < X86_CORE_SOFT_CPU_GET_CPL ||
            X86_CORE_SOFT_CPU_GET_DESC_DPL(new_descriptor) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs))))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(new_descriptor))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    x86_core_soft_cpu_s_task_cache_descriptor(&newtr, newcs, new_descriptor, X86_CORE_SOFT_CPU_SREG_TR);
    if (newtr.limit < (new_is_32 ? 0x67u : 0x2bu))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(newcs & 0xfffcu));

    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.tr,
        old_is_32 ? X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CR3_OFFSET : 0x0eu,
        old_is_32 ? X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_STATE_BYTES : sizeof(outgoing16),
        LIB_TRUE, 0u, LIB_TRUE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, &newtr,
        new_is_32 ? X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CR3_OFFSET : 0x0eu,
        new_is_32 ? X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_INCOMING_BYTES : sizeof(incoming16),
        LIB_FALSE, 0u, LIB_TRUE));
    if (nested)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_access(context, &newtr,
            X86_CORE_SOFT_CPU_TASK_SWITCH_TSS_BACKLINK_OFFSET, 2u, LIB_TRUE, 0u, LIB_TRUE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_test_write_xdt(context,
        X86_CORE_SOFT_CPU_STATE.data.tr.selector));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_test_write_xdt(context, newcs));
    if (new_is_32) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, &newtr,
            X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_CR3_OFFSET, X86_CORE_SOFT_CPU_REFERENCE_OF(incoming32),
            sizeof(incoming32), 0u, LIB_TRUE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, &newtr,
            X86_CORE_SOFT_CPU_TASK_SWITCH_TSS32_DEBUG_TRAP_OFFSET, X86_CORE_SOFT_CPU_REFERENCE_OF(debug_trap),
            2u, 0u, LIB_TRUE));
        incoming_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(incoming32.cs.selector);
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_logical(context, &newtr, 0x0eu,
            X86_CORE_SOFT_CPU_REFERENCE_OF(incoming16), sizeof(incoming16), 0u, LIB_TRUE));
        incoming_cpl = (lib_u8)X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(incoming16.cs);
    }

    if (old_is_32) {
        lib_memory_set(&outgoing32, 0, sizeof(outgoing32));
        outgoing32.cr3 = X86_CORE_SOFT_CPU_STATE.data.cr3;
        outgoing32.eip = X86_CORE_SOFT_CPU_STATE.data.eip;
        outgoing32.eflags = X86_CORE_SOFT_CPU_STATE.data.eflags;
        outgoing32.eax = X86_CORE_SOFT_CPU_STATE.data.eax;
        outgoing32.ecx = X86_CORE_SOFT_CPU_STATE.data.ecx;
        outgoing32.edx = X86_CORE_SOFT_CPU_STATE.data.edx;
        outgoing32.ebx = X86_CORE_SOFT_CPU_STATE.data.ebx;
        outgoing32.esp = X86_CORE_SOFT_CPU_STATE.data.esp;
        outgoing32.ebp = X86_CORE_SOFT_CPU_STATE.data.ebp;
        outgoing32.esi = X86_CORE_SOFT_CPU_STATE.data.esi;
        outgoing32.edi = X86_CORE_SOFT_CPU_STATE.data.edi;
        outgoing32.es.selector = X86_CORE_SOFT_CPU_STATE.data.es.selector;
        outgoing32.cs.selector = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
        outgoing32.ss.selector = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
        outgoing32.ds.selector = X86_CORE_SOFT_CPU_STATE.data.ds.selector;
        outgoing32.fs.selector = X86_CORE_SOFT_CPU_STATE.data.fs.selector;
        outgoing32.gs.selector = X86_CORE_SOFT_CPU_STATE.data.gs.selector;
        outgoing32.ldtr.selector = X86_CORE_SOFT_CPU_STATE.data.ldtr.selector;
    } else {
        outgoing16.ip = X86_CORE_SOFT_CPU_STATE.data.ip;
        outgoing16.flags = X86_CORE_SOFT_CPU_STATE.data.flags;
        outgoing16.ax = X86_CORE_SOFT_CPU_STATE.data.ax;
        outgoing16.cx = X86_CORE_SOFT_CPU_STATE.data.cx;
        outgoing16.dx = X86_CORE_SOFT_CPU_STATE.data.dx;
        outgoing16.bx = X86_CORE_SOFT_CPU_STATE.data.bx;
        outgoing16.sp = X86_CORE_SOFT_CPU_STATE.data.sp;
        outgoing16.bp = X86_CORE_SOFT_CPU_STATE.data.bp;
        outgoing16.si = X86_CORE_SOFT_CPU_STATE.data.si;
        outgoing16.di = X86_CORE_SOFT_CPU_STATE.data.di;
        outgoing16.es = X86_CORE_SOFT_CPU_STATE.data.es.selector;
        outgoing16.cs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
        outgoing16.ss = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
        outgoing16.ds = X86_CORE_SOFT_CPU_STATE.data.ds.selector;
        outgoing16.ldtr = X86_CORE_SOFT_CPU_STATE.data.ldtr.selector;
    }
    backlink = X86_CORE_SOFT_CPU_STATE.data.tr.selector;
    if (!nested)
        X86_CORE_SOFT_CPU_CLR_DESC_TSS_BUSY(old_descriptor);
    if (!returning)
        X86_CORE_SOFT_CPU_SET_DESC_TSS_BUSY(new_descriptor);

    if (old_is_32) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_write_state_32(context, &outgoing32));
    } else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_write_state_16(context, &outgoing16));
    if (nested)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_logical(context, &newtr,
            X86_CORE_SOFT_CPU_TASK_SWITCH_TSS_BACKLINK_OFFSET, X86_CORE_SOFT_CPU_REFERENCE_OF(backlink), 2u,
            0u, LIB_TRUE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, X86_CORE_SOFT_CPU_STATE.data.tr.selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(old_descriptor)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newtr.selector,
        X86_CORE_SOFT_CPU_REFERENCE_OF(new_descriptor)));
    if (new_is_32) {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_cr3(context, incoming32.cr3));
        else {
            /* Unlike MOV CR3, a same-directory 386 task switch retains TLB. */
            if (X86_CORE_SOFT_CPU_STATE.data.cr3 != incoming32.cr3)
                x86_core_soft_cpu_execution_invalidate_tlb(context);
            X86_CORE_SOFT_CPU_STATE.data.cr3 = incoming32.cr3;
        }
        X86_CORE_SOFT_CPU_STATE.data.eip = incoming32.eip;
        X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context, incoming32.eflags);
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = incoming32.eax;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = incoming32.ecx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = incoming32.edx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = incoming32.ebx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = incoming32.esp;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = incoming32.ebp;
        X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = incoming32.esi;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = incoming32.edi;
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.es, incoming32.es.selector,
            X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.cs, incoming32.cs.selector,
            X86_CORE_SOFT_CPU_SREG_CODE);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.ss, incoming32.ss.selector,
            X86_CORE_SOFT_CPU_SREG_STACK);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.ds, incoming32.ds.selector,
            X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.fs, incoming32.fs.selector,
            X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.gs, incoming32.gs.selector,
            X86_CORE_SOFT_CPU_SREG_DATA);
    } else {
        const lib_u32 high = x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) ? 0xffff0000u : 0u;

        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = high | incoming16.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = high | incoming16.cx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = high | incoming16.dx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = high | incoming16.bx;
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = high | incoming16.sp;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = high | incoming16.bp;
        X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = high | incoming16.si;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = high | incoming16.di;
        X86_CORE_SOFT_CPU_STATE.data.eip = incoming16.ip;
        X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context, incoming16.flags);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.es, incoming16.es, X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.cs, incoming16.cs, X86_CORE_SOFT_CPU_SREG_CODE);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.ss, incoming16.ss, X86_CORE_SOFT_CPU_SREG_STACK);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.ds, incoming16.ds, X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.fs, 0u, X86_CORE_SOFT_CPU_SREG_DATA);
        x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.gs, 0u, X86_CORE_SOFT_CPU_SREG_DATA);
    }
    x86_core_soft_cpu_s_task_set_unavailable(&X86_CORE_SOFT_CPU_STATE.data.ldtr,
        new_is_32 ? incoming32.ldtr.selector : incoming16.ldtr, X86_CORE_SOFT_CPU_SREG_LDTR);
    newtr.sys.type = new_is_32 ? X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY :
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY;
    X86_CORE_SOFT_CPU_STATE.data.tr = newtr;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_STATE.data.dr7 &= ~X86_CORE_SOFT_CPU_VCPU_DR7_LOCAL_ENABLE_MASK;
    X86_CORE_SOFT_CPU_SET_CR0_TS;
    if (new_is_32 && X86_CORE_SOFT_CPU_GET_LSB(debug_trap)) X86_CORE_SOFT_CPU_STATE.data.dr6 |= X86_CORE_SOFT_CPU_VCPU_DR6_BT;
    if (nested) X86_CORE_SOFT_CPU_SET_EFLAGS_NT;
    else if (!returning) X86_CORE_SOFT_CPU_CLR_EFLAGS_NT;
    x86_core_soft_cpu_s_task_checkpoint(context);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_prepare_ldtr(context,
        new_is_32 ? incoming32.ldtr.selector : incoming16.ldtr, &newldtr));
    X86_CORE_SOFT_CPU_STATE.data.ldtr = newldtr;
    x86_core_soft_cpu_s_task_checkpoint(context);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_code_selector(context, &newldtr,
        new_is_32 ? incoming32.cs.selector : incoming16.cs,
        new_is_32 ? incoming32.eip : incoming16.ip, incoming_cpl,
        &newcs_cache));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    x86_core_soft_cpu_s_task_checkpoint(context);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_data_selector(context, &newldtr,
        new_is_32 ? incoming32.ss.selector : incoming16.ss, X86_CORE_SOFT_CPU_SREG_STACK,
        incoming_cpl, &newss_cache));
    X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
    x86_core_soft_cpu_s_task_checkpoint(context);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_data_selector(context, &newldtr,
        new_is_32 ? incoming32.ds.selector : incoming16.ds, X86_CORE_SOFT_CPU_SREG_DATA,
        incoming_cpl, &newds_cache));
    X86_CORE_SOFT_CPU_STATE.data.ds = newds_cache;
    x86_core_soft_cpu_s_task_checkpoint(context);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_data_selector(context, &newldtr,
        new_is_32 ? incoming32.es.selector : incoming16.es, X86_CORE_SOFT_CPU_SREG_DATA,
        incoming_cpl, &newes_cache));
    X86_CORE_SOFT_CPU_STATE.data.es = newes_cache;
    x86_core_soft_cpu_s_task_checkpoint(context);
    if (new_is_32) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_data_selector(context, &newldtr,
            incoming32.fs.selector, X86_CORE_SOFT_CPU_SREG_DATA, incoming_cpl, &newfs_cache));
        X86_CORE_SOFT_CPU_STATE.data.fs = newfs_cache;
        x86_core_soft_cpu_s_task_checkpoint(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_task_validate_data_selector(context, &newldtr,
            incoming32.gs.selector, X86_CORE_SOFT_CPU_SREG_DATA, incoming_cpl, &newgs_cache));
        X86_CORE_SOFT_CPU_STATE.data.gs = newgs_cache;
        x86_core_soft_cpu_s_task_checkpoint(context);
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
        new_is_32 ? incoming32.esp : incoming16.sp, 0u, LIB_FALSE));
    x86_core_soft_cpu_s_task_checkpoint(context);
    if (new_is_32 && X86_CORE_SOFT_CPU_GET_LSB(debug_trap)) {
        x86_core_soft_cpu_registers trap_cpu = X86_CORE_SOFT_CPU_STATE;

        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_except_n(context, 0x01u, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        if (context->diagnostic_provider != LIB_NULL &&
            context->diagnostic_provider->record_delivered_exception != LIB_NULL) {
            x86_core_soft_cpu_instruction diagnostic_instructions = X86_CORE_SOFT_CPU_INSTRUCTION_STATE;

            /* The task-switch #DB is a trap at the incoming task's EIP.  It is
             * delivered outside ExecFinal(), so preserve that point for the
             * fault-origin diagnostic contract without changing the current
             * instruction's saved oldcpu. */
            diagnostic_instructions.data.oldcpu = trap_cpu;
            diagnostic_instructions.data.except = X86_CORE_BASE_VCPUINS_EXCEPT_DB;
            diagnostic_instructions.data.excode = 0u;
            x86_core_soft_cpu_diagnostic_publish_snapshot(
                context->diagnostic_provider->record_delivered_exception,
                context->diagnostic_context, &trap_cpu, &diagnostic_instructions);
        }
    }
}

static void x86_core_soft_cpu_ser_task_transition_tss(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u8 nested, lib_u8 returning,
    lib_u8 check_tss_privilege, const lib_u64 *captured_descriptor)
{
    lib_u64 cross_descriptor = 0u;
    lib_u8 old_is_32;
    lib_u8 new_is_32;

    old_is_32 = x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
        X86_CORE_SOFT_CPU_STATE.data.tr.flagValid && X86_CORE_SOFT_CPU_STATE.data.tr.sys.type ==
        X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
        !X86_CORE_SOFT_CPU_GET_SELECTOR_TI(newcs)) {
        const lib_u32 misses = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_descriptors;

        if (captured_descriptor == LIB_NULL) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
                X86_CORE_SOFT_CPU_REFERENCE_OF(cross_descriptor)));
            captured_descriptor = &cross_descriptor;
        }
        if (!context->preview_mode && X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.missed_descriptors != misses)
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.task_gate_miss_mask |= 2u;
        new_is_32 = X86_CORE_SOFT_CPU_IS_DESC_TSS32AVL(*captured_descriptor) ||
            X86_CORE_SOFT_CPU_IS_DESC_TSS32BUSY(*captured_descriptor);
    } else new_is_32 = LIB_FALSE;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_transition_tss_plan(context, newcs,
        nested, returning, old_is_32, new_is_32, check_tss_privilege, captured_descriptor));
}

static void x86_core_soft_cpu_ser_task_switch_tss(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 newcs, lib_u8 nested, lib_u8 check_tss_privilege, const lib_u64 *captured_descriptor)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_transition_tss(context, newcs, nested,
        LIB_FALSE, check_tss_privilege, captured_descriptor));
}

static void x86_core_soft_cpu_ser_task_return_tss(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 backlink;

    if (!X86_CORE_SOFT_CPU_IS_PROTECTED || !X86_CORE_SOFT_CPU_STATE.data.tr.flagValid ||
        X86_CORE_SOFT_CPU_GET_SELECTOR_TI(X86_CORE_SOFT_CPU_STATE.data.tr.selector) ||
        (X86_CORE_SOFT_CPU_STATE.data.tr.sys.type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY &&
            X86_CORE_SOFT_CPU_STATE.data.tr.sys.type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY) ||
        X86_CORE_SOFT_CPU_STATE.data.tr.limit < 1u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, X86_CORE_SOFT_CPU_TASK_SWITCH_TSS_BACKLINK_OFFSET,
        X86_CORE_SOFT_CPU_REFERENCE_OF(backlink), 2u));
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(backlink) || X86_CORE_SOFT_CPU_GET_SELECTOR_TI(backlink))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_TS(backlink & 0xfffcu));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_transition_tss(context, backlink,
        LIB_FALSE, LIB_TRUE, LIB_FALSE, LIB_NULL));
}
/* regular execute control */
static void x86_core_soft_cpu_e_push(x86_core_base_machine_cpu_execution_context *context, lib_uptr rdata, lib_u8 byte)
{
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
        !X86_CORE_SOFT_CPU_IS_PROTECTED && (X86_CORE_SOFT_CPU_GET_STACK_SIZE == 2 ? X86_CORE_SOFT_CPU_STATE.data.sp :
            X86_CORE_SOFT_CPU_STATE.data.esp) == 1u)
    {
        lib_u8 index = 0u;
        lib_u8 opcode;
        while (index < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen &&
            x86_core_soft_cpu_instruction_is_prefix(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[index], context->cpu_profile)) ++index;
        opcode = index < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen ?
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[index] : 0u;
        if (opcode == 0x9cu || (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
            ((opcode >= 0x50u && opcode <= 0x57u) || opcode == 0x68u ||
            opcode == 0x6au || opcode == 0x06u || opcode == 0x0eu ||
            opcode == 0x16u || opcode == 0x1eu || opcode == 0xffu ||
            opcode == 0x0fu)))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_execution_raise_exception(
                context, X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN, 0u));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context, rdata, byte));
}
static void x86_core_soft_cpu_e_call_far(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte)
{
    lib_u64 descriptor;
    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_call_far_real(context, newcs, neweip, byte));
    }
    else
    {
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_type = X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) ?
            (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) : 0u;
        if (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor)) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_check_direct_code(context, newcs, descriptor));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_call_far(context, newcs, neweip, byte, descriptor));
        }
        else if (X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_call_far_call_gate(context, newcs,
                context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
                    (X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE32(descriptor) ? 4u : 2u) : byte, descriptor));
        else if (X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_call_far_task_gate(context, newcs, descriptor));
        else if (X86_CORE_SOFT_CPU_IS_DESC_TSS(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_call_far_tss(context, newcs, descriptor));
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
        }
    }
}
static void x86_core_soft_cpu_e_call_near(x86_core_base_machine_cpu_execution_context *context, lib_u32 neweip, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_call_near(context, neweip, byte));
}
static void x86_core_soft_cpu_e_int3(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_real(context, 0x03, byte, LIB_TRUE));
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected(context, 0x03u, byte,
            LIB_TRUE, LIB_FALSE, LIB_NULL));
    }
}
static void x86_core_soft_cpu_e_into(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    if (X86_CORE_SOFT_CPU_GET_EFLAGS_OF)
    {
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_real(context, 0x04, byte, LIB_TRUE));
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected(context, 0x04u, byte,
                LIB_TRUE, LIB_FALSE, LIB_NULL));
        }
    }
}
static void x86_core_soft_cpu_ser_int_vm86(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u8 byte)
{
    lib_u16 iomap_base, oldflags;
    lib_u32 bitmap_offset, vector;
    lib_u8 bitmap;
    x86_core_soft_cpu_data_sreg newcs = X86_CORE_SOFT_CPU_STATE.data.cs;

    if (!X86_CORE_SOFT_CPU_STATE.data.tr.flagValid ||
        X86_CORE_SOFT_CPU_STATE.data.tr.sys.type != X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY ||
        X86_CORE_SOFT_CPU_STATE.data.tr.limit < 0x67u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, 0x66u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(iomap_base), 2u));
    bitmap_offset = (lib_u32)iomap_base - 32u + (intid >> 3u);
    if (bitmap_offset > X86_CORE_SOFT_CPU_STATE.data.tr.limit)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_tss(context, bitmap_offset,
        X86_CORE_SOFT_CPU_REFERENCE_OF(bitmap), 1u));
    if (bitmap & (1u << (intid & 7u))) {
        if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL < 3u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected(context, intid, byte,
            LIB_TRUE, LIB_FALSE, LIB_NULL));
        return;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_frame(context, 2u, 3u, 0u, LIB_TRUE));
    oldflags = x86_core_soft_cpu_e_real_flags_image_16(context, X86_CORE_SOFT_CPU_STATE.data.flags);
    if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL < 3u)
        oldflags = (oldflags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL)) |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | (X86_CORE_SOFT_CPU_GET_EFLAGS_VIF ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
        X86_CORE_SOFT_CPU_REFERENCE_OF(oldflags), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
        X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cs.selector), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_push(context,
        X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ip), 2u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_read_linear(context, (lib_u32)intid * 4u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(vector), 4u, 3u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &newcs,
        X86_CORE_SOFT_CPU_MASK_U16(vector >> 16u)));
    if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 3u) X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
    else X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF);
    X86_CORE_SOFT_CPU_CLR_EFLAGS_TF;
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs;
    X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U16(vector);
}
static void x86_core_soft_cpu_e_int_n(x86_core_base_machine_cpu_execution_context *context, lib_u8 intid, lib_u8 byte)
{
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_real(context, intid, byte, LIB_TRUE));
    }
    else
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_GET_EFLAGS_VM && (X86_CORE_SOFT_CPU_STATE.data.cr4 & X86_CORE_SOFT_CPU_VCPU_CR4_VME))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_vm86(context, intid, byte));
        else if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM && X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL < 3)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_protected(context, intid, byte,
                LIB_TRUE, LIB_FALSE, LIB_NULL));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0u;
}
static lib_bool x86_core_soft_cpu_e_timing_charge(x86_core_base_machine_cpu_execution_context *context, lib_u64 ticks)
{
    if (ticks > LIB_UINT64_MAX - context->timing_result.event_ticks) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return LIB_FALSE;
    }
    context->timing_result.event_ticks += ticks;
    return LIB_TRUE;
}

/* Failed work has no successful INT/TS latency. Its accepted transfer prefix
 * and actual service/waits are an explicit L2 event, never a retirement. */
static void x86_core_soft_cpu_e_timing_failed_prefix(x86_core_base_machine_cpu_execution_context *context)
{
    const lib_u64 accepted = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    const lib_u64 allocated = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks;
    lib_u64 ticks;

    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30) return;
    if (allocated > accepted) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    ticks = accepted - allocated;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        !x86_core_soft_cpu_80486_bus_scope_cost(context, ticks, &ticks)) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks = accepted;
    if (x86_core_soft_cpu_e_timing_charge(context, ticks)) x86_core_soft_cpu_bus_clear_observation(context);
}

/* Recursive entries own only their access/service observations; the
 * interrupted form retains its counters. No cache/TLB/FIFO state is swapped. */
static x86_core_soft_cpu_access_timing x86_core_soft_cpu_e_begin_access(x86_core_base_machine_cpu_execution_context *context)
{
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
        return (x86_core_soft_cpu_access_timing){0};

    const x86_core_soft_cpu_access_timing access = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing = (x86_core_soft_cpu_access_timing){0};
    return access;
}

static void x86_core_soft_cpu_e_end_access(x86_core_base_machine_cpu_execution_context *context,
    const x86_core_soft_cpu_access_timing *access)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing = *access;
}

static void x86_core_soft_cpu_e_timing_entry(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 before, lib_u64 allocated_before, lib_u64 setup, lib_u64 base)
{
    const lib_u64 accepted = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    const lib_u64 allocated = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks;
    lib_u64 own;

    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30) return;
    if (context->bus_timing.invalid || allocated_before > before ||
        accepted < before || allocated < allocated_before ||
        allocated - allocated_before > accepted - before) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    own = accepted - before - (allocated - allocated_before);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks += own;
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == 0u) {
        if (base == 0u) X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_INTERNAL_ERROR);
        else own = base;
    }
    if (own > LIB_UINT64_MAX - setup ||
        (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
         !x86_core_soft_cpu_80486_bus_scope_cost(context, setup + own, &own))) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) own += setup;
    (void)x86_core_soft_cpu_e_timing_charge(context, own);
}

static void x86_core_soft_cpu_e_external_entry_error(x86_core_base_machine_cpu_execution_context *context)
{
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == X86_CORE_BASE_VCPUINS_EXCEPT_GP ||
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == X86_CORE_BASE_VCPUINS_EXCEPT_NP ||
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == X86_CORE_BASE_VCPUINS_EXCEPT_SS ||
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == X86_CORE_BASE_VCPUINS_EXCEPT_TS)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode |= 1u;
}

static void x86_core_soft_cpu_e_intr_n(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 intid, lib_u8 byte, lib_bool nmi)
{
    const lib_u32 entry_cr0 = X86_CORE_SOFT_CPU_STATE.data.cr0;
    const lib_u32 entry_flags = X86_CORE_SOFT_CPU_STATE.data.eflags;
    const lib_u8 entry_cpl = X86_CORE_SOFT_CPU_GET_CPL;
    const lib_u64 before = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    const lib_u64 allocated_before = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks;
    const lib_bool odd_stack = (X86_CORE_SOFT_CPU_STATE.data.sp & 1u) != 0u;
    lib_bool task_entry = LIB_FALSE;
    const x86_core_soft_cpu_access_timing access = x86_core_soft_cpu_e_begin_access(context);

    context->repeat_compare_flags_valid = LIB_FALSE;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        context->source_repeat_active = LIB_FALSE;
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        x86_core_soft_cpu_ser_int_real(context, intid, byte, LIB_TRUE);
    }
    else
    {
        x86_core_soft_cpu_ser_int_protected(context, intid, byte, LIB_FALSE, LIB_FALSE, &task_entry);
        x86_core_soft_cpu_e_external_entry_error(context);
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0u;
        x86_core_soft_cpu_e_timing_entry(context, before, allocated_before, nmi ? 3u : 11u,
            x86_core_soft_cpu_80486_interrupt_entry_cost(context,
                entry_cr0, entry_flags, entry_cpl, task_entry));
    } else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
        x86_core_soft_cpu_e_timing_entry(context, before, allocated_before, 0u,
            (nmi ? 38u : 49u) + (odd_stack ? 12u : 0u));
    }
    x86_core_soft_cpu_e_end_access(context, &access);
}
static lib_u8 x86_core_soft_cpu_e_exception_has_error_code(lib_u8 exid)
{
    return exid == 0x08u || exid == 0x0au || exid == 0x0bu ||
        exid == 0x0cu || exid == 0x0du || exid == 0x0eu || exid == 0x11u;
}

static void x86_core_soft_cpu_e_except_n(x86_core_base_machine_cpu_execution_context *context, lib_u8 exid, lib_u8 byte)
{
    lib_u32 oldflags = X86_CORE_SOFT_CPU_STATE.data.eflags;
    const lib_u32 entry_cr0 = X86_CORE_SOFT_CPU_STATE.data.cr0;
    const lib_u8 entry_cpl = X86_CORE_SOFT_CPU_GET_CPL;
    const lib_u64 before = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    const lib_u64 allocated_before = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks;
    const lib_bool odd_stack = (X86_CORE_SOFT_CPU_STATE.data.sp & 1u) != 0u;
    const lib_u64 setup_ticks = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
        x86_core_soft_cpu_80486_exception_setup_cost(context, exid) : 0u;
    lib_bool task_entry = LIB_FALSE;

    const x86_core_soft_cpu_access_timing access = x86_core_soft_cpu_e_begin_access(context);
    context->repeat_compare_flags_valid = LIB_FALSE;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        context->source_repeat_active = LIB_FALSE;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX && exid == 1u)
        X86_CORE_SOFT_CPU_STATE.data.dr7 &= ~X86_CORE_SOFT_CPU_VCPU_DR7_GD;
    /* Fault images set RF; the rollback checkpoint and trap images do not.
     * Gate entry clears live RF, while task entry loads the incoming TSS. */
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
        X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except, 1u << exid) &&
        exid != 0x08u && exid != 0x09u) X86_CORE_SOFT_CPU_SET_EFLAGS_RF;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except &= ~(1u << exid);
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        x86_core_soft_cpu_ser_int_real(context, exid, byte, LIB_TRUE);
    }
    else
    {
        x86_core_soft_cpu_ser_int_protected(context, exid, byte,
            LIB_FALSE, x86_core_soft_cpu_e_exception_has_error_code(exid), &task_entry);
        x86_core_soft_cpu_e_external_entry_error(context);
    }
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) X86_CORE_SOFT_CPU_STATE.data.eflags = oldflags;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0u;
        x86_core_soft_cpu_e_timing_entry(context, before, allocated_before, setup_ticks,
            x86_core_soft_cpu_80486_interrupt_entry_cost(context,
                entry_cr0, oldflags, entry_cpl, task_entry));
    } else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
        /* Divide/CHKIND own combined successful nominal rows. Only the
         * independently delivered step trap needs a separate entry floor. */
        if (exid == 1u)
            x86_core_soft_cpu_e_timing_entry(context, before, allocated_before, 0u,
                38u + (odd_stack ? 12u : 0u));
        else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) x86_core_soft_cpu_e_timing_failed_prefix(context);
    }
    x86_core_soft_cpu_e_end_access(context, &access);
}
static void x86_core_soft_cpu_ser_iret_protected_outer(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 byte)
{
    lib_u16 newcs;
    lib_u16 newss;
    lib_u32 neweip;
    lib_u32 newesp;
    lib_u32 newflags;
    lib_u32 selector;
    lib_u64 code_desc;
    lib_u64 ss_desc;
    lib_u8 oldcpl;
    lib_u8 newcpl;
    lib_u32 flags_mask;
    x86_core_soft_cpu_data_sreg newcs_cache;
    x86_core_soft_cpu_data_sreg newss_cache;

    oldcpl = X86_CORE_SOFT_CPU_GET_CPL;
    /* Ordinary protected IRET never restores VM; old CPL controls IOPL/IF. */
    flags_mask = x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile) | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
    if (oldcpl != 0u) {
        flags_mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            flags_mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP;
        if (oldcpl > X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL) flags_mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    }
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 10u));
        flags_mask |= 0xffff0000u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 2u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 2u));
        newcs = X86_CORE_SOFT_CPU_MASK_U16(selector);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newflags), 2u));
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        newflags = X86_CORE_SOFT_CPU_MASK_U16(newflags);
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 20u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
        newcs = X86_CORE_SOFT_CPU_MASK_U16(selector);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 8u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newflags), 4u));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    newcpl = (lib_u8)X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs);
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(code_desc) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) &&
            X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) != newcpl) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(code_desc) &&
            X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > newcpl)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc)) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    }
    if (newcpl <= oldcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    }
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 6u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 2u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 8u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 2u));
        newesp = X86_CORE_SOFT_CPU_MASK_U16(newesp);
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 12u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 16u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    newss = X86_CORE_SOFT_CPU_MASK_U16(selector);
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newss) ||
        X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newss) != newcpl) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newss & 0xfffcu));
    }
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, newcpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache, neweip,
        1u, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_stack_sreg(context, newss, newcpl,
        &newss_cache, ss_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newss,
        X86_CORE_SOFT_CPU_REFERENCE_OF(ss_desc)));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
    if (newss_cache.seg.data.big)
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = newesp;
    else
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(newesp);
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
        (X86_CORE_SOFT_CPU_STATE.data.eflags & flags_mask) | (newflags & ~flags_mask));
    x86_core_soft_cpu_ser_return_outer_cleanup_sregs(context, newcpl);
}
static void x86_core_soft_cpu_ser_iret_protected_same(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 byte)
{
    lib_u16 newcs;
    lib_u32 neweip;
    lib_u32 neweflags = 0u;
    lib_u32 selector;
    lib_u32 mask = x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile);
    lib_u64 code_desc;
    lib_u8 cpl;
    x86_core_soft_cpu_data_sreg newcs_cache;

    cpl = X86_CORE_SOFT_CPU_GET_CPL;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 6u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 2u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 2u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 2u));
        neweip = X86_CORE_SOFT_CPU_MASK_U16(neweip);
        mask |= 0xffff0000u;
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 12u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4u));
        selector = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 8u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 4u));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    newcs = X86_CORE_SOFT_CPU_MASK_U16(selector);
    if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs) != cpl)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if ((X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(code_desc) && X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) > cpl) ||
        (X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(code_desc) && X86_CORE_SOFT_CPU_GET_DESC_DPL(code_desc) != cpl))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
    if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(code_desc))
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
    newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_prepare_code_sreg(context, newcs, cpl,
        &newcs_cache, code_desc));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &newcs_cache, neweip,
        1u, 0, 1));
    if (cpl) {
        mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP;
        if (cpl > X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL) mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_xdt(context, newcs,
        X86_CORE_SOFT_CPU_REFERENCE_OF(code_desc)));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
        (neweflags & ~mask) | (X86_CORE_SOFT_CPU_STATE.data.eflags & mask));
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, byte * 3u, 16u);
        break;
    case 4:
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, byte * 3u, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
/* Build the architectural real-mode-style cache used after a CPL0 32-bit
 * IRET return to virtual-8086 mode.  The return-frame selectors are not
 * protected-mode selectors: they cannot require a descriptor-table lookup
 * and therefore this helper is deliberately infallible. */
static void x86_core_soft_cpu_ser_iret_vm86_sreg(x86_core_soft_cpu_data_sreg *rsreg,
    lib_u16 selector, lib_u8 sregtype)
{
    rsreg->flagValid = LIB_TRUE;
    rsreg->selector = selector;
    rsreg->base = (lib_u32)selector << 4u;
    rsreg->limit = 0x0000ffffu;
    rsreg->dpl = 3u;
    rsreg->sregtype = sregtype;
    rsreg->accessed = LIB_FALSE;
    rsreg->seg.executable = sregtype == X86_CORE_SOFT_CPU_SREG_CODE;
    if (sregtype == X86_CORE_SOFT_CPU_SREG_CODE) {
        rsreg->seg.exec.defsize = LIB_FALSE;
        rsreg->seg.exec.conform = LIB_FALSE;
        rsreg->seg.exec.readable = LIB_TRUE;
    } else {
        rsreg->seg.data.big = LIB_FALSE;
        rsreg->seg.data.expdown = LIB_FALSE;
        rsreg->seg.data.writable = LIB_TRUE;
    }
}
static void x86_core_soft_cpu_ser_iret_protected_to_vm86(
    x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 neweip;
    lib_u32 newflags;
    lib_u32 newesp;
    lib_u32 selector;
    lib_u16 newcs, newss, newes, newds, newfs, newgs;
    x86_core_soft_cpu_data_sreg newcs_cache = X86_CORE_SOFT_CPU_STATE.data.cs;
    x86_core_soft_cpu_data_sreg newss_cache = X86_CORE_SOFT_CPU_STATE.data.ss;
    x86_core_soft_cpu_data_sreg newes_cache = X86_CORE_SOFT_CPU_STATE.data.es;
    x86_core_soft_cpu_data_sreg newds_cache = X86_CORE_SOFT_CPU_STATE.data.ds;
    x86_core_soft_cpu_data_sreg newfs_cache = X86_CORE_SOFT_CPU_STATE.data.fs;
    x86_core_soft_cpu_data_sreg newgs_cache = X86_CORE_SOFT_CPU_STATE.data.gs;

    /* This is the full 80386 32-bit VM86 return frame.  Every read precedes
     * publication so a failed stack read leaves the CPL0 frame intact. */
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 36u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newcs = X86_CORE_SOFT_CPU_MASK_U16(selector);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 8u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(newflags), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 12u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(newesp), 4u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 16u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newss = X86_CORE_SOFT_CPU_MASK_U16(selector);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 20u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newes = X86_CORE_SOFT_CPU_MASK_U16(selector);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 24u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newds = X86_CORE_SOFT_CPU_MASK_U16(selector);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 28u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newfs = X86_CORE_SOFT_CPU_MASK_U16(selector);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 32u,
        X86_CORE_SOFT_CPU_REFERENCE_OF(selector), 4u));
    newgs = X86_CORE_SOFT_CPU_MASK_U16(selector);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newcs_cache, newcs, X86_CORE_SOFT_CPU_SREG_CODE);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newss_cache, newss, X86_CORE_SOFT_CPU_SREG_STACK);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newes_cache, newes, X86_CORE_SOFT_CPU_SREG_DATA);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newds_cache, newds, X86_CORE_SOFT_CPU_SREG_DATA);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newfs_cache, newfs, X86_CORE_SOFT_CPU_SREG_DATA);
    x86_core_soft_cpu_ser_iret_vm86_sreg(&newgs_cache, newgs, X86_CORE_SOFT_CPU_SREG_DATA);
    X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
        (newflags & ~x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile)) |
        (X86_CORE_SOFT_CPU_STATE.data.eflags & x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile)));
    X86_CORE_SOFT_CPU_STATE.data.cs = newcs_cache;
    X86_CORE_SOFT_CPU_STATE.data.ss = newss_cache;
    X86_CORE_SOFT_CPU_STATE.data.es = newes_cache;
    X86_CORE_SOFT_CPU_STATE.data.ds = newds_cache;
    X86_CORE_SOFT_CPU_STATE.data.fs = newfs_cache;
    X86_CORE_SOFT_CPU_STATE.data.gs = newgs_cache;
    X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
    X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = newesp;
    X86_CORE_SOFT_CPU_MAKE_CPL(3u);
}
static void x86_core_soft_cpu_e_iret(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u16 newcs;
    lib_u16 return_cs;
    lib_u32 neweip = 0u, neweflags = 0u;
    lib_u32 xs_sel;
    lib_u32 mask = x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile);
    x86_core_soft_cpu_data_sreg ccs = X86_CORE_SOFT_CPU_STATE.data.cs;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 && context->nec_md_write_enabled)
        mask &= ~X86_CORE_SOFT_CPU_NEC_PSW_MD;
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
        context->nmi_in_service = LIB_FALSE;
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP;
        switch (byte)
        {
        case 2:
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_iret_pop_286(context));
            else X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 6));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 2));
            newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 2));
            mask |= 0xffff0000;
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 12));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 4));
            newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 4));
            /* cpu_state.data.eflags = (neweflags & 0x00257fd5) | (cpu_state.data.eflags & 0x001a0000); */
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
        X86_CORE_SOFT_CPU_STATE.data.cs = ccs;
        X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
        X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
            (neweflags & ~mask) | (X86_CORE_SOFT_CPU_STATE.data.eflags & mask));
        if (!x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
            context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_INTR;
    }
    else
    {
        if (!X86_CORE_SOFT_CPU_GET_EFLAGS_VM && !X86_CORE_SOFT_CPU_GET_EFLAGS_NT) {
            lib_u32 return_flags = 0u;

            switch (byte) {
            case 2:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 6u));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u,
                    X86_CORE_SOFT_CPU_REFERENCE_OF(return_flags), 2u));
                break;
            case 4:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 12u));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 8u,
                    X86_CORE_SOFT_CPU_REFERENCE_OF(return_flags), 4u));
                if (X86_CORE_SOFT_CPU_BIT_IS_SET(return_flags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM) && !X86_CORE_SOFT_CPU_GET_CPL) {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_iret_protected_to_vm86(context));
                    return;
                }
                break;
            default:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
                break;
            }
            if (!X86_CORE_SOFT_CPU_BIT_IS_SET(return_flags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM)) {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, byte,
                    X86_CORE_SOFT_CPU_REFERENCE_OF(return_cs), 2u));
                if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(return_cs) <= X86_CORE_SOFT_CPU_GET_CPL) {
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_iret_protected_same(context,
                        byte));
                    return;
                }
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_iret_protected_outer(context, byte));
                return;
            }
        }
        if (X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
        {
            /* RETURN-FROM-VIRTUAL-8086-MODE */
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
                mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP;
            if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 3)
            {
                switch (byte)
                {
                case 2:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 6));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 2));
                    newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 2));
                    mask |= (0xffff0000 | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 12));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 4));
                    newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 4));
                    mask |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
                    break;
                }
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_load_sreg(context, &ccs, newcs));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_logical(context, &ccs, neweip, 0x01, 0, 1));
                X86_CORE_SOFT_CPU_STATE.data.cs = ccs;
                X86_CORE_SOFT_CPU_STATE.data.eip = neweip;
                X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
                    (neweflags & ~mask) | (X86_CORE_SOFT_CPU_STATE.data.eflags & mask));
            }
            else
            {
                /* trap to virtual-8086 monitor */
                if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu = X86_CORE_SOFT_CPU_STATE;
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
        }
        else if (X86_CORE_SOFT_CPU_GET_EFLAGS_NT)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_return_tss(context));
        }
        else
        {
            switch (byte)
            {
            case 2:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 6));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 2));
                newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 2));
                break;
            case 4:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 12));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 4));
                newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(neweflags), 4));
                break;
            default:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
                break;
            }
            /* CPL0 32-bit VM86 return is handled before this legacy pop path
             * can publish its first frame field.  This retained path has no
             * other supported protected return contract. */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0));
        }
    }
}
static void x86_core_soft_cpu_e_jcc(x86_core_base_machine_cpu_execution_context *context, lib_u32 csrc, lib_u8 byte, lib_u8 condition)
{
    if (condition)
    {
        if (byte != 1u && byte != 2u && byte != 4u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        const lib_u32 neweip = x86_core_base_cpu_control_relative(X86_CORE_SOFT_CPU_STATE.data.eip, csrc,
            byte * 8u, 32u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_jmp_near(context, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_e_jmp_far(x86_core_base_machine_cpu_execution_context *context, lib_u16 newcs, lib_u32 neweip, lib_u8 byte)
{
    lib_u64 descriptor;
    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_jmp_far_real(context, newcs, neweip, byte));
    }
    else
    {
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_type = X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) ?
            (lib_u8)X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) : 0u;
        if (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor)) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ksa_check_direct_code(context, newcs, descriptor));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_jmp_far(context, newcs, neweip, byte, descriptor));
        }
        else if (X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_jmp_far_call_gate(context, newcs, descriptor));
        else if (X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_jmp_far_task_gate(context, newcs, descriptor));
        else if (X86_CORE_SOFT_CPU_IS_DESC_TSS(descriptor))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_task_switch_tss(context, newcs,
                LIB_FALSE, LIB_TRUE, &descriptor));
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
        }
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = X86_CORE_SOFT_CPU_STATE.data.eip;
}
static void x86_core_soft_cpu_e_jmp_near(x86_core_base_machine_cpu_execution_context *context, lib_u32 neweip, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_jmp_near(context, neweip, byte));
}
static void x86_core_soft_cpu_e_load_far(x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg, lib_uptr rdest, lib_u16 selector, lib_u32 offset, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, rsreg, selector));
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, rdest, X86_CORE_SOFT_CPU_REFERENCE_OF(offset), 2));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, rdest, X86_CORE_SOFT_CPU_REFERENCE_OF(offset), 4));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_e_pop_sreg(x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_data_sreg *rsreg, lib_u8 byte)
{
    lib_u32 selector;
    lib_u32 cesp;

    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        cesp = X86_CORE_SOFT_CPU_STATE.data.sp;
        break;
    case 4:
        cesp = X86_CORE_SOFT_CPU_STATE.data.esp;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_ss(context, cesp, X86_CORE_SOFT_CPU_REFERENCE_OF(selector),
        byte));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, rsreg,
        X86_CORE_SOFT_CPU_MASK_U16(selector)));
    switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
    {
    case 2:
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, byte, 16u);
        break;
    case 4:
        X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, byte, 32u);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    if (rsreg->sregtype == X86_CORE_SOFT_CPU_SREG_STACK ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ||
        !x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
        context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT;
}
static void x86_core_soft_cpu_e_loopcc(x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode)
{
    const lib_bool wide = X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 4;
    const x86_core_base_cpu_control_loop_result loop = x86_core_base_cpu_control_loop(X86_CORE_SOFT_CPU_STATE.data.ecx,
        wide ? 32u : 16u, X86_CORE_SOFT_CPU_STATE.data.eflags, opcode);

    /* Commit the count only after a taken target passes the near-jump checks. */
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm),
        1, loop.taken));
    if (wide) X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = loop.count;
    else X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(loop.count);
}
static void x86_core_soft_cpu_e_ret_near(x86_core_base_machine_cpu_execution_context *context, lib_u16 parambyte, lib_u8 byte)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_ret_near(context, parambyte, byte));
}
static void x86_core_soft_cpu_e_ret_far(x86_core_base_machine_cpu_execution_context *context, lib_u16 parambyte, lib_u16 byte)
{
    lib_u16 newcs;
    lib_u32 xs_sel;
    lib_u32 neweip = 0;
    lib_u64 descriptor;
    switch (byte)
    {
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 2));
        xs_sel = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 2u, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 2));
        newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_pop(context, 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u, X86_CORE_SOFT_CPU_REFERENCE_OF(neweip), 4));
        xs_sel = 0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 4u, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), 4));
        newcs = X86_CORE_SOFT_CPU_MASK_U16(xs_sel);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
    if (!X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_ret_far_real(context, newcs, neweip,
            X86_CORE_SOFT_CPU_MASK_U16(parambyte + byte * 2u), byte));
    }
    else
    {
        if (X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(newcs))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, newcs, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
        if (!X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
        }
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs) < X86_CORE_SOFT_CPU_GET_CPL)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
        }
        if (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor))
        {
            if (X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) > X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs))
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
            }
        }
        else if (X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) != X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(newcs & 0xfffcu));
        }
        if (!X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor))
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NP(newcs & 0xfffcu));
        }
        if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(newcs) > X86_CORE_SOFT_CPU_GET_CPL)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_ret_far_outer(context, newcs, neweip, parambyte, byte, descriptor));
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_ret_far_same(context, newcs, neweip,
                X86_CORE_SOFT_CPU_MASK_U16(parambyte + byte * 2u), byte, descriptor));
        }
    }
}

/* arithmetic unit */
_Static_assert(X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF == X86_CORE_BASE_CPU_ALU_CF && X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF == X86_CORE_BASE_CPU_ALU_PF &&
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF == X86_CORE_BASE_CPU_ALU_AF && X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF == X86_CORE_BASE_CPU_ALU_ZF &&
    X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF == X86_CORE_BASE_CPU_ALU_SF && X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF == X86_CORE_BASE_CPU_ALU_OF,
    "ALU and CPU flag positions must agree");

static void x86_core_soft_cpu_alu_flags(x86_core_base_machine_cpu_execution_context *context, lib_u32 mask, lib_u32 flags)
{
    X86_CORE_SOFT_CPU_STATE.data.eflags = (X86_CORE_SOFT_CPU_STATE.data.eflags & ~mask) | flags;
}

static void x86_core_soft_cpu_alu_szp(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_alu_flags(context, X86_CORE_BASE_CPU_ALU_SZP, x86_core_base_cpu_alu_szp((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit));
}

static lib_u32 x86_core_soft_cpu_compare_operands(x86_core_base_machine_cpu_execution_context *context)
{
    const lib_u8 bit = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit;
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bit);
    const x86_core_base_cpu_alu_result out = x86_core_base_cpu_alu_arithmetic(
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 & mask,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 & mask, 0u, bit, LIB_TRUE);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = out.value;
    return out.flags;
}


static void x86_core_soft_cpu_kas_move_index(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte, lib_u8 flagsi, lib_u8 flagdi)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_base_mask |= (flagsi ? 0x40u : 0u) | (flagdi ? 0x80u : 0u);
    const lib_bool backward = X86_CORE_SOFT_CPU_GET_EFLAGS_DF != 0u;
    if (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 2) {
        if (flagdi) X86_CORE_SOFT_CPU_WRITE_GPR16(di) = (lib_u16)x86_core_base_cpu_string_index(X86_CORE_SOFT_CPU_STATE.data.di, byte, 16u, backward);
        if (flagsi) X86_CORE_SOFT_CPU_WRITE_GPR16(si) = (lib_u16)x86_core_base_cpu_string_index(X86_CORE_SOFT_CPU_STATE.data.si, byte, 16u, backward);
    } else {
        if (flagdi) X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = x86_core_base_cpu_string_index(X86_CORE_SOFT_CPU_STATE.data.edi, byte, 32u, backward);
        if (flagsi) X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = x86_core_base_cpu_string_index(X86_CORE_SOFT_CPU_STATE.data.esi, byte, 32u, backward);
    }
}

/* 12 and 20 encode an immediate byte extended to a word or dword.
 * Keep decoder tags and operand observations local to the CPU. */
static lib_u8 x86_core_soft_cpu_alu_operands(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest,
    lib_u64 src, lib_u8 bit, x86_core_soft_cpu_instruction_data_arithtype family)
{
    if (bit == 12u || bit == 20u) {
        src = (lib_u64)x86_core_base_cpu_data_signed((lib_u32)src, 8u);
        bit = bit == 12u ? 16u : 32u;
    }
    if (bit != 8u && bit != 16u && bit != 32u) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit);
        return 0u;
    }
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bit);
    const lib_u32 a = (lib_u32)dest & mask;
    const lib_u32 b = (lib_u32)src & mask;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = (x86_core_soft_cpu_instruction_data_arithtype)(family + (bit >> 4u));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = a;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = b;
    return bit;
}

static void x86_core_soft_cpu_alu_commit(x86_core_base_machine_cpu_execution_context *context, x86_core_base_cpu_alu_result out,
    lib_u32 written)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = out.value;
    x86_core_soft_cpu_alu_flags(context, written, out.flags);
}

static void x86_core_soft_cpu_a_add(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_ADD8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_arithmetic((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, 0u, bit, LIB_FALSE), X86_CORE_BASE_CPU_ALU_ALL);
}

static void x86_core_soft_cpu_a_adc(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_ADC8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_arithmetic((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, X86_CORE_SOFT_CPU_GET_EFLAGS_CF, bit, LIB_FALSE), X86_CORE_BASE_CPU_ALU_ALL);
}

static void x86_core_soft_cpu_a_sub(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_SUB8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_arithmetic((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, 0u, bit, LIB_TRUE), X86_CORE_BASE_CPU_ALU_ALL);
}

static void x86_core_soft_cpu_a_sbb(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_SBB8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_arithmetic((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, X86_CORE_SOFT_CPU_GET_EFLAGS_CF, bit, LIB_TRUE), X86_CORE_BASE_CPU_ALU_ALL);
}

static void x86_core_soft_cpu_a_cmp(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_CMP8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_arithmetic((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, 0u, bit, LIB_TRUE), X86_CORE_BASE_CPU_ALU_ALL);
}

static void x86_core_soft_cpu_a_and(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_AND8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_and((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, bit), X86_CORE_BASE_CPU_ALU_LOGIC);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_test(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_TEST8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_and((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, bit), X86_CORE_BASE_CPU_ALU_LOGIC);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_or(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_OR8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_or((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, bit), X86_CORE_BASE_CPU_ALU_LOGIC);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_xor(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u64 src, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, src, bit, X86_CORE_SOFT_CPU_XOR8);
    if (!bit) return;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_xor((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2, bit), X86_CORE_BASE_CPU_ALU_LOGIC);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_inc(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, 1u, bit, X86_CORE_SOFT_CPU_ADD8);
    if (bit) x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_step((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        bit, LIB_FALSE), X86_CORE_BASE_CPU_ALU_STEP);
}

static void x86_core_soft_cpu_a_dec(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u8 bit)
{
    bit = x86_core_soft_cpu_alu_operands(context, dest, 1u, bit, X86_CORE_SOFT_CPU_SUB8);
    if (bit) x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_step((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1,
        bit, LIB_TRUE), X86_CORE_BASE_CPU_ALU_STEP);
}

static void x86_core_soft_cpu_a_not(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u8 bit)
{
    if (!x86_core_soft_cpu_alu_operands(context, dest, 0u, bit, X86_CORE_SOFT_CPU_ARITHTYPE_NULL)) return;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_ARITHTYPE_NULL;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = x86_core_base_cpu_alu_not((lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1, bit);
}

static void x86_core_soft_cpu_a_neg(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u8 bit)
{
    x86_core_soft_cpu_a_sub(context, 0u, dest, bit);
}

static void x86_core_soft_cpu_product_flags(x86_core_base_machine_cpu_execution_context *context, lib_bool overflow)
{
    const lib_u32 mask = X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    x86_core_soft_cpu_alu_flags(context, mask, overflow ? mask : 0u);
}

static void x86_core_soft_cpu_full_product(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 src, lib_u8 bit, lib_bool is_signed)
{
    if (bit != 8u && bit != 16u && bit != 32u) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bit);
    const lib_u32 a = X86_CORE_SOFT_CPU_STATE.data.eax & mask;
    const lib_u32 b = (lib_u32)src & mask;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = a;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = b;
    const x86_core_base_cpu_alu_product product = x86_core_base_cpu_alu_multiply(a, b, bit, is_signed);
    if (bit == 8u) {
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = (lib_u16)product.value;
    } else if (bit == 16u) {
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = (lib_u16)(product.value >> 16u);
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = (lib_u16)product.value;
    } else {
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = (lib_u32)(product.value >> 32u);
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = (lib_u32)product.value;
    }
    x86_core_soft_cpu_product_flags(context, product.overflow);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = product.value;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_BASE_CPU_ALU_SZP | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_mul(x86_core_base_machine_cpu_execution_context *context, lib_u64 src, lib_u8 bit)
{
    x86_core_soft_cpu_full_product(context, src, bit, LIB_FALSE);
}

static void x86_core_soft_cpu_a_imul(x86_core_base_machine_cpu_execution_context *context, lib_u64 src, lib_u8 bit)
{
    x86_core_soft_cpu_full_product(context, src, bit, LIB_TRUE);
}

static void x86_core_soft_cpu_divide_pair(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 src, lib_u8 bit, lib_bool is_signed)
{
    lib_u64 dividend;
    switch (bit) {
    case 8: dividend = X86_CORE_SOFT_CPU_STATE.data.ax; break;
    case 16: dividend = ((lib_u32)X86_CORE_SOFT_CPU_STATE.data.dx << 16u) | X86_CORE_SOFT_CPU_STATE.data.ax; break;
    case 32: dividend = ((lib_u64)X86_CORE_SOFT_CPU_STATE.data.edx << 32u) | X86_CORE_SOFT_CPU_STATE.data.eax; break;
    default: X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit)); return;
    }
    const lib_u32 divisor = (lib_u32)src & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = dividend;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = divisor;
    const x86_core_base_cpu_alu_division out = x86_core_base_cpu_alu_divide(dividend, divisor, bit, is_signed);
    if (!out.valid || (is_signed && context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            bit != 32u && out.quotient == (1u << (bit - 1u)))) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_DE(0));
    } else if (bit == 8u) {
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) = (lib_u8)out.quotient;
        X86_CORE_SOFT_CPU_WRITE_GPR8(ah) = (lib_u8)out.remainder;
    } else if (bit == 16u) {
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = (lib_u16)out.quotient;
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = (lib_u16)out.remainder;
    } else {
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = out.quotient;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = out.remainder;
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = ((lib_u64)out.remainder << bit) | out.quotient;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_BASE_CPU_ALU_ALL;
}

static void x86_core_soft_cpu_a_div(x86_core_base_machine_cpu_execution_context *context, lib_u64 src, lib_u8 bit)
{
    x86_core_soft_cpu_divide_pair(context, src, bit, LIB_FALSE);
}

static void x86_core_soft_cpu_a_idiv(x86_core_base_machine_cpu_execution_context *context, lib_u64 src, lib_u8 bit)
{
    x86_core_soft_cpu_divide_pair(context, src, bit, LIB_TRUE);
}

static void x86_core_soft_cpu_short_product(x86_core_base_machine_cpu_execution_context *context, lib_u8 bit)
{
    const lib_u32 mask = x86_core_base_cpu_alu_mask(bit);
    const x86_core_base_cpu_alu_product product = x86_core_base_cpu_alu_multiply(
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 & mask,
        (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 & mask, bit, LIB_TRUE);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = product.value & mask;
    x86_core_soft_cpu_product_flags(context, product.overflow);
}

static void x86_core_soft_cpu_a_imul3(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 a, lib_u64 b, lib_u8 bit)
{
    const lib_bool narrow = bit == 12u || bit == 20u;
    if (narrow) bit = bit == 12u ? 16u : 32u;
    if (bit != 16u && bit != 32u) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = bit == 16u ? (lib_i16)a : (lib_i32)a;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = narrow ? (lib_i8)b : bit == 16u ? (lib_i16)b : (lib_i32)b;
    x86_core_soft_cpu_short_product(context, bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_BASE_CPU_ALU_SZP | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_imul2(x86_core_base_machine_cpu_execution_context *context,
    lib_u64 a, lib_u64 b, lib_u8 bit)
{
    if (bit != 16u && bit != 32u) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = (lib_u32)a & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = (lib_u32)b & x86_core_base_cpu_alu_mask(bit);
    x86_core_soft_cpu_short_product(context, bit);
}

static lib_u8 x86_core_soft_cpu_a_shift_rotate_count(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 csrc)
{
    return (x86_core_soft_cpu_profile_has_8086_semantics(context->cpu_profile) ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) ? csrc :
        (lib_u8)(csrc & 0x1fu);
}
static void x86_core_soft_cpu_shift_commit(x86_core_base_machine_cpu_execution_context *context,
    x86_core_base_cpu_alu_result out, lib_u8 count, lib_u32 mask)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = out.value;
    if (count == 1u) mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    else X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    x86_core_soft_cpu_alu_flags(context, mask, out.flags & mask);
}

static void x86_core_soft_cpu_a_rotate(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest,
    lib_u8 csrc, lib_u8 bit, lib_bool right, lib_bool extended)
{
    if (bit != 8u && bit != 16u && bit != 32u) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit);
        return;
    }
    const lib_u8 count = extended && bit == 32u ? (lib_u8)(csrc & 31u) :
        x86_core_soft_cpu_a_shift_rotate_count(context, csrc);
    const lib_u32 value = (lib_u32)cdest & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = value;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = count;
    if (!count) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = value;
        return;
    }
    x86_core_soft_cpu_shift_commit(context, x86_core_base_cpu_alu_rotate(value, bit, count, right, extended,
        X86_CORE_SOFT_CPU_GET_EFLAGS_CF), count, X86_CORE_BASE_CPU_ALU_CF);
}

static void x86_core_soft_cpu_a_rol(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_rotate(context, cdest, csrc, bit, LIB_FALSE, LIB_FALSE);
}

static void x86_core_soft_cpu_a_ror(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_rotate(context, cdest, csrc, bit, LIB_TRUE, LIB_FALSE);
}

static void x86_core_soft_cpu_a_rcl(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_rotate(context, cdest, csrc, bit, LIB_FALSE, LIB_TRUE);
}

static void x86_core_soft_cpu_a_rcr(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_rotate(context, cdest, csrc, bit, LIB_TRUE, LIB_TRUE);
}

static void x86_core_soft_cpu_a_shift(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest,
    lib_u8 csrc, lib_u8 bit, x86_core_base_cpu_alu_direction kind)
{
    const lib_u8 count = x86_core_soft_cpu_a_shift_rotate_count(context, csrc);

    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = count;
    if (kind != X86_CORE_BASE_CPU_ALU_ARITHMETIC && count >= bit &&
        context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
    if (bit != 8u && bit != 16u && bit != 32u) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit);
        return;
    }
    const lib_u32 value = (lib_u32)cdest & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = value;
    if (!count) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = value;
        return;
    }
    x86_core_soft_cpu_shift_commit(context, x86_core_base_cpu_alu_shift(value, bit, count, kind),
        count, X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_SZP);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_shl(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_shift(context, cdest, csrc, bit, X86_CORE_BASE_CPU_ALU_LEFT);
}

static void x86_core_soft_cpu_a_shr(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_shift(context, cdest, csrc, bit, X86_CORE_BASE_CPU_ALU_RIGHT);
}

static void x86_core_soft_cpu_a_sar(x86_core_base_machine_cpu_execution_context *context, lib_u64 cdest, lib_u8 csrc, lib_u8 bit)
{
    x86_core_soft_cpu_a_shift(context, cdest, csrc, bit, X86_CORE_BASE_CPU_ALU_ARITHMETIC);
}

static void x86_core_soft_cpu_p_ins(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u32 cedi, data = 0;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cedi = X86_CORE_SOFT_CPU_STATE.data.di;
        break;
    case 4:
        cedi = X86_CORE_SOFT_CPU_STATE.data.edi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    switch (byte)
    {
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.es, cedi, 1, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 0, 1));
        break;
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.es, cedi, 2, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 0, 1));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.es, cedi, 4, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 0, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_p_outs(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u32 cesi, data = 0;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cesi = X86_CORE_SOFT_CPU_STATE.data.si;
        break;
    case 4:
        cesi = X86_CORE_SOFT_CPU_STATE.data.esi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    switch (byte)
    {
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 1, 0));
        break;
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 1, 0));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 1, 0));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
/* Validate both operands of one string iteration before reading either.
 * 486 ordering is segment, alignment, then paging across both operands. */
static void x86_core_soft_cpu_m_test_string(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 source, lib_u32 destination, lib_u8 byte, lib_bool write)
{
    lib_u32 source_linear, destination_linear;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(source_linear = x86_core_soft_cpu_kma_linear_logical(context,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, source, byte, LIB_FALSE, 0u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(destination_linear = x86_core_soft_cpu_kma_linear_logical(context,
            &X86_CORE_SOFT_CPU_STATE.data.es, destination, byte, write, 0u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
            source_linear, byte, X86_CORE_SOFT_CPU_GET_CPL, 0u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
            destination_linear, byte, X86_CORE_SOFT_CPU_GET_CPL, 0u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_linear(context,
            source_linear, byte, LIB_FALSE, X86_CORE_SOFT_CPU_GET_CPL));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_linear(context,
            destination_linear, byte, write, X86_CORE_SOFT_CPU_GET_CPL));
    }
}
static void x86_core_soft_cpu_m_movs(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u32 data = 0;
    lib_u32 cesi, cedi;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cesi = X86_CORE_SOFT_CPU_STATE.data.si;
        cedi = X86_CORE_SOFT_CPU_STATE.data.di;
        break;
    case 4:
        cesi = X86_CORE_SOFT_CPU_STATE.data.esi;
        cedi = X86_CORE_SOFT_CPU_STATE.data.edi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_string(context, cesi, cedi, byte, LIB_TRUE));
    switch (byte)
    {
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 1, 1));
        break;
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 1, 1));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 1, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_m_stos(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u32 cedi;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cedi = X86_CORE_SOFT_CPU_STATE.data.di;
        break;
    case 4:
        cedi = X86_CORE_SOFT_CPU_STATE.data.edi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    switch (byte)
    {
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 0, 1));
        break;
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 0, 1));
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 0, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_m_lods(x86_core_base_machine_cpu_execution_context *context, lib_u8 byte)
{
    lib_u32 cesi = 0x00000000;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cesi = X86_CORE_SOFT_CPU_STATE.data.si;
        break;
    case 4:
        cesi = X86_CORE_SOFT_CPU_STATE.data.esi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    switch (byte)
    {
    case 1:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 8;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 1, 0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.al;
        break;
    case 2:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 16;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 1, 0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.ax;
        break;
    case 4:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 32;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 1, 0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.eax;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(byte));
        break;
    }
}
static void x86_core_soft_cpu_a_cmps(x86_core_base_machine_cpu_execution_context *context, lib_u8 bit)
{
    lib_u32 comparison = 0u;
    lib_u32 cesi, cedi;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = 0;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = 0;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cesi = X86_CORE_SOFT_CPU_STATE.data.si;
        cedi = X86_CORE_SOFT_CPU_STATE.data.di;
        break;
    case 4:
        cesi = X86_CORE_SOFT_CPU_STATE.data.esi;
        cedi = X86_CORE_SOFT_CPU_STATE.data.edi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_string(context, cesi, cedi, bit / 8u, LIB_FALSE));
    switch (bit)
    {
    case 8:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 8;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP8;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 1));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 1, 1));
        break;
    case 16:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 16;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP16;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1), 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 2));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 1, 1));
        break;
    case 32:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 32;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP32;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, cesi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1), 4));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 4));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 1, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_flags(context, X86_CORE_BASE_CPU_ALU_ALL, comparison));
}
static void x86_core_soft_cpu_a_scas(x86_core_base_machine_cpu_execution_context *context, lib_u8 bit)
{
    lib_u32 comparison = 0u;
    lib_u32 cedi;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = 0;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = 0;
    switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
    {
    case 2:
        cedi = X86_CORE_SOFT_CPU_STATE.data.di;
        break;
    case 4:
        cedi = X86_CORE_SOFT_CPU_STATE.data.edi;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    switch (bit)
    {
    case 8:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 8;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP8;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = X86_CORE_SOFT_CPU_STATE.data.al);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 1));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 1, 0, 1));
        break;
    case 16:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 16;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP16;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = X86_CORE_SOFT_CPU_STATE.data.ax);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 2));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 2, 0, 1));
        break;
    case 32:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 32;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.type = X86_CORE_SOFT_CPU_CMP32;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = X86_CORE_SOFT_CPU_STATE.data.eax);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, cedi, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2), 4));
        comparison = x86_core_soft_cpu_compare_operands(context);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kas_move_index(context, 4, 0, 1));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
        break;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_flags(context, X86_CORE_BASE_CPU_ALU_ALL, comparison));
}
#define X86_CORE_SOFT_CPU_ADV X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_skip(context, 1))

static lib_bool x86_core_soft_cpu_kdf_is_comparison_string(lib_u8 opcode)
{
    return (opcode & 0xfeu) == 0xa6u || (opcode & 0xfeu) == 0xaeu;
}

static lib_bool x86_core_soft_cpu_e_compare_repeat_continues(x86_core_base_machine_cpu_execution_context *context)
{
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep) {
    case X86_CORE_SOFT_CPU_PREFIX_REP_REPZ: return x86_core_base_cpu_string_match(X86_CORE_SOFT_CPU_STATE.data.eflags, LIB_TRUE);
    case X86_CORE_SOFT_CPU_PREFIX_REP_REPZNZ: return x86_core_base_cpu_string_match(X86_CORE_SOFT_CPU_STATE.data.eflags, LIB_FALSE);
    case X86_CORE_SOFT_CPU_PREFIX_REP_REPC: return X86_CORE_SOFT_CPU_GET_EFLAGS_CF != 0u;
    case X86_CORE_SOFT_CPU_PREFIX_REP_REPNC: return X86_CORE_SOFT_CPU_GET_EFLAGS_CF == 0u;
    default:
        return LIB_TRUE;
    }
}

static lib_u8 x86_core_soft_cpu_kdf_modrm_form_valid(
    lib_u8 opcode, lib_u8 extended, lib_u8 modrm,
    lib_u8 cpu_80386_cr_mov_ignores_mod, x86_core_base_cpu_profile profile)
{
    lib_u8 reg = (modrm >> 3u) & 7u;

    if (extended) {
        if ((opcode == 0x24u || opcode == 0x26u) &&
            (reg < (profile == X86_CORE_BASE_CPU_PROFILE_80486SX ? 3u : 6u) ||
             (opcode == 0x24u && reg == 5u))) return LIB_FALSE;
        if (opcode == 0x01u && (reg == 5u ||
            (reg == 7u && profile != X86_CORE_BASE_CPU_PROFILE_80486SX))) return LIB_FALSE;
        if ((opcode >= 0x20u && opcode <= 0x24u) || opcode == 0x26u) {
            if ((opcode == 0x20u || opcode == 0x22u) &&
                cpu_80386_cr_mov_ignores_mod) return LIB_TRUE;
            return (modrm >> 6u) == 3u;
        }
        if ((opcode == 0x01u && (reg <= 3u || reg == 7u)) || opcode == 0xb2u ||
            opcode == 0xb4u || opcode == 0xb5u)
            return (modrm >> 6u) != 3u;
        return LIB_TRUE;
    }
    if (opcode == 0x62u || opcode == 0x8du || opcode == 0xc4u || opcode == 0xc5u)
        return (modrm >> 6u) != 3u;
    if (opcode == 0xffu && (reg == 3u || reg == 5u))
        return (modrm >> 6u) != 3u;
    if (opcode == 0x8fu || opcode == 0xc6u || opcode == 0xc7u)
        return reg == 0u;
    if (opcode == 0xfeu)
        return reg <= 1u;
    if (opcode == 0xffu)
        return reg <= 6u;
    return LIB_TRUE;
}
typedef enum x86_core_soft_cpu_nec_format {
    X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED,
    X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM,
    X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM_IMMEDIATE,
    X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT,
    X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTERS,
    X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE,
    X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR
} x86_core_soft_cpu_nec_format;

static x86_core_soft_cpu_nec_format x86_core_soft_cpu_nec_instruction_format(lib_u8 opcode)
{
    if ((opcode >= 0x10u && opcode <= 0x17u) || opcode == 0x28u || opcode == 0x2au)
        return X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM;
    if (opcode >= 0x18u && opcode <= 0x1fu)
        return X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM_IMMEDIATE;
    if (opcode == 0x20u || opcode == 0x22u || opcode == 0x26u)
        return X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT;
    if (opcode == 0x31u || opcode == 0x33u)
        return X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTERS;
    if (opcode == 0x39u || opcode == 0x3bu)
        return X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE;
    if (opcode == 0xffu) return X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR;
    return X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED;
}

static lib_u8 x86_core_soft_cpu_instruction_lexeme_scan_with_options(
    const lib_u8 *bytes, lib_u8 available_bytes,
    x86_core_base_cpu_profile profile, lib_u8 code_32,
    lib_u8 cpu_80386_cr_mov_ignores_mod,
    x86_core_soft_cpu_instruction_lexeme *out_lexeme)
{
    if (out_lexeme == LIB_NULL) return LIB_FALSE;
    *out_lexeme = (x86_core_soft_cpu_instruction_lexeme){0};
    if (!bytes || !x86_core_soft_cpu_profile_allows_minimum(profile, X86_CORE_BASE_CPU_PROFILE_8086) ||
        (profile == X86_CORE_BASE_CPU_PROFILE_V30 && code_32)) return LIB_FALSE;
    x86_core_base_cpu_decode_instruction d;
    const lib_bool modern = x86_core_soft_cpu_profile_has_32bit_architecture(profile);
    const lib_bool v30 = profile == X86_CORE_BASE_CPU_PROFILE_V30;
    if (!x86_core_base_cpu_decode_head(&d, bytes, available_bytes, code_32, modern, v30,
            !x86_core_soft_cpu_profile_has_8086_semantics(profile))) return LIB_FALSE;
    const lib_u8 opcode = d.opcode;
    const lib_bool nec = d.extended && v30;
    const lib_bool escape = !d.extended && x86_core_soft_cpu_kdf_is_nec_escape(profile, opcode);
    if (!modern && !d.extended && (opcode & 0xfcu) == 0x64u && !escape) return LIB_FALSE;
    if (d.extended && !nec && profile != X86_CORE_BASE_CPU_PROFILE_80286 &&
        !x86_core_soft_cpu_profile_has_386_semantics(profile) && profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
        return LIB_FALSE;
    if ((d.repeat & 0xfeu) == 0x64u && (d.extended || !x86_core_soft_cpu_kdf_is_comparison_string(opcode)))
        return LIB_FALSE;
    const x86_core_soft_cpu_nec_format format = nec ? x86_core_soft_cpu_nec_instruction_format(opcode) :
        X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED;
    const lib_bool mod = escape || (format != X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED &&
        format != X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT && format != X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR);
    const lib_bool literal = format == X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM_IMMEDIATE ||
        format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE || format == X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR;
    const lib_bool register_only = d.extended && cpu_80386_cr_mov_ignores_mod &&
        (opcode == 0x20u || opcode == 0x22u);
    if (!x86_core_base_cpu_decode_body(&d, bytes, available_bytes, register_only, nec || escape, mod, literal))
        return LIB_FALSE;
    const lib_u8 modrm = d.operand.modrm;
    if (!nec && !x86_core_soft_cpu_kdf_modrm_form_valid(opcode, d.extended, modrm,
            cpu_80386_cr_mov_ignores_mod, profile)) return LIB_FALSE;
    const x86_core_soft_cpu_instruction_space space = nec ? X86_CORE_SOFT_CPU_INSTRUCTION_NEC_0F :
        d.extended ? X86_CORE_SOFT_CPU_INSTRUCTION_0F : X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY;
    const x86_core_soft_cpu_instruction_metadata metadata =
        x86_core_soft_cpu_instruction_metadata_get(space, opcode, modrm);
    if (d.extended && opcode >= 0xc8u && opcode <= 0xcfu && d.wide != 4u) return LIB_FALSE;
    if ((!escape && !x86_core_soft_cpu_kdf_profile_allows_instruction(profile, space, opcode, metadata)) || d.locked)
        return LIB_FALSE;
    if (!d.extended && (opcode == 0xd4u || opcode == 0xd5u) &&
        !x86_core_soft_cpu_kdf_conversion_literal_valid(profile, bytes[d.immediate_at])) return LIB_FALSE;
    out_lexeme->byte_count = d.length;
    out_lexeme->component_count = d.components;
    out_lexeme->available = LIB_TRUE;
    return LIB_TRUE;
}

x86_core_soft_cpu_instruction_metadata x86_core_soft_cpu_instruction_metadata_get(
    x86_core_soft_cpu_instruction_space space, lib_u8 opcode, lib_u8 modrm)
{
    x86_core_soft_cpu_instruction_metadata metadata = {
        X86_CORE_BASE_CPU_PROFILE_8086, X86_CORE_BASE_FPU_PROFILE_NONE, 1};

    switch (space)
    {
    case X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY:
        if (opcode >= 0xd8u && opcode <= 0xdfu)
        {
            metadata.minimum_fpu = X86_CORE_BASE_FPU_PROFILE_8087;
        }
        else if ((opcode >= 0x60u && opcode <= 0x62u) || opcode == 0x68u ||
                 opcode == 0x69u || opcode == 0x6au || opcode == 0x6bu ||
                 (opcode >= 0x6cu && opcode <= 0x6fu) ||
                 opcode == 0xc8u || opcode == 0xc9u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80186;
        }
        else if (opcode == 0x63u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80286;
        }
        else if (opcode >= 0x64u && opcode <= 0x67u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80386;
        }
        else if (opcode == 0xd6u || opcode == 0xf1u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
        }
        else if (opcode == 0x8cu)
        {
            if (((modrm >> 3u) & 7u) >= 6u) metadata.valid = 0;
            else if (((modrm >> 3u) & 7u) >= 4u)
                metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80386;
        }
        else if (opcode == 0x8eu)
        {
            if (((modrm >> 3u) & 7u) == 1u ||
                ((modrm >> 3u) & 7u) >= 6u) metadata.valid = 0;
            else if (((modrm >> 3u) & 7u) >= 4u)
                metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80386;
        }
        else if (opcode == 0xc0u || opcode == 0xc1u ||
                 (opcode >= 0xd0u && opcode <= 0xd3u))
        {
            if (opcode == 0xc0u || opcode == 0xc1u)
                metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80186;
            if (((modrm >> 3u) & 7u) == 6u)
                metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
        }
        else if ((opcode == 0xf6u || opcode == 0xf7u) &&
                 ((modrm >> 3u) & 7u) == 1u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
        }
        break;
    case X86_CORE_SOFT_CPU_INSTRUCTION_0F:
        metadata.valid = 0;
        if (opcode == 0x00u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80286;
            metadata.valid = ((modrm >> 3u) & 7u) <= 5u;
        }
        else if (opcode == 0x01u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80286;
            metadata.valid = ((modrm >> 3u) & 7u) <= 6u;
            if (((modrm >> 3u) & 7u) == 7u) {
                metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
                metadata.valid = (modrm >> 6u) != 3u;
            }
        }
        else if (opcode == 0x02u || opcode == 0x03u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80286;
            metadata.valid = 1;
        }
        else if (opcode == 0x06u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80286;
            metadata.valid = 1;
        }
        else if (opcode == 0x07u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
            metadata.valid = LIB_TRUE;
        }
        else if (opcode >= 0x10u && opcode <= 0x13u)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
            metadata.valid = LIB_TRUE;
        }
        else if (opcode == 0x20u || opcode == 0x22u)
        {
            const lib_u8 reg = (modrm >> 3u) & 7u;

            metadata.minimum_cpu = reg == 4u ? X86_CORE_BASE_CPU_PROFILE_80486SX :
                X86_CORE_BASE_CPU_PROFILE_80386;
            metadata.valid = reg != 1u && reg <= 4u;
        }
        else if ((opcode == 0x21u || opcode == 0x23u) &&
                 (((modrm >> 3u) & 7u) == 4u || ((modrm >> 3u) & 7u) == 5u))
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
            metadata.valid = LIB_TRUE;
        }
        else if (opcode == 0x21u || opcode == 0x23u || opcode == 0x24u || opcode == 0x26u ||
                 (opcode >= 0x80u && opcode <= 0x8fu) ||
                 (opcode >= 0x90u && opcode <= 0x9fu) ||
                 opcode == 0xa0u || opcode == 0xa1u || opcode == 0xa3u ||
                 opcode == 0xa4u || opcode == 0xa5u || opcode == 0xa8u ||
                 opcode == 0xa9u || opcode == 0xabu || opcode == 0xacu ||
                 opcode == 0xadu || opcode == 0xafu ||
                 (opcode >= 0xb2u && opcode <= 0xb7u) ||
                 (opcode >= 0xbbu && opcode <= 0xbfu))
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80386;
            metadata.valid = 1;
        }
        else if (opcode == 0xbau)
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80386;
            metadata.valid = ((modrm >> 3u) & 7u) >= 4u;
        }
        else if (opcode == 0x08u || opcode == 0x09u ||
                 opcode == 0xa2u || opcode == 0xaau || opcode == 0xb0u || opcode == 0xb1u ||
                 opcode == 0xc0u || opcode == 0xc1u ||
                 (opcode >= 0xc8u && opcode <= 0xcfu))
        {
            metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_80486SX;
            metadata.valid = LIB_TRUE;
        }
        break;
    case X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE:
        metadata.minimum_fpu = X86_CORE_BASE_FPU_PROFILE_8087;
        metadata.valid = opcode >= 0xd8u && opcode <= 0xdfu;
        break;
    case X86_CORE_SOFT_CPU_INSTRUCTION_NEC_0F: {
        const x86_core_soft_cpu_nec_format format = x86_core_soft_cpu_nec_instruction_format(opcode);
        metadata.minimum_cpu = X86_CORE_BASE_CPU_PROFILE_V30;
        if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTERS)
            metadata.valid = (modrm & 0xc0u) == 0xc0u;
        else if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE)
            metadata.valid = (modrm & 0xf8u) == 0xc0u;
        else
            metadata.valid = format != X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED &&
                (format == X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT ||
                 format == X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR || (modrm & 0x38u) == 0u);
        break;
    }
    default:
        metadata.valid = LIB_FALSE;
        break;
    }
    return metadata;
}

static lib_i32 x86_core_soft_cpu_profile_allows_form(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_instruction_space space, lib_u8 opcode, lib_u8 modrm)
{
    x86_core_soft_cpu_instruction_metadata metadata;

    if (context == LIB_NULL)
        return 0;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        space == X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY &&
        (x86_core_soft_cpu_instruction_is_prefix(opcode, context->cpu_profile) ||
         x86_core_soft_cpu_kdf_is_nec_escape(context->cpu_profile, opcode))) return LIB_TRUE;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        space != X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY &&
        space != X86_CORE_SOFT_CPU_INSTRUCTION_NEC_0F) return 0;
    metadata = x86_core_soft_cpu_instruction_metadata_get(space, opcode, modrm);
    return x86_core_soft_cpu_kdf_profile_allows_instruction(context->cpu_profile, space, opcode, metadata);
}

lib_u8 x86_core_soft_cpu_instruction_lexeme_scan(
    const lib_u8 *bytes, lib_u8 available_bytes,
    x86_core_base_cpu_profile profile, lib_u8 code_32,
    x86_core_soft_cpu_instruction_lexeme *out_lexeme)
{
    return x86_core_soft_cpu_instruction_lexeme_scan_with_options(bytes,
        available_bytes, profile, code_32, LIB_FALSE, out_lexeme);
}
static void x86_core_soft_cpu_undefined_opcode(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_STATE = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
}
static lib_bool x86_core_soft_cpu_allows_fpu(x86_core_base_cpu_profile cpu,
    x86_core_base_fpu_profile fpu)
{
    if (fpu == X86_CORE_BASE_FPU_PROFILE_NONE) return LIB_TRUE;
    if (fpu == X86_CORE_BASE_FPU_PROFILE_8087) {
        return x86_core_soft_cpu_profile_has_8086_semantics(cpu) ||
            cpu == X86_CORE_BASE_CPU_PROFILE_80186;
    }
    if (fpu == X86_CORE_BASE_FPU_PROFILE_80287) {
        return cpu == X86_CORE_BASE_CPU_PROFILE_80286 ||
            x86_core_soft_cpu_profile_has_386_semantics(cpu);
    }
    return fpu == X86_CORE_BASE_FPU_PROFILE_80387 &&
        x86_core_soft_cpu_profile_has_386_semantics(cpu);
}

static lib_bool x86_core_soft_cpu_wait_test_asserted(
    const x86_core_base_machine_cpu_execution_context *context)
{
    return context->bus->wait_test_asserted != LIB_NULL &&
        context->bus->wait_test_asserted(context->bus_context);
}

static void x86_core_soft_cpu_begin_wait(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_wait_state state)
{
    if (state == X86_CORE_SOFT_CPU_WAIT_STATE_ESC_RESTART) {
        X86_CORE_SOFT_CPU_STATE = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu;
        context->instruction_wait_stall = LIB_TRUE;
    }
    context->wait_state = state;
    /* The initial CPU-side WAIT row has not yet been published.  The next
     * re-sample is five clocks after that row, yielding the 3/6 + 5n source
     * formulas for 8086/8088 and 80186.  ESC restart has no retired WAIT row,
     * so it starts at the bounded five-clock L2 control cadence instead.
     * NEC nominal already includes its first sample. Its five-clock countdown
     * starts after initial retirement, not during Core's completion interval.
     * Later Intel profiles retain the existing cadence. */
    context->wait_poll_remaining_ticks = state == X86_CORE_SOFT_CPU_WAIT_STATE_ESC_RESTART ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ?
        5u : (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80186 ? 6u :
            x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) ? 7u : 3u) + 5u;
    X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_TRUE;
}

static void x86_core_soft_cpu_fpu_escape(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_fpu_escape_action action;
    x86_core_soft_cpu_instruction_metadata metadata;
    x86_core_soft_fpu_operation_metadata fpu_metadata;
    lib_u8 escape_opcode = 0u;
    lib_u8 modrm = 0u;
    lib_u32 fpu_m32;

    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
                                       X86_CORE_SOFT_CPU_REFERENCE_OF(escape_opcode), 1));
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
                                       X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
    if (x86_core_soft_cpu_kdf_is_nec_escape(context->cpu_profile, escape_opcode)) {
        /* FPO1/FPO2 leave arithmetic to an external chip; the CPU still
         * drives a word read for a memory form and ignores its value. */
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        return;
    }
    metadata = x86_core_soft_cpu_instruction_metadata_get(
        X86_CORE_SOFT_CPU_INSTRUCTION_FPU_ESCAPE, escape_opcode, modrm);
    if (!metadata.valid)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80186 &&
        context->bus->escape_trap_enabled != LIB_NULL &&
        context->bus->escape_trap_enabled(context->bus_context))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NM(0));
    }
    if (X86_CORE_SOFT_CPU_GET_CR0_EM || X86_CORE_SOFT_CPU_GET_CR0_TS)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NM(0));
    }
    else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
    {
        /* Absent-FPU L2: EM-clear detection is not an unconditional #NM.
         * Signed widths describe reads (+) and Intel-like all-ones stores
         * (-); zero leaves reserved encodings without invented effects. */
        static const lib_i8 memory_bytes[8][8] = {
            { 4, 4, 4, 4, 4, 4, 4, 4 },
            { 4, 0, -4, -4, 14, 2, -14, -2 },
            { 4, 4, 4, 4, 4, 4, 4, 4 },
            { 4, 0, -4, -4, 0, 10, 0, -10 },
            { 8, 8, 8, 8, 8, 8, 8, 8 },
            { 8, 0, -8, -8, 94, 0, -94, -2 },
            { 2, 2, 2, 2, 2, 2, 2, 2 },
            { 2, 0, -2, -2, 10, 8, -10, -8 }
        };
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
        {
            const lib_i8 transfer = memory_bytes[escape_opcode - 0xd8u]
                [(modrm >> 3u) & 7u];
            const lib_bool write = transfer < 0;
            lib_u8 bytes = (lib_u8)(write ? -transfer : transfer);
            lib_u8 alignment;
            lib_u16 value = 0xffffu;
            if (bytes == 0u) {
                return;
            }
            if (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 4u) {
                if (bytes == 14u) bytes = 28u;
                else if (bytes == 94u) bytes = 108u;
            }
            alignment = bytes == 28u || bytes == 108u ? 4u :
                bytes == 10u || bytes == 14u || bytes == 94u ? 2u : bytes;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context,
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg,
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset, bytes, write));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_check_alignment(context,
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base +
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
                alignment, X86_CORE_SOFT_CPU_GET_CPL, 0u));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_test_linear(context,
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base +
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset,
                bytes, write, X86_CORE_SOFT_CPU_GET_CPL));
            if (write) {
                for (lib_u8 offset = 0u; offset < bytes; offset += 2u)
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context,
                        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg,
                        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset + offset,
                        X86_CORE_SOFT_CPU_REFERENCE_OF(value), 2u));
            }
        }
        else if (escape_opcode == 0xdfu && modrm == 0xe0u)
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = 0xffffu;
    }
    else
    {
        action = x86_core_soft_cpu_allows_fpu(context->cpu_profile,
            x86_core_soft_fpu_get_profile(context->fpu)) ?
            x86_core_soft_fpu_escape_dispatch(context->fpu, escape_opcode, modrm) :
            X86_CORE_SOFT_FPU_ESCAPE_UNSUPPORTED;
        if (action == X86_CORE_SOFT_FPU_ESCAPE_UNSUPPORTED)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_FPU_UNSUPPORTED(0));
        }
        else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 &&
            action != X86_CORE_SOFT_FPU_ESCAPE_CONSUME_NONE &&
            x86_core_soft_cpu_wait_test_asserted(context))
        {
            /* 80286 waits for the 80287 BUSY/TEST connection before starting
             * an ESC command.  Restore the ESC so interrupt return retries
             * it, and let the existing Core deadline advance the FPU. */
            x86_core_soft_cpu_begin_wait(context, X86_CORE_SOFT_CPU_WAIT_STATE_ESC_RESTART);
            return;
        }
        else if (action != X86_CORE_SOFT_FPU_ESCAPE_CONSUME_NONE &&
            !context->preview_mode)
        {
            context->bus->extension_command(context->bus_context,
                escape_opcode, modrm);
        }
        if (action == X86_CORE_SOFT_FPU_ESCAPE_EXECUTE_8087)
        {
            fpu_metadata = x86_core_soft_fpu_operation_metadata_get(escape_opcode, modrm);
            switch (fpu_metadata.operation)
            {
            case X86_CORE_SOFT_FPU_OPERATION_FNINIT:
                x86_core_soft_fpu_reset(context->fpu);
                break;
            case X86_CORE_SOFT_FPU_OPERATION_FLD_M32:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 4));
                (void)x86_core_soft_fpu_load_m32(context->fpu,
                    X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
                break;
            case X86_CORE_SOFT_FPU_OPERATION_FSTP_M32:
                if (x86_core_soft_fpu_store_m32(context->fpu, &fpu_m32) ==
                    X86_CORE_SOFT_FPU_EXECUTE_COMPLETED) {
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = fpu_m32;
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 4));
                }
                break;
            case X86_CORE_SOFT_FPU_OPERATION_FLDCW_M16:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
                x86_core_soft_fpu_load_control_word(context->fpu,
                    X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
                break;
            case X86_CORE_SOFT_FPU_OPERATION_FADD_ST0_STI:
            case X86_CORE_SOFT_FPU_OPERATION_FMUL_ST0_STI:
            case X86_CORE_SOFT_FPU_OPERATION_FSUB_ST0_STI:
            case X86_CORE_SOFT_FPU_OPERATION_FDIV_ST0_STI:
                (void)x86_core_soft_fpu_binary_st0_sti(context->fpu,
                    fpu_metadata.operation, (lib_u8)(modrm & 7u));
                break;
            default: break;
            }
            /* Arithmetic coverage is deliberately partial.  An operation
             * outside that semantic subset remains a valid coprocessor
             * command handoff; it is not a CPU #UD or model-only fault. */
        }
        if (action != X86_CORE_SOFT_FPU_ESCAPE_CONSUME_NONE) {
            x86_core_soft_fpu_begin_command(context->fpu, escape_opcode, modrm);
        }
    }
}
static void x86_core_soft_cpu_add_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_add_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_add_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_add_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_add_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_add_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_push_es(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.es.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_es(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_pop_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.es,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_or_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_or_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_or_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_or_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_or_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_or_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_push_cs(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_cs(x86_core_base_machine_cpu_execution_context *context)
{
    /* note: not sure if operand size is 32,
        push/pop selector only or with higher 16 bit */
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_cs(context, X86_CORE_SOFT_CPU_MASK_U16(xs_sel)));
}
static void x86_core_soft_cpu_nec_bit_nibble(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 opcode, x86_core_soft_cpu_nec_format format)
{
    lib_u8 count;
    lib_u8 byte;
    lib_u8 operation;
    lib_u8 al;
    lib_u16 mask;
    byte = opcode < 0x20u ? (lib_u8)(1u + (opcode & 1u)) : 1u;
    operation = (opcode >> 1u) & 3u;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, byte));
    count = X86_CORE_SOFT_CPU_STATE.data.cl;
    if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_MODRM_IMMEDIATE)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        count = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
    if (opcode < 0x20u && operation == 0u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, byte));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, byte, LIB_FALSE));
    if (opcode < 0x20u)
    {
        mask = (lib_u16)(1u << (count & (byte * 8u - 1u)));
        switch (operation)
        {
        case 0:
            X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF,
                (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm & mask) == 0u);
            X86_CORE_SOFT_CPU_STATE.data.eflags &= ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF);
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
            break;
        case 1:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm &= ~(lib_u64)mask;
            break;
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm |= mask;
            break;
        case 3:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm ^= mask;
            break;
        }
        if (operation != 0u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, byte));
    }
    else
    {
        al = X86_CORE_SOFT_CPU_STATE.data.al;
        count = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = opcode == 0x28u ?
            X86_CORE_SOFT_CPU_MASK_U8((count << 4u) | (al & 0x0fu)) :
            (lib_u8)(((al & 0x0fu) << 4u) | (count >> 4u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        /* The upper AL nibble is unspecified; retain its post-write value. */
        X86_CORE_SOFT_CPU_STATE.data.al = (X86_CORE_SOFT_CPU_STATE.data.al & 0xf0u) |
            (opcode == 0x28u ? count >> 4u : count & 0x0fu);
    }
}
static void x86_core_soft_cpu_nec_packed_bcd(x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode)
{
    const lib_u16 bytes = ((lib_u16)X86_CORE_SOFT_CPU_STATE.data.cl + 1u) / 2u;
    lib_bool carry = LIB_FALSE;
    lib_bool zero = LIB_TRUE;
    if (X86_CORE_SOFT_CPU_STATE.data.cl == 0u || X86_CORE_SOFT_CPU_STATE.data.cl == 255u)
    {
        /* These lengths are outside the documented 1--254 digit contract. */
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    for (lib_u16 index = 0u; index < bytes; ++index)
    {
        const lib_u16 source_offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.si + index);
        const lib_u16 destination_offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.di + index);
        lib_u8 source = 0u;
        lib_u8 destination = 0u;
        lib_u8 result;
        lib_i32 value;
        lib_i32 source_value;
        if (opcode != 0x26u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, &X86_CORE_SOFT_CPU_STATE.data.es,
                destination_offset, 1, LIB_TRUE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds,
            source_offset, X86_CORE_SOFT_CPU_REFERENCE_OF(source), 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_es(context, destination_offset,
            X86_CORE_SOFT_CPU_REFERENCE_OF(destination), 1));
        /* Odd digit counts still operate on both nibbles of the final byte. */
        if ((source & 0x0fu) > 9u || (source >> 4u) > 9u ||
            (destination & 0x0fu) > 9u || (destination >> 4u) > 9u)
        {
            /* Do not invent NEC results for non-decimal operand digits. */
            x86_core_soft_cpu_undefined_opcode(context);
            return;
        }
        source_value = (lib_i32)(source >> 4u) * 10 + (lib_i32)(source & 0x0fu);
        value = (lib_i32)(destination >> 4u) * 10 + (lib_i32)(destination & 0x0fu);
        if (opcode == 0x20u)
        {
            value += source_value + (carry ? 1 : 0);
            carry = value > 99;
            if (carry) value -= 100;
        }
        else
        {
            value -= source_value + (carry ? 1 : 0);
            carry = value < 0;
            if (carry) value += 100;
        }
        result = (lib_u8)(((lib_u32)(value / 10) << 4u) | (lib_u32)(value % 10));
        zero = zero && result == 0u;
        if (opcode != 0x26u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_es(context, destination_offset,
                X86_CORE_SOFT_CPU_REFERENCE_OF(result), 1));
    }
    X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF, carry);
    X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF, zero);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF;
}
static void x86_core_soft_cpu_nec_bit_field(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 opcode, x86_core_soft_cpu_nec_format format)
{
    const lib_bool insert = (opcode & 2u) == 0u;
    const lib_u16 accumulator = X86_CORE_SOFT_CPU_STATE.data.ax;
    const lib_u16 index = insert ? X86_CORE_SOFT_CPU_STATE.data.di : X86_CORE_SOFT_CPU_STATE.data.si;
    x86_core_soft_cpu_data_sreg *segment = insert ? &X86_CORE_SOFT_CPU_STATE.data.es : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds;
    lib_u8 offset;
    lib_u8 length;
    lib_u16 result = 0u;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    offset = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
    length = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        length = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
    if (offset > 15u || length > 15u)
    {
        /* The manual requires zero upper nibbles for correct operation. */
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    ++length;
    for (lib_u8 consumed = 0u; consumed < length; )
    {
        const lib_u8 start = consumed == 0u ? offset : 0u;
        const lib_u8 remaining = length - consumed;
        const lib_u8 count = remaining < 16u - start ? (lib_u32)remaining : 16u - start;
        const lib_u16 address = X86_CORE_SOFT_CPU_MASK_U16(index + (consumed == 0u ? 0u : 2u));
        const lib_u16 mask = (lib_u16)((1u << count) - 1u);
        lib_u16 word = 0u;
        if (insert)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_access(context, segment, address, 2, LIB_TRUE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, segment, address,
            X86_CORE_SOFT_CPU_REFERENCE_OF(word), 2));
        if (insert)
        {
            word = (lib_u16)((word & ~(mask << start)) |
                (((accumulator >> consumed) & mask) << start));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, segment, address,
                X86_CORE_SOFT_CPU_REFERENCE_OF(word), 2));
        }
        else
            result |= (lib_u16)(((word >> start) & mask) << consumed);
        consumed += count;
    }
    if (insert)
        X86_CORE_SOFT_CPU_STATE.data.di = X86_CORE_SOFT_CPU_MASK_U16(index + (offset + length >= 16u ? 2u : 0u));
    else
    {
        X86_CORE_SOFT_CPU_STATE.data.ax = result;
        X86_CORE_SOFT_CPU_STATE.data.si = X86_CORE_SOFT_CPU_MASK_U16(index + (offset + length >= 16u ? 2u : 0u));
    }
    /* Transfer precedes the next-field update; AX/AL/AH overlap is not a silicon oracle. */
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = (offset + length) & 15u;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF |
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
}
static void x86_core_soft_cpu_ins_nec_0f(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 opcode;
    lib_u8 modrm = 0u;
    x86_core_soft_cpu_nec_format format;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
        X86_CORE_SOFT_CPU_REFERENCE_OF(opcode), 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_suffix = opcode;
    format = x86_core_soft_cpu_nec_instruction_format(opcode);
    if (format != X86_CORE_SOFT_CPU_NEC_FORMAT_UNSUPPORTED && format != X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT &&
        format != X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip + 1u,
            X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
    if (!x86_core_soft_cpu_profile_allows_form(context,
        X86_CORE_SOFT_CPU_INSTRUCTION_NEC_0F, opcode, modrm))
    {
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    X86_CORE_SOFT_CPU_ADV;
    if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_VECTOR) {
        lib_u8 vector;
        if (context->nec_md_write_enabled) {
            /* NEC explicitly prohibits nesting another emulation invocation. */
            x86_core_soft_cpu_undefined_opcode(context);
            return;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
            X86_CORE_SOFT_CPU_REFERENCE_OF(vector), 1u));
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_real(context, vector, 2u, LIB_FALSE));
        X86_CORE_SOFT_CPU_STATE.data.eflags &= ~X86_CORE_SOFT_CPU_NEC_PSW_MD;
        context->nec_md_write_enabled = LIB_TRUE;
    } else if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_IMPLICIT)
        x86_core_soft_cpu_nec_packed_bcd(context, opcode);
    else if (format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTERS ||
        format == X86_CORE_SOFT_CPU_NEC_FORMAT_REGISTER_IMMEDIATE)
        x86_core_soft_cpu_nec_bit_field(context, opcode, format);
    else
        x86_core_soft_cpu_nec_bit_nibble(context, opcode, format);
}
static void x86_core_soft_cpu_dispatch_0f(x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode);
static void x86_core_soft_cpu_ins_0f(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 opcode = 0x00;
    lib_u8 modrm = 0x00;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
        x86_core_soft_cpu_ins_nec_0f(context);
    else if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(opcode), 1));
        if (opcode == 0x00u || opcode == 0x01u || opcode == 0xbau)
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context,
                                               X86_CORE_SOFT_CPU_STATE.data.eip + 1u, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        }
        if (!x86_core_soft_cpu_profile_allows_form(context,
                                                  X86_CORE_SOFT_CPU_INSTRUCTION_0F, opcode, modrm))
        {
            x86_core_soft_cpu_undefined_opcode(context);
            return;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_dispatch_0f(context, opcode));
    }
    else if (x86_core_soft_cpu_profile_has_8086_semantics(context->cpu_profile))
        x86_core_soft_cpu_pop_cs(context);
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_adc_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_adc_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_adc_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_adc_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_adc_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_adc_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_push_ss(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.ss.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_ss(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_pop_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_sbb_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_sbb_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_sbb_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_sbb_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_sbb_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_sbb_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_push_ds(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.ds.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_ds(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_pop_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_and_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_and_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_and_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_and_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_and_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_and_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_prefix_es(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.es;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.es;
}
static void x86_core_soft_cpu_daa(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 oldAL = X86_CORE_SOFT_CPU_STATE.data.al;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_ADV;
    else
        X86_CORE_SOFT_CPU_ADV;
    if (((X86_CORE_SOFT_CPU_STATE.data.al & 0x0f) > 0x09) || X86_CORE_SOFT_CPU_GET_EFLAGS_AF)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) += 0x06;
        X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF,
                      X86_CORE_SOFT_CPU_GET_EFLAGS_CF || ((X86_CORE_SOFT_CPU_STATE.data.al < oldAL) || (X86_CORE_SOFT_CPU_STATE.data.al < 0x06)));
        X86_CORE_SOFT_CPU_SET_EFLAGS_AF;
    }
    else
        X86_CORE_SOFT_CPU_CLR_EFLAGS_AF;
    if (((X86_CORE_SOFT_CPU_STATE.data.al & 0xf0) > 0x90) || X86_CORE_SOFT_CPU_GET_EFLAGS_CF)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) += 0x60;
        X86_CORE_SOFT_CPU_SET_EFLAGS_CF;
    }
    else
        X86_CORE_SOFT_CPU_CLR_EFLAGS_CF;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 8;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = (lib_u32)X86_CORE_SOFT_CPU_STATE.data.al;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_szp(context));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    /* The AL destination still exists when neither decimal adjustment fires. */
    (void)x86_core_soft_cpu_kma_gpr_destination(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al));
}
static void x86_core_soft_cpu_sub_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_sub_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_sub_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_sub_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_sub_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_sub_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_prefix_cs(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.cs;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.cs;
}
static void x86_core_soft_cpu_das(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 oldAL = X86_CORE_SOFT_CPU_STATE.data.al;
    const lib_bool oldCF = X86_CORE_SOFT_CPU_GET_EFLAGS_CF;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
        X86_CORE_SOFT_CPU_ADV;
    else
        X86_CORE_SOFT_CPU_ADV;
    if (((X86_CORE_SOFT_CPU_STATE.data.al & 0x0f) > 0x09) || X86_CORE_SOFT_CPU_GET_EFLAGS_AF)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) -= 0x06;
        X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF,
                      X86_CORE_SOFT_CPU_GET_EFLAGS_CF || (oldAL < 0x06));
        X86_CORE_SOFT_CPU_SET_EFLAGS_AF;
    }
    else
        X86_CORE_SOFT_CPU_CLR_EFLAGS_AF;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
        (oldAL > 0x99u || oldCF) : (X86_CORE_SOFT_CPU_STATE.data.al > 0x9f) || X86_CORE_SOFT_CPU_GET_EFLAGS_CF)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) -= 0x60;
        X86_CORE_SOFT_CPU_SET_EFLAGS_CF;
    }
    else if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_CLR_EFLAGS_CF;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 8;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = (lib_u32)X86_CORE_SOFT_CPU_STATE.data.al;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_szp(context));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF;
    (void)x86_core_soft_cpu_kma_gpr_destination(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al));
}
static void x86_core_soft_cpu_xor_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_xor_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_xor_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 1));
}
static void x86_core_soft_cpu_xor_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), 2));
    }
}
static void x86_core_soft_cpu_xor_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
}
static void x86_core_soft_cpu_xor_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_prefix_ss(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.ss;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.ss;
}
static void x86_core_soft_cpu_aaa(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (((X86_CORE_SOFT_CPU_STATE.data.al & 0x0f) > 0x09) || X86_CORE_SOFT_CPU_GET_EFLAGS_AF)
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) += 0x0106u;
        else
        {
            X86_CORE_SOFT_CPU_WRITE_GPR8(al) += 0x06;
            X86_CORE_SOFT_CPU_WRITE_GPR8(ah) += 0x01;
        }
        X86_CORE_SOFT_CPU_SET_EFLAGS_AF;
        X86_CORE_SOFT_CPU_SET_EFLAGS_CF;
    }
    else
    {
        X86_CORE_SOFT_CPU_CLR_EFLAGS_AF;
        X86_CORE_SOFT_CPU_CLR_EFLAGS_CF;
    }
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) &= 0x0f;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
}
static void x86_core_soft_cpu_cmp_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
}
static void x86_core_soft_cpu_cmp_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16));
    }
}
static void x86_core_soft_cpu_cmp_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
}
static void x86_core_soft_cpu_cmp_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
    }
}
static void x86_core_soft_cpu_cmp_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
}
static void x86_core_soft_cpu_cmp_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
    }
}
static void x86_core_soft_cpu_prefix_ds(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.ds;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.ds;
}
static void x86_core_soft_cpu_aas(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (((X86_CORE_SOFT_CPU_STATE.data.al & 0x0f) > 0x09) || X86_CORE_SOFT_CPU_GET_EFLAGS_AF)
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) -= 0x0106u;
        else
        {
            X86_CORE_SOFT_CPU_WRITE_GPR8(al) -= 0x06;
            X86_CORE_SOFT_CPU_WRITE_GPR8(ah) -= 0x01;
        }
        X86_CORE_SOFT_CPU_SET_EFLAGS_AF;
        X86_CORE_SOFT_CPU_SET_EFLAGS_CF;
    }
    else
    {
        X86_CORE_SOFT_CPU_CLR_EFLAGS_CF;
        X86_CORE_SOFT_CPU_CLR_EFLAGS_AF;
    }
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) &= 0x0f;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF);
}
static void x86_core_soft_cpu_inc_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.ax, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.eax, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.ax, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_ecx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.cx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.ecx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.cx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_edx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.dx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.edx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.dx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_ebx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.bx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.ebx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.bx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_esp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.sp, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.esp, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.sp, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_ebp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.bp, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.ebp, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.bp, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_esi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.si, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.esi, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.si, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_inc_edi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.di, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.edi, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_STATE.data.di, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.ax, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.eax, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.ax, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_ecx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.cx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.ecx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.cx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_edx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.dx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.edx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.dx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_ebx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.bx, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.ebx, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.bx, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_esp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.sp, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.esp, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.sp, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_ebp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.bp, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.ebp, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.bp, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_esi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.si, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.esi, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.si, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_dec_edi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.di, 16));
            X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.edi, 32));
            X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_STATE.data.di, 16));
        X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result);
    }
}
static void x86_core_soft_cpu_push_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_push_ecx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ecx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
    }
}
static void x86_core_soft_cpu_push_edx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
    }
}
static void x86_core_soft_cpu_push_ebx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
    }
}
static void x86_core_soft_cpu_push_esp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.sp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        /* 8086/8088 and 80186/80188 expose the decremented SP when SP is
         * the PUSH source.  The 80286 changes this one observable case to
         * push the pre-instruction value. */
        if (!x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
        {
            lib_u16 value = X86_CORE_SOFT_CPU_STATE.data.sp - 2;

            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(value), 2));
        }
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.sp), 2));
    }
}
static void x86_core_soft_cpu_push_ebp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
    }
}
static void x86_core_soft_cpu_push_esi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esi), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
    }
}
static void x86_core_soft_cpu_push_edi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edi), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
    }
}
static void x86_core_soft_cpu_pop_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_pop_ecx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ecx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
    }
}
static void x86_core_soft_cpu_pop_edx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
    }
}
static void x86_core_soft_cpu_pop_ebx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebx), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
    }
}
static void x86_core_soft_cpu_pop_esp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.sp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.sp), 2));
    }
}
static void x86_core_soft_cpu_pop_ebp(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
    }
}
static void x86_core_soft_cpu_pop_esi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esi), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
    }
}
static void x86_core_soft_cpu_pop_edi(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edi), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
    }
}
static void x86_core_soft_cpu_pusha(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 cesp;
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            !X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            cesp = X86_CORE_SOFT_CPU_GET_STACK_SIZE == 2 ? X86_CORE_SOFT_CPU_STATE.data.sp : X86_CORE_SOFT_CPU_STATE.data.esp;
            if (cesp == 1u || cesp == 3u || cesp == 5u)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_execution_raise_exception(
                    context, X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN, 0u));
            if (cesp >= 7u && cesp <= 15u && (cesp & 1u))
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_frame(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
            8u, 0u, LIB_TRUE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            cesp = X86_CORE_SOFT_CPU_STATE.data.sp;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(cesp), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
            break;
        case 4:
            cesp = X86_CORE_SOFT_CPU_STATE.data.esp;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ecx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(cesp), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esi), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edi), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_popa(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 cesp;
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_frame(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
            8u, 0u, LIB_FALSE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.di), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.si), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            /* NEC POPR lists seven transfers; the saved-SP slot is not read. */
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
                X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 2u, 16u);
            else
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(cesp), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.cx), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edi), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.esi), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(cesp), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.edx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ecx), 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_bound_r16_m16_16(x86_core_base_machine_cpu_execution_context *context)
{
    lib_i16 a16, l16, u16;
    lib_i32 a32, l32, u32;
    lib_u8 modrm;
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
            X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        if (x86_core_base_cpu_decode_mod(modrm) == 3)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 2));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            a16 = (lib_i16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 2));
            l16 = (lib_i16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
            u16 = (lib_i16)(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 16u);
            if (a16 < l16 || a16 > u16)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_BR(0));
            break;
        case 4:
            a32 = (lib_i32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 4, 4));
            l32 = (lib_i32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
            u32 = (lib_i32)(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 32u);
            if (a32 < l32 || a32 > u32)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_BR(0));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_arpl_rm16_r16(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
    {
        if (X86_CORE_SOFT_CPU_IS_PROTECTED)
        {
            X86_CORE_SOFT_CPU_ADV;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            if (X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm) < X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr))
            {
                X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_MASK_U16((X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm & ~X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL) |
                                                                      (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr & X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL));
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            }
            else
                X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
        }
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_prefix_fs(x86_core_base_machine_cpu_execution_context *context)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep = X86_CORE_SOFT_CPU_PREFIX_REP_REPNC;
    }
    else if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.fs;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.fs;
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_prefix_gs(x86_core_base_machine_cpu_execution_context *context)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep = X86_CORE_SOFT_CPU_PREFIX_REP_REPC;
    }
    else if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.gs;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.gs;
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_prefix_opr_size(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_oprsize = LIB_TRUE;
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_prefix_addr_size(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_addrsize = LIB_TRUE;
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_push_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_imul_r32_rm32_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul3(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_push_i8(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_imul_r32_rm32_i8(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul3(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, ((X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8 + 8) >> 1)));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
/* Retire exactly one element. A failed transfer returns before the
 * count write. Each generated form keeps a direct transfer call. */
#define X86_CORE_SOFT_CPU_STRING_ELEMENT(transfer, width, repeat_condition, use32) \
    do { \
        const lib_bool wide = (use32); \
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep == X86_CORE_SOFT_CPU_PREFIX_REP_NONE) { \
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(transfer(context, width)); \
        } else if (wide ? X86_CORE_SOFT_CPU_STATE.data.ecx : X86_CORE_SOFT_CPU_STATE.data.cx) { \
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(transfer(context, width)); \
            const lib_u32 remaining = x86_core_base_cpu_string_remaining(X86_CORE_SOFT_CPU_STATE.data.ecx, wide ? 32u : 16u); \
            if (wide) X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = remaining; \
            else X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = (lib_u16)remaining; \
            if (x86_core_base_cpu_string_repeat(remaining, (repeat_condition))) \
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop = LIB_TRUE; \
        } \
    } while (0)

#define X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(name, transfer, width) \
static void name(x86_core_base_machine_cpu_execution_context *context) \
{ \
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile)) { \
        X86_CORE_SOFT_CPU_ADV; \
        X86_CORE_SOFT_CPU_STRING_ELEMENT(transfer, width, LIB_TRUE, X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 4); \
    } else x86_core_soft_cpu_undefined_opcode(context); \
}

X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(x86_core_soft_cpu_insb, x86_core_soft_cpu_p_ins, 1)
X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(x86_core_soft_cpu_insw, x86_core_soft_cpu_p_ins, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(x86_core_soft_cpu_outsb, x86_core_soft_cpu_p_outs, 1)
X86_CORE_SOFT_CPU_DEFINE_PORT_STRING(x86_core_soft_cpu_outsw, x86_core_soft_cpu_p_outs, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
#undef X86_CORE_SOFT_CPU_DEFINE_PORT_STRING

/* One flag expression per condition. Expand at the original dispatch
 * sites so the operand width and the condition stay compile-time choices. */
#define X86_CORE_SOFT_CPU_CONDITIONS(emit, form) \
    emit(o, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 0u)) \
    emit(no, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 1u)) \
    emit(c, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 2u)) \
    emit(nc, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 3u)) \
    emit(z, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 4u)) \
    emit(nz, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 5u)) \
    emit(na, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 6u)) \
    emit(a, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 7u)) \
    emit(s, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 8u)) \
    emit(ns, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 9u)) \
    emit(p, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 10u)) \
    emit(np, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 11u)) \
    emit(l, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 12u)) \
    emit(nl, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 13u)) \
    emit(ng, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 14u)) \
    emit(g, form, x86_core_base_cpu_control_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, 15u))

#define X86_CORE_SOFT_CPU_DEFINE_JCC(name, form, condition) \
static void x86_core_soft_cpu_j##name##_rel##form(x86_core_base_machine_cpu_execution_context *context) \
{ \
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, form == 8 ? 1 : X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)); \
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), \
        form == 8 ? 1 : X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, condition)); \
}

X86_CORE_SOFT_CPU_CONDITIONS(X86_CORE_SOFT_CPU_DEFINE_JCC, 8)

static void x86_core_soft_cpu_ins_80(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 7u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* ADD_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 1: /* OR_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 2: /* ADC_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 3: /* SBB_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 4: /* AND_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 5: /* SUB_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 6: /* XOR_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 7: /* CMP_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_ins_81(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 7u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ADD_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 1: /* OR_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 2: /* ADC_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 3: /* SBB_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 4: /* AND_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 5: /* SUB_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 6: /* XOR_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 7: /* CMP_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 7u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ADD_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1: /* OR_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 2: /* ADC_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 3: /* SBB_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 4: /* AND_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 5: /* SUB_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 6: /* XOR_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 7: /* CMP_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2 * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_ins_83(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 bit;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 7u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        bit = (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8 + 8) >> 1;
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ADD_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 1: /* OR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 2: /* ADC_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 3: /* SBB_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 4: /* AND_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 5: /* SUB_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 6: /* XOR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 7: /* CMP_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 7u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        bit = 12;
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ADD_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1: /* OR_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_or(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 2: /* ADC_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_adc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 3: /* SBB_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sbb(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 4: /* AND_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_and(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 5: /* SUB_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sub(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 6: /* XOR_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_xor(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 7: /* CMP_RM16_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, bit));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_test_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
}
static void x86_core_soft_cpu_test_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 16);
    }
}
static void x86_core_soft_cpu_xchg_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_TRUE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_xchg_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_TRUE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_TRUE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 2));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_mov_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_mov_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_mov_r8_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 1));
}
static void x86_core_soft_cpu_mov_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 2));
    }
}
static void x86_core_soft_cpu_mov_rm16_sreg(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_sreg(context, 2));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg->selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    /* NEC manual 6-4 includes both directions of segment MOV. */
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
        context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT;
}
static void x86_core_soft_cpu_lea_r32_m32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, 2, 2));
        x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset), 2);
    }
}
static void x86_core_soft_cpu_mov_sreg_rm16(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_sreg(context, 2));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg->sregtype == X86_CORE_SOFT_CPU_SREG_CODE)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_sreg(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg,
        X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rmovsreg->sregtype == X86_CORE_SOFT_CPU_SREG_STACK ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ||
        !x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
        context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT;
}
static void x86_core_soft_cpu_ins_8f(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 modrm;
    lib_u32 value;

    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
            X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        switch (x86_core_base_cpu_decode_reg(modrm))
        {
        case 0: /* POP_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(value), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = value;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.ip,
            X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        switch (x86_core_base_cpu_decode_reg(modrm))
        {
        case 0: /* POP_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context,
                X86_CORE_SOFT_CPU_REFERENCE_OF(value), 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = value;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_nop(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
    }
    else
        X86_CORE_SOFT_CPU_ADV;
}
static void x86_core_soft_cpu_xchg_ecx_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.cx;
            X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.ecx;
            X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.cx;
        X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_edx_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.dx;
            X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.edx;
            X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.dx;
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_ebx_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.bx;
            X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.ebx;
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.bx;
        X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_esp_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.sp;
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.esp;
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.sp;
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_ebp_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.bp;
            X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.ebp;
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.bp;
        X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_esi_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.si;
            X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.esi;
            X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.si;
        X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_xchg_edi_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.di;
            X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.eax;
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_STATE.data.edi;
            X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_STATE.data.di;
        X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr);
    }
}
static void x86_core_soft_cpu_cbw(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_STATE.data.al, 8u);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_STATE.data.ax, 16u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_STATE.data.al, 8u);
    }
}
static void x86_core_soft_cpu_cwd(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = x86_core_base_cpu_data_high_sign(X86_CORE_SOFT_CPU_STATE.data.ax, 16u);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = x86_core_base_cpu_data_high_sign(X86_CORE_SOFT_CPU_STATE.data.eax, 32u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = x86_core_base_cpu_data_high_sign(X86_CORE_SOFT_CPU_STATE.data.ax, 16u);
    }
}
static void x86_core_soft_cpu_call_ptr16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 newcs;
    lib_u32 neweip;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            neweip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm >> 16);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_far(context, newcs, neweip, 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 6));
            neweip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm >> 32);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_far(context, newcs, neweip, 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
        neweip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
        newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm >> 16);
        x86_core_soft_cpu_e_call_far(context, newcs, neweip, 2);
    }
}
static void x86_core_soft_cpu_wait(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CR0_TS && X86_CORE_SOFT_CPU_GET_CR0_MP)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_NM(0));
    }
    else if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
    {
        if (x86_core_soft_fpu_wait_pending(context->fpu)) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_MF(0));
        }
        else if (x86_core_soft_cpu_wait_test_asserted(context))
            x86_core_soft_cpu_begin_wait(context, X86_CORE_SOFT_CPU_WAIT_STATE_TEST);
    }
}
static void x86_core_soft_cpu_pushf(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 ceflags;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (x86_core_soft_cpu_e_vm86_interrupts_virtualized(context) && X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2u) {
            ceflags = x86_core_soft_cpu_e_real_flags_image_16(context, X86_CORE_SOFT_CPU_STATE.data.flags);
            ceflags = (ceflags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL)) |
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | (X86_CORE_SOFT_CPU_GET_EFLAGS_VIF ? X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF : 0u);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2u));
            return;
        }
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE || (X86_CORE_SOFT_CPU_GET_CR0_PE && (!X86_CORE_SOFT_CPU_GET_EFLAGS_VM || (X86_CORE_SOFT_CPU_GET_EFLAGS_VM && (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 3)))))
        {
            switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
            {
            case 2:
                ceflags = x86_core_soft_cpu_e_real_flags_image_16(context, X86_CORE_SOFT_CPU_STATE.data.flags);
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
                break;
            case 4:
                ceflags = (X86_CORE_SOFT_CPU_STATE.data.eflags & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF |
                    x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile))) | 0x02u;
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 4));
                break;
            default:
                X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                break;
            }
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        ceflags = x86_core_soft_cpu_e_real_flags_image_16(context, X86_CORE_SOFT_CPU_STATE.data.flags);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
    }
}
static void x86_core_soft_cpu_popf(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 mask = x86_core_soft_cpu_eflags_reserved_mask(context->cpu_profile) | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF;
    lib_u32 ceflags = 0u;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE || !X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
        {
            if (!X86_CORE_SOFT_CPU_GET_CPL)
            {
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
                    mask |= 0xffff0000;
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 4));
                    mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM;
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
            }
            else
            {
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
                    mask |= (0xffff0000 | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 4));
                    mask |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
                if (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL)
                    mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
            }
        }
        else
        {
            if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 0x03)
            {
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
                    mask |= (0xffff0000 | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 4));
                    mask |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM | X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL);
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
            }
            else
            {
                if (!x86_core_soft_cpu_e_vm86_interrupts_virtualized(context) || X86_CORE_SOFT_CPU_GET_OPERAND_SIZE != 2u)
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_peek_ss_pop(context, 0u,
                    X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2u));
                if ((ceflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF) ||
                    (X86_CORE_SOFT_CPU_GET_EFLAGS_VIP && (ceflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF)))
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                mask |= 0xffff0000u | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
                if (X86_CORE_SOFT_CPU_GET_STACK_SIZE == 2u) X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 2u, 16u);
                else X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, 2u, 32u);
                X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF,
                    (ceflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF) != 0u);
            }
        }
        X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
            (ceflags & ~mask) | (X86_CORE_SOFT_CPU_STATE.data.eflags & mask));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(ceflags), 2));
        mask = 0u;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
        {
            if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
                mask = X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT | X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL;
            else
            {
                if (X86_CORE_SOFT_CPU_GET_CPL != 0u) mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL;
                if (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL) mask |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF;
            }
        }
        X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_soft_cpu_e_eflags_load(context,
            (ceflags & ~mask) | (X86_CORE_SOFT_CPU_STATE.data.eflags & mask));
    }
}
static void x86_core_soft_cpu_sahf(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_STATE.data.eflags = x86_core_base_cpu_data_sahf(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_STATE.data.ah);
}
static void x86_core_soft_cpu_lahf(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_WRITE_GPR8(ah) = x86_core_base_cpu_data_lahf(X86_CORE_SOFT_CPU_STATE.data.flags);
}
static void x86_core_soft_cpu_mov_al_moffs8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
}
static void x86_core_soft_cpu_mov_eax_moffs32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
    }
}
static void x86_core_soft_cpu_mov_moffs8_al(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.al;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_mov_moffs32_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.ax;
            break;
        case 4:
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_STATE.data.eax;
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_moffs(context));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_STATE.data.ax;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
/* Each form uses direct calls with its operand width known at the call site. */
#define X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(name, transfer, width, legacy_width, repeat_condition) \
static void name(x86_core_base_machine_cpu_execution_context *context) \
{ \
    const lib_bool modern = x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile); \
    X86_CORE_SOFT_CPU_ADV; \
    X86_CORE_SOFT_CPU_STRING_ELEMENT(transfer, (modern ? (width) : (legacy_width)), \
        repeat_condition, modern && X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 4); \
}

X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_movsb, x86_core_soft_cpu_m_movs, 1, 1, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_movsw, x86_core_soft_cpu_m_movs, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_cmpsb, x86_core_soft_cpu_a_cmps, 8, 8,
    x86_core_soft_cpu_e_compare_repeat_continues(context))
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_cmpsw, x86_core_soft_cpu_a_cmps, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8, 16,
    x86_core_soft_cpu_e_compare_repeat_continues(context))
static void x86_core_soft_cpu_test_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_STATE.data.al, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
}
static void x86_core_soft_cpu_test_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_STATE.data.ax, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
    }
}
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_stosb, x86_core_soft_cpu_m_stos, 1, 1, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_stosw, x86_core_soft_cpu_m_stos, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_lodsb, x86_core_soft_cpu_m_lods, 1, 1, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_lodsw, x86_core_soft_cpu_m_lods, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2, LIB_TRUE)
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_scasb, x86_core_soft_cpu_a_scas, 8, 8,
    x86_core_soft_cpu_e_compare_repeat_continues(context))
X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING(x86_core_soft_cpu_scasw, x86_core_soft_cpu_a_scas, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8, 16,
    x86_core_soft_cpu_e_compare_repeat_continues(context))
#undef X86_CORE_SOFT_CPU_DEFINE_MEMORY_STRING
#undef X86_CORE_SOFT_CPU_STRING_ELEMENT
static void x86_core_soft_cpu_mov_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_cl_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(cl) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_dl_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(dl) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_bl_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(bl) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_ah_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(ah) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_ch_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(ch) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_dh_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(dh) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_bh_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_WRITE_GPR8(bh) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
}
static void x86_core_soft_cpu_mov_eax_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_ecx_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(cx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_edx_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(dx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_ebx_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bx) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_esp_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_ebp_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_esi_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(esi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(si) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_mov_edi_i32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(edi) = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_WRITE_GPR16(di) = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    }
}
static void x86_core_soft_cpu_ins_c0(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
        switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 1: /* ROR_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 2: /* RCL_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 3: /* RCR_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 4: /* SHL_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 5: /* SHR_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM8_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_shift(context, 1, (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_ins_c1(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 1: /* ROR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 2: /* RCL_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 3: /* RCR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 4: /* SHL_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 5: /* SHR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM32_I8 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_shift(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm));
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_ret_i16(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_near(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        x86_core_soft_cpu_e_ret_near(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 2);
    }
}
static void x86_core_soft_cpu_ret(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_near(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_near(context, 0, 2));
    }
}
static void x86_core_soft_cpu_les_r32_m16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 offset;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
            X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        case 4:
            offset = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.es, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 2));
        offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (2 * 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.es, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, 2));
    }
}
static void x86_core_soft_cpu_lds_r32_m16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 offset;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
            X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        case 4:
            offset = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.ds, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, 2, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 2));
        offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (2 * 8u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.ds, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, 2));
    }
}
static void x86_core_soft_cpu_ins_c6(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* MOV_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_ins_c7(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* MOV_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* MOV_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_enter(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 data = 0;
    lib_u32 temp = 0;
    lib_uptr i = 0;
    lib_u16 size = 0u;
    lib_u8 level = 0u;
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        size = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        level = (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
        /* The 80186 defines the byte as an unsigned lexical level through
         * 255.  The later 80286/80386 architecture limits it to 0--31. */
        if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
            level %= 32;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_test_ss_frame(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
            (lib_u16)1u + level, size, LIB_TRUE));
        data = X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2 ? X86_CORE_SOFT_CPU_STATE.data.bp : X86_CORE_SOFT_CPU_STATE.data.ebp;
        for (i = 1u; i < level; ++i)
        {
            data = X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2 ? X86_CORE_SOFT_CPU_MASK_U16(data - 2u) :
                X86_CORE_SOFT_CPU_MASK_U32(data - 4u);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
                data, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        }
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        temp = X86_CORE_SOFT_CPU_STATE.data.esp;
        if (level)
        {
            for (i = 1; i < level; ++i)
            {
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.bp, 0u - 2, 16u);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_ss(context, X86_CORE_SOFT_CPU_STATE.data.bp, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 2));
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.ebp, 0u - 4, 32u);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_ss(context, X86_CORE_SOFT_CPU_STATE.data.ebp, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(data), 4));
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
            }
            switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
            {
            case 2:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(temp), 2));
                break;
            case 4:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(temp), 4));
                break;
            default:
                X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                break;
            }
        }
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(bp) = X86_CORE_SOFT_CPU_MASK_U16(temp);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(ebp) = X86_CORE_SOFT_CPU_MASK_U32(temp);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.sp, 0u - size, 16u);
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.esp, 0u - size, 32u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_leave(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 stack = 0u;
    if (x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
        {
        case 2:
            stack = X86_CORE_SOFT_CPU_STATE.data.bp;
            break;
        case 4:
            stack = X86_CORE_SOFT_CPU_STATE.data.ebp;
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_test_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ss,
            stack, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 0));
        switch (X86_CORE_SOFT_CPU_GET_STACK_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_WRITE_GPR16(sp) = X86_CORE_SOFT_CPU_STATE.data.bp;
            break;
        case 4:
            X86_CORE_SOFT_CPU_WRITE_GPR32(esp) = X86_CORE_SOFT_CPU_STATE.data.ebp;
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kec_pop(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ebp), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
        x86_core_soft_cpu_undefined_opcode(context);
}
static void x86_core_soft_cpu_retf_i16(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_far(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        x86_core_soft_cpu_e_ret_far(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 2);
    }
}
static void x86_core_soft_cpu_retf(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_far(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_ret_far(context, 0, 2));
    }
}
static void x86_core_soft_cpu_int3(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_int3(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        x86_core_soft_cpu_e_int_n(context, 0x03, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE);
    }
}
static void x86_core_soft_cpu_int_i8(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_int_n(context,
            (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        x86_core_soft_cpu_e_int_n(context, (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 2);
    }
}
static void x86_core_soft_cpu_into(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_into(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        if (X86_CORE_SOFT_CPU_GET_EFLAGS_OF)
            x86_core_soft_cpu_e_int_n(context, 0x04, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE);
    }
}
static void x86_core_soft_cpu_iret(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_iret(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_iret(context, 2));
    }
}
static void x86_core_soft_cpu_ins_d0(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* ROL_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 1: /* ROR_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 2: /* RCL_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 3: /* RCR_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 4: /* SHL_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 5: /* SHR_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    case 6: /* UndefinedOpcode */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    case 7: /* SAR_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 8));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_ins_d1(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 1: /* ROR_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 2: /* RCL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 3: /* RCR_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 4: /* SHL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 5: /* SHR_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 1: /* ROR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 2: /* RCL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 3: /* RCR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 4: /* SHL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 5: /* SHR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 1, 16));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
    }
}
static void x86_core_soft_cpu_ins_d2(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* ROL_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 1: /* ROR_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 2: /* RCL_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 3: /* RCR_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 4: /* SHL_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 5: /* SHR_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    case 6: /* UndefinedOpcode */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    case 7: /* SAR_RM8_CL */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 8));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_shift(context, 1, X86_CORE_SOFT_CPU_STATE.data.cl));
}
static void x86_core_soft_cpu_ins_d3(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 6u ? 4u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 1: /* ROR_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 2: /* RCL_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 3: /* RCR_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 4: /* SHL_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 5: /* SHR_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM32_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_shift(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_STATE.data.cl));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* ROL_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 1: /* ROR_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 2: /* RCL_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 3: /* RCR_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 4: /* SHL_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shl(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 5: /* SHR_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shr(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        case 6: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 7: /* SAR_RM16_CL */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_sar(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_STATE.data.cl, 16));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_shift(context, 2, X86_CORE_SOFT_CPU_STATE.data.cl));
    }
}
static void x86_core_soft_cpu_aam(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 base;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    base = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    if (!x86_core_soft_cpu_kdf_conversion_literal_valid(context->cpu_profile,base))
    {
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    if (base == 0)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_DE(0));
        return;
    }
    X86_CORE_SOFT_CPU_WRITE_GPR8(ah) = X86_CORE_SOFT_CPU_STATE.data.al / base;
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_STATE.data.al % base;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 0x08;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_STATE.data.al);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_szp(context));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
}
static void x86_core_soft_cpu_aad(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 base;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    base = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    if (!x86_core_soft_cpu_kdf_conversion_literal_valid(context->cpu_profile,base))
    {
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_STATE.data.al + (X86_CORE_SOFT_CPU_STATE.data.ah * base));
    X86_CORE_SOFT_CPU_WRITE_GPR8(ah) = 0x00;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = 0x08;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_STATE.data.al);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_alu_szp(context));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= (X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
}
static void x86_core_soft_cpu_salc(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_WRITE_GPR8(al) = x86_core_base_cpu_data_salc(X86_CORE_SOFT_CPU_STATE.data.eflags);
}
static void x86_core_soft_cpu_xlat(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.bx, X86_CORE_SOFT_CPU_STATE.data.al, 16u), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.ebx, X86_CORE_SOFT_CPU_STATE.data.al, 32u), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds, x86_core_base_cpu_address_add(X86_CORE_SOFT_CPU_STATE.data.bx, X86_CORE_SOFT_CPU_STATE.data.al, 16u), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_base_mask |= 8u;
}
static void x86_core_soft_cpu_loopnz_rel8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_loopcc(context, 0xe0u));
}
static void x86_core_soft_cpu_loopz_rel8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_loopcc(context, 0xe1u));
}
static void x86_core_soft_cpu_loop_rel8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_loopcc(context, 0xe2u));
}
static void x86_core_soft_cpu_jcxz_rel8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    const lib_bool wide = x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
        X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 4;
    const x86_core_base_cpu_control_loop_result loop = x86_core_base_cpu_control_loop(X86_CORE_SOFT_CPU_STATE.data.ecx,
        wide ? 32u : 16u, X86_CORE_SOFT_CPU_STATE.data.eflags, 0xe3u);
    x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 1, loop.taken);
}
static void x86_core_soft_cpu_in_al_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
}
static void x86_core_soft_cpu_in_eax_i8(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_out_i8_al(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
}
static void x86_core_soft_cpu_out_i8_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE,
            X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm),
            X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_call_rel32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_near(context, x86_core_base_cpu_control_relative(X86_CORE_SOFT_CPU_STATE.data.ip, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16u, 16u), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_near(context, x86_core_base_cpu_control_relative(X86_CORE_SOFT_CPU_STATE.data.eip, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 32u, 32u), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_near(context, x86_core_base_cpu_control_relative(X86_CORE_SOFT_CPU_STATE.data.ip, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16u, 16u), 2));
    }
}
static void x86_core_soft_cpu_jmp_rel32(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 1));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 2, 1);
    }
}
static void x86_core_soft_cpu_jmp_ptr16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 newcs = 0x0000;
    lib_u32 neweip = 0x00000000;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            neweip = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            newcs = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 4));
            neweip = (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            newcs = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_far(context, newcs, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        neweip = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
        newcs = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_far(context, newcs, neweip, 2));
    }
}
static void x86_core_soft_cpu_jmp_rel8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_opcode_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jcc(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), 1, 1));
}
static void x86_core_soft_cpu_in_al_dx(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
}
static void x86_core_soft_cpu_in_eax_dx(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_FALSE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_out_dx_al(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1));
}
static void x86_core_soft_cpu_out_dx_eax(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
            break;
        case 4:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.eax), 4));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, LIB_TRUE, X86_CORE_SOFT_CPU_STATE.data.dx,
            X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.ax), 2));
    }
}
static void x86_core_soft_cpu_prefix_lock(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 opcode = 0x00;
    lib_u8 modrm = 0x00;
    lib_u8 opcode_0f = 0x00;
    lib_u32 ceip = X86_CORE_SOFT_CPU_STATE.data.eip;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        do
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip, X86_CORE_SOFT_CPU_REFERENCE_OF(opcode), 1));
            ceip++;
        } while (x86_core_soft_cpu_instruction_is_prefix(opcode, context->cpu_profile));
        switch (opcode)
        {
        case 0x00:
        case 0x01: /* ADD */
        case 0x08:
        case 0x09: /* OR */
        case 0x10:
        case 0x11: /* ADC */
        case 0x18:
        case 0x19: /* SBB */
        case 0x20:
        case 0x21: /* AND */
        case 0x28:
        case 0x29: /* SUB */
        case 0x30:
        case 0x31: /* XOR */
        case 0x86:
        case 0x87: /* XCHG */
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
            break;
        case 0xfe:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip,
                X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
            if (x86_core_base_cpu_decode_reg(modrm) <= 1u)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
            else
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
            break;
        case 0x80:
        case 0x81:
        case 0x83:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
            if (x86_core_base_cpu_decode_reg(modrm) != 7)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
            else
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
            }
            break;
        case 0x0f:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip, X86_CORE_SOFT_CPU_REFERENCE_OF(opcode_0f), 1));
            switch (opcode_0f)
            {
            case 0xab: /* BTS */
            case 0xb3: /* BTR */
            case 0xbb: /* BTC */
            case 0xb0: /* CMPXCHG */
            case 0xb1:
            case 0xc0: /* XADD */
            case 0xc1:
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
                break;
            case 0xba:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip + 1u,
                    X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
                if (x86_core_base_cpu_decode_reg(modrm) >= 5u)
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
                else
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
                break;
            default:
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
                break;
            }
            break;
        case 0xf6:
        case 0xf7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip,
                X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
            if (x86_core_base_cpu_decode_reg(modrm) == 2u || x86_core_base_cpu_decode_reg(modrm) == 3u)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
            else
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
            break;
        case 0xff:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, ceip,
                X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
            if (x86_core_base_cpu_decode_reg(modrm) <= 1u)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_TRUE;
            else
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
            break;
        }
    }
    else
    {
        /* Before the 80386, LOCK is a bus prefix for the following valid
         * instruction.  The 80286 additionally treats it as IOPL-sensitive
         * in protected mode; it does not use the later 80386 opcode whitelist.
         */
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286 &&
            X86_CORE_SOFT_CPU_IS_PROTECTED && X86_CORE_SOFT_CPU_GET_CPL > (lib_u8)X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        else
            X86_CORE_SOFT_CPU_ADV;
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_begin_memory_lock(context));
    }
}
static void x86_core_soft_cpu_int1(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV &&
        !context->smm_active && (X86_CORE_SOFT_CPU_STATE.data.dr7 & X86_CORE_SOFT_CPU_AMD_SMM_SOFTWARE_ENABLE) &&
        context->bus->system_management_active != LIB_NULL) {
        context->smi_pending = LIB_TRUE;
    } else {
        /* Presence and DR6 cause are independent: INT1 adds no cause bits. */
        context->debug_trap_pending = LIB_TRUE;
    }
}
static void x86_core_soft_cpu_prefix_repnz(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep = X86_CORE_SOFT_CPU_PREFIX_REP_REPZNZ;
}
static void x86_core_soft_cpu_prefix_repz(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep = X86_CORE_SOFT_CPU_PREFIX_REP_REPZ;
}
static void x86_core_soft_cpu_hlt(x86_core_base_machine_cpu_execution_context *context)
{
    if (X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0);
    }
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_TRUE;
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_HALT;
}
static void x86_core_soft_cpu_cmc(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_STATE.data.eflags ^= X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
}
static void x86_core_soft_cpu_ins_f6(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 2u || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 3u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 1u ? 0u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* TEST_RM8_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 8));
        break;
    case 1: /* UndefinedOpcode */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    case 2: /* NOT_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_not(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 3: /* NEG_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_neg(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 4: /* MUL_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_mul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        break;
    case 5: /* IMUL_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        break;
    case 6: /* DIV_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_div(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        break;
    case 7: /* IDIV_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_idiv(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_ins_f7(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 2u || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 3u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        switch (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 1u ? 0u : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* TEST_RM32_I32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 1: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 2: /* NOT_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_not(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 3: /* NEG_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_neg(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 4: /* MUL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_mul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 5: /* IMUL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 6: /* DIV_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_div(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        case 7: /* IDIV_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_idiv(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 2u || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 3u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
        else
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
        {
        case 0: /* TEST_RM16_I16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_test(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, 16));
            break;
        case 1: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        case 2: /* NOT_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_not(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 3: /* NEG_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_neg(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 4: /* MUL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_mul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            break;
        case 5: /* IMUL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            break;
        case 6: /* DIV_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_div(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            break;
        case 7: /* IDIV_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_idiv(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}
static void x86_core_soft_cpu_clc(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_CF;
}
static void x86_core_soft_cpu_stc(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_SET_EFLAGS_CF;
}
static void x86_core_soft_cpu_cli(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
            X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
        else
        {
            if (!X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
            {
                if (X86_CORE_SOFT_CPU_GET_CPL <= (lib_u8)(X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL))
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
                else
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
            else
            {
                if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 3)
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
                else if (x86_core_soft_cpu_e_vm86_interrupts_virtualized(context))
                    X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF);
                else
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_CLR_EFLAGS_IF;
    }
}
static void x86_core_soft_cpu_sti(x86_core_base_machine_cpu_execution_context *context)
{
    if (x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
            X86_CORE_SOFT_CPU_SET_EFLAGS_IF;
        else
        {
            if (!X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
            {
                if (X86_CORE_SOFT_CPU_GET_CPL <= (lib_u8)(X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL))
                    X86_CORE_SOFT_CPU_SET_EFLAGS_IF;
                else
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
            else
            {
                if (X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL == 3)
                    X86_CORE_SOFT_CPU_SET_EFLAGS_IF;
                else if (x86_core_soft_cpu_e_vm86_interrupts_virtualized(context)) {
                    if (X86_CORE_SOFT_CPU_GET_EFLAGS_VIP) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
                    X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF);
                }
                else
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            }
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_SET_EFLAGS_IF;
    }
    if (!x86_core_soft_cpu_e_vm86_interrupts_virtualized(context))
        context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_INTR;
}
static void x86_core_soft_cpu_cld(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_CLR_EFLAGS_DF;
}
static void x86_core_soft_cpu_std(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_SET_EFLAGS_DF;
}
static void x86_core_soft_cpu_ins_fe(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr < 2u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0: /* INC_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 1: /* DEC_RM8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_ins_ff(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 modrm;
    lib_u16 newcs;
    lib_u32 neweip;
    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        switch (x86_core_base_cpu_decode_reg(modrm))
        {
        case 0: /* INC_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 1: /* DEC_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 2: /* CALL_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            neweip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_near(context, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 3: /* CALL_M16_32 */
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
            neweip = X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2 ?
                X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm) :
                X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = newcs;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_far(context, newcs, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 4: /* JMP_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            neweip = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_near(context, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 5: /* JMP_M16_32 */
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
            neweip = X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2 ?
                X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm) :
                X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = newcs;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_far(context, newcs, neweip, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 6: /* PUSH_RM32 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
            break;
        case 7: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_ADV;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        switch (x86_core_base_cpu_decode_reg(modrm))
        {
        case 0: /* INC_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1: /* DEC_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 2, LIB_FALSE));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 2: /* CALL_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            neweip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_near(context, neweip, 2));
            break;
        case 3: /* CALL_M16_16 */
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 2));
            neweip = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (2 * 8u));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = newcs;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_call_far(context, newcs, neweip, 2));
            break;
        case 4: /* JMP_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            neweip = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_near(context, neweip, 2));
            break;
        case 5: /* JMP_M16_16 */
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            }
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 2));
            neweip = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
            newcs = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (2 * 8u));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = newcs;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_jmp_far(context, newcs, neweip, 2));
            break;
        case 6: /* PUSH_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock)
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 2));
            break;
        case 7: /* UndefinedOpcode */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
}

static void x86_core_soft_cpu_d_modrm_creg(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm_creg(context));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem &&
        !context->cpu_80386_cr_mov_ignores_mod)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr0;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.cr0;
        break;
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 2:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr2;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.cr2;
        break;
    case 3:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr3;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.cr3;
        break;
    case 4:
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr4;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.cr4;
        break;
    case 5:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 6:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 7:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_d_modrm_dreg(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm(context, 0, 4));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (X86_CORE_SOFT_CPU_STATE.data.dr7 & X86_CORE_SOFT_CPU_VCPU_DR7_GD)) {
        X86_CORE_SOFT_CPU_STATE.data.dr6 |= X86_CORE_SOFT_CPU_VCPU_DR6_BD;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_execution_raise_exception(
            context, X86_CORE_BASE_VCPUINS_EXCEPT_DB, 0u));
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 4u || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr == 5u))
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr += 2u;
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr0;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr0;
        break;
    case 1:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr1;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr1;
        break;
    case 2:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr2;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr2;
        break;
    case 3:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr3;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr3;
        break;
    case 4:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 5:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 6:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr6;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr6;
        break;
    case 7:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.dr7;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.dr7;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_d_modrm_treg(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kdf_modrm(context, 0, 4));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    }
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 1:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 2:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        break;
    case 3:
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr3;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr3;
        break;
    case 4:
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr4;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr4;
        break;
    case 5:
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr5;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr5;
        break;
    case 6:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr6;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr6;
        break;
    case 7:
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr = (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr7;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr7;
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_d_bit_rmimm(x86_core_base_machine_cpu_execution_context *context, lib_u8 regbyte, lib_u8 rmbyte)
{
    /* xrm = actual destination, cimm = (1 << bitoffset) */
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, regbyte, rmbyte));
    if (!regbyte)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
    if (rmbyte != 2u && rmbyte != 4u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(rmbyte));
    const lib_u8 bits = rmbyte * 8u;
    const lib_u32 index = (lib_u32)(regbyte ? X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr :
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem && regbyte)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset += x86_core_base_cpu_address_bit_delta(index, bits);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm = x86_core_base_cpu_address_bit_mask(index, bits));
    /* Bit-string displacement is part of EA formation, not operand-span wrap. */
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem && X86_CORE_SOFT_CPU_GET_ADDRESS_SIZE == 2)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset =
            X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset);
}

static void x86_core_soft_cpu_a_bscc(x86_core_base_machine_cpu_execution_context *context, lib_u64 csrc, lib_u8 bit, lib_u8 forward)
{
    lib_u32 value;
    if (bit != 16u && bit != 32u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    value = bit == 16u ? (lib_u32)X86_CORE_SOFT_CPU_MASK_U16(csrc) : (lib_u32)csrc;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = value;
    if (value == 0u) {
        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
    } else {
        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = x86_core_base_cpu_alu_scan(value, forward);
    }
}

static void x86_core_soft_cpu_alu_bit_operand(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest,
    lib_u32 mask, lib_u8 bit, x86_core_base_cpu_alu_bit_action action)
{
    if (bit != 16u && bit != 32u) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    const lib_u32 value = (lib_u32)dest & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = value;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = mask;
    x86_core_soft_cpu_alu_commit(context, x86_core_base_cpu_alu_bit(value, mask, action), X86_CORE_BASE_CPU_ALU_CF);
}

static void x86_core_soft_cpu_a_bt(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u32 mask, lib_u8 bit)
{
    x86_core_soft_cpu_alu_bit_operand(context, dest, mask, bit, X86_CORE_BASE_CPU_ALU_TEST_BIT);
}

static void x86_core_soft_cpu_a_btc(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u32 mask, lib_u8 bit)
{
    x86_core_soft_cpu_alu_bit_operand(context, dest, mask, bit, X86_CORE_BASE_CPU_ALU_COMPLEMENT_BIT);
}

static void x86_core_soft_cpu_a_btr(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u32 mask, lib_u8 bit)
{
    x86_core_soft_cpu_alu_bit_operand(context, dest, mask, bit, X86_CORE_BASE_CPU_ALU_RESET_BIT);
}

static void x86_core_soft_cpu_a_bts(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest, lib_u32 mask, lib_u8 bit)
{
    x86_core_soft_cpu_alu_bit_operand(context, dest, mask, bit, X86_CORE_BASE_CPU_ALU_SET_BIT);
}

static void x86_core_soft_cpu_double_shift(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest,
    lib_u64 src, lib_u8 count, lib_u8 bit, lib_bool right)
{
    count &= 31u;
    if (!count) return;
    if (bit != 16u && bit != 32u) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(bit));
    const lib_u32 a = (lib_u32)dest & x86_core_base_cpu_alu_mask(bit);
    const lib_u32 b = (lib_u32)src & x86_core_base_cpu_alu_mask(bit);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.bit = bit;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr1 = a;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opr2 = b;
    if (count >= bit) X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_BASE_CPU_ALU_ALL;
    if (count > bit) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = a;
        return;
    }
    x86_core_soft_cpu_shift_commit(context, x86_core_base_cpu_alu_double_shift(a, b, bit, count, right),
        count, X86_CORE_BASE_CPU_ALU_CF | X86_CORE_BASE_CPU_ALU_SZP);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf |= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
}

static void x86_core_soft_cpu_a_shld(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest,
    lib_u64 src, lib_u8 count, lib_u8 bit)
{
    x86_core_soft_cpu_double_shift(context, dest, src, count, bit, LIB_FALSE);
}

static void x86_core_soft_cpu_a_shrd(x86_core_base_machine_cpu_execution_context *context, lib_u64 dest,
    lib_u64 src, lib_u8 count, lib_u8 bit)
{
    x86_core_soft_cpu_double_shift(context, dest, src, count, bit, LIB_TRUE);
}


static void x86_core_soft_cpu_m_setcc_rm(x86_core_base_machine_cpu_execution_context *context, lib_u8 condition)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result = X86_CORE_SOFT_CPU_MASK_U8(!!condition);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}

static void x86_core_soft_cpu_ins_0f_00(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 modrm;
    lib_u64 descriptor;
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
        switch (x86_core_base_cpu_decode_reg(modrm))
        {
        case 0: /* SLDT_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.ldtr.selector);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 1: /* STR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.tr.selector);
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
            break;
        case 2: /* LLDT_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            if (X86_CORE_SOFT_CPU_GET_CPL) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_ldtr(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)));
            break;
        case 3: /* LTR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            if (X86_CORE_SOFT_CPU_GET_CPL) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_tr(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)));
            break;
        case 4: /* VERR_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            if (x86_core_soft_cpu_s_check_selector(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)))
            {
                X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
            }
            else
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
                if (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) ||
                    (!X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor) &&
                     (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
                      X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor))))
                {
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                }
                else
                {
                    if (X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) || X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor))
                    {
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    }
                    else
                    {
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    }
                }
            }
            break;
        case 5: /* VERW_RM16 */
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
            if (x86_core_soft_cpu_s_check_selector(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)))
            {
                X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
            }
            else
            {
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
                if (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) ||
                    (!X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor) &&
                     (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
                      X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor))))
                {
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                }
                else
                {
                    if (X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor))
                    {
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    }
                    else
                    {
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    }
                }
            }
            break;
        case 6:
        case 7:
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
}
static void x86_core_soft_cpu_ins_0f_01(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 modrm;
    lib_u16 limit;
    lib_u32 base;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1));
    switch (x86_core_base_cpu_decode_reg(modrm))
    {
    case 0: /* SGDT_M32_16 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_table_memory(context, modrm));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_table_pseudo_descriptor(context,
            X86_CORE_SOFT_CPU_STATE.data.gdtr.limit, X86_CORE_SOFT_CPU_STATE.data.gdtr.base));
        break;
    case 1: /* SIDT_M32_16 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_table_memory(context, modrm));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_table_pseudo_descriptor(context,
            X86_CORE_SOFT_CPU_STATE.data.idtr.limit, X86_CORE_SOFT_CPU_STATE.data.idtr.base));
        break;
    case 2: /* LGDT_M32_16 */
        if (X86_CORE_SOFT_CPU_GET_CPL)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_table_memory(context, modrm));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 4));
        limit = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            base = X86_CORE_SOFT_CPU_MASK_U24(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 16u);
            break;
        case 4:
            base = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 16u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_gdtr(context, base, limit, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        break;
    case 3: /* LIDT_M32_16 */
        if (X86_CORE_SOFT_CPU_GET_CPL)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_table_memory(context, modrm));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, 2, 4));
        limit = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
        {
        case 2:
            base = X86_CORE_SOFT_CPU_MASK_U24(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 16u);
            break;
        case 4:
            base = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> 16u);
            break;
        default:
            X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
            break;
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_idtr(context, base, limit, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        break;
    case 4: /* SMSW_RM16 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_STATE.data.cr0);
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm & 0x000fu) | 0xfff0u;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 2));
        break;
    case 5:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    case 6: /* LMSW_RM16 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_load_cr0_msw(context, X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)));
        break;
    case 7: /* INVLPG_M */
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX ||
            x86_core_base_cpu_decode_mod(modrm) == 3u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        if (X86_CORE_SOFT_CPU_GET_CPL)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, 0u, 1u));
        {
            const lib_u32 linear = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg->base +
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset;
            const lib_u8 set = (linear >> 12u) & (X86_CORE_SOFT_CPU_TLB_SETS - 1u);

            for (lib_u8 way = 0u; way < X86_CORE_SOFT_CPU_TLB_WAYS; ++way)
                if (context->tlb[set][way].linear == (linear & X86_CORE_SOFT_CPU_VCPU_CR3_BASE)) {
                    if (context->tlb[set][way].valid)
                        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_invlpg_hit = LIB_TRUE;
                    context->tlb[set][way].valid = LIB_FALSE;
                }
        }
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_lar_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u64 descriptor;
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        if (x86_core_soft_cpu_s_check_selector(context, selector))
        {
            X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            if (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor))
            {
                if (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor))
                    X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                else
                {
                    if (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) || X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor))
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    else
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                }
            }
            else
            {
                switch (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor))
                {
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_AVL:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_LDT:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_16:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TASKGATE:
                    X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    break;
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_AVL:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_32:
                    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    else
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    break;
                default:
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                }
                if (X86_CORE_SOFT_CPU_GET_EFLAGS_ZF && (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
                    X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor)))
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
            }
            if (X86_CORE_SOFT_CPU_GET_EFLAGS_ZF)
            {
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    descriptor = (X86_CORE_SOFT_CPU_MASK_U16(descriptor >> 32) & 0xff00);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor), 2));
                    break;
                case 4:
                    descriptor = (X86_CORE_SOFT_CPU_MASK_U32(descriptor >> 32) & 0x00f0ff00);
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor), 4));
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
            }
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
}
static void x86_core_soft_cpu_lsl_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 limit;
    lib_u64 descriptor;
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_IS_PROTECTED)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
        selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        if (x86_core_soft_cpu_s_check_selector(context, selector))
        {
            X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
        }
        else
        {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_xdt(context, selector, X86_CORE_SOFT_CPU_REFERENCE_OF(descriptor)));
            if (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor))
            {
                if (X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor))
                    X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                else
                {
                    if (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) || X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor))
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    else
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                }
            }
            else
            {
                switch (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor))
                {
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_AVL:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_LDT:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY:
                    X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    break;
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_AVL:
                case X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY:
                    if (x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile))
                        X86_CORE_SOFT_CPU_SET_EFLAGS_ZF;
                    else
                        X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                    break;
                default:
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
                }
                if (X86_CORE_SOFT_CPU_GET_EFLAGS_ZF && (X86_CORE_SOFT_CPU_GET_CPL > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor) ||
                    X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector) > X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor)))
                    X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF;
            }
            if (X86_CORE_SOFT_CPU_GET_EFLAGS_ZF)
            {
                limit = X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor) ? ((X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) << 12) | 0x0fff) : X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor);
                if (x86_core_soft_cpu_profile_has_386_semantics(context->cpu_profile)) {
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.source_lsl_granularity_valid = LIB_TRUE;
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.source_lsl_page_granular =
                        X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor);
                }
                switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
                {
                case 2:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(limit), 2));
                    break;
                case 4:
                    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(limit), 4));
                    break;
                default:
                    X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
                    break;
                }
            }
        }
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
}
static void x86_core_soft_cpu_clts(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (!X86_CORE_SOFT_CPU_GET_CR0_PE)
    {
        X86_CORE_SOFT_CPU_CLR_CR0_TS;
    }
    else
    {
        if (X86_CORE_SOFT_CPU_GET_CPL > 0)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        else
            X86_CORE_SOFT_CPU_CLR_CR0_TS;
    }
}
static void x86_core_soft_cpu_kma_cache_flush_instruction(x86_core_base_machine_cpu_execution_context *context,
    lib_bool writeback)
{
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    x86_core_soft_cpu_kma_cache_invalidate(context);
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    if (context->bus->cache_operation == LIB_NULL)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0u));
    if (writeback && context->bus->cache_operation(context->bus_context,
            X86_CORE_BASE_CPU_CACHE_WRITEBACK) != LIB_STATUS_OK)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0u));
    if (context->bus->cache_operation(context->bus_context,
            X86_CORE_BASE_CPU_CACHE_FLUSH) != LIB_STATUS_OK)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_CE(0u));
}
static void x86_core_soft_cpu_invd(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_cache_flush_instruction(context, LIB_FALSE));
}
static void x86_core_soft_cpu_wbinvd(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_cache_flush_instruction(context, LIB_TRUE));
}
static void x86_core_soft_cpu_mov_r32_cr(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_creg(context));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr != (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr0 &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr != (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr2 &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr != (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr3 &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr != (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr4)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr), 4));
}
static void x86_core_soft_cpu_mov_r32_dr(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_dreg(context));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr), 4));
}
static void x86_core_soft_cpu_mov_cr_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_creg(context));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr0)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_cr0(context,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
    }
    else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr2)
    {
        X86_CORE_SOFT_CPU_STATE.data.cr2 = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
    }
    else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr3)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_write_cr3(context,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
    }
    else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.cr4)
    {
        if (!x86_core_soft_cpu_cr4_value_valid(context->cpu_profile,
                X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)))
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
        X86_CORE_SOFT_CPU_STATE.data.cr4 = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
    }
    else
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    }
}
static void x86_core_soft_cpu_mov_dr_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_dreg(context));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 4));
}
static void x86_core_soft_cpu_mov_r32_tr(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_treg(context));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr5)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_UD(0));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr3) {
        X86_CORE_SOFT_CPU_STATE.data.tr3 = context->cache_read[(X86_CORE_SOFT_CPU_STATE.data.tr5 >> 2u) & 3u];
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr = X86_CORE_SOFT_CPU_STATE.data.tr3;
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rrm, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr), 4));
}
static void x86_core_soft_cpu_mov_tr_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    if (X86_CORE_SOFT_CPU_GET_CPL)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0));
    }
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_treg(context));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr6)
        x86_core_soft_cpu_kma_tlb_test(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
    else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr7)
        X86_CORE_SOFT_CPU_STATE.data.tr7 = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm) &
            (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
                0xfffffc1cu : 0xfffff01cu);
    else
    {
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr3) {
            X86_CORE_SOFT_CPU_STATE.data.tr3 = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
            context->cache_fill[(X86_CORE_SOFT_CPU_STATE.data.tr5 >> 2u) & 3u] = X86_CORE_SOFT_CPU_STATE.data.tr3;
        } else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr4)
            X86_CORE_SOFT_CPU_STATE.data.tr4 = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        else if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr == (lib_uptr)&X86_CORE_SOFT_CPU_STATE.data.tr5)
            x86_core_soft_cpu_kma_cache_test(context, X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm));
    }
}
static void x86_core_soft_cpu_wrmsr(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_undefined_opcode(context);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagIgnore = LIB_TRUE;
}
static void x86_core_soft_cpu_rdmsr(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_undefined_opcode(context);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagIgnore = LIB_TRUE;
}
X86_CORE_SOFT_CPU_CONDITIONS(X86_CORE_SOFT_CPU_DEFINE_JCC, 32)
#undef X86_CORE_SOFT_CPU_DEFINE_JCC

#define X86_CORE_SOFT_CPU_DEFINE_SETCC(name, form, condition) \
static void x86_core_soft_cpu_set##name##_rm##form(x86_core_base_machine_cpu_execution_context *context) \
{ \
    X86_CORE_SOFT_CPU_ADV; \
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 0, 1)); \
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_setcc_rm(context, condition)); \
}

X86_CORE_SOFT_CPU_CONDITIONS(X86_CORE_SOFT_CPU_DEFINE_SETCC, 8)
#undef X86_CORE_SOFT_CPU_DEFINE_SETCC
#undef X86_CORE_SOFT_CPU_CONDITIONS

static void x86_core_soft_cpu_push_fs(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.fs.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_fs(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_pop_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.fs,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_cpuid(x86_core_base_machine_cpu_execution_context *context)
{
    const lib_u32 leaf = X86_CORE_SOFT_CPU_STATE.data.eax;
    X86_CORE_SOFT_CPU_ADV;
    /* Intel 272769-004 defines leaves 0/1. Reserved outputs and undefined
     * higher leaves use deterministic zeros, not a claimed hardware value. */
    X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = 0u;
    X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = 0u;
    X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = 0u;
    X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = 0u;
    if (leaf == 0u)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = 1u;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ebx) = 0x756e6547u;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = 0x49656e69u;
        X86_CORE_SOFT_CPU_WRITE_GPR32(ecx) = 0x6c65746eu;
    }
    else if (leaf == 1u)
    {
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = X86_CORE_SOFT_CPU_VCPU_486SX_SIGNATURE;
        X86_CORE_SOFT_CPU_WRITE_GPR32(edx) = 2u;
    }
}
static void x86_core_soft_cpu_cmpxchg_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, X86_CORE_SOFT_CPU_STATE.data.al,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8));
    if (X86_CORE_SOFT_CPU_STATE.data.al == X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
    else
        X86_CORE_SOFT_CPU_WRITE_GPR8(al) = (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_cmpxchg_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 accumulator;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    accumulator = X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2 ? X86_CORE_SOFT_CPU_STATE.data.ax : X86_CORE_SOFT_CPU_STATE.data.eax;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_cmp(context, accumulator,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    if (accumulator == X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr;
    else if (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE == 2)
        X86_CORE_SOFT_CPU_WRITE_GPR16(ax) = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
    else
        X86_CORE_SOFT_CPU_WRITE_GPR32(eax) = (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_xadd_rm8_r8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, 1, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, 1, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr,
        X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, 1));
}
static void x86_core_soft_cpu_xadd_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm,
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr,
        X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_bswap_r32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 opcode;
    lib_u32 *reg;
    lib_u32 value;
    /* Intel defines no 16-bit result. The selected model rejects that form;
     * this is a deterministic policy, not a hardware #UD claim. */
    if (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE != 4u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
        X86_CORE_SOFT_CPU_REFERENCE_OF(opcode), 1));
    X86_CORE_SOFT_CPU_ADV;
    switch (opcode & 7u)
    {
    case 0: reg = &X86_CORE_SOFT_CPU_STATE.data.eax; break;
    case 1: reg = &X86_CORE_SOFT_CPU_STATE.data.ecx; break;
    case 2: reg = &X86_CORE_SOFT_CPU_STATE.data.edx; break;
    case 3: reg = &X86_CORE_SOFT_CPU_STATE.data.ebx; break;
    case 4: reg = &X86_CORE_SOFT_CPU_STATE.data.esp; break;
    case 5: reg = &X86_CORE_SOFT_CPU_STATE.data.ebp; break;
    case 6: reg = &X86_CORE_SOFT_CPU_STATE.data.esi; break;
    case 7: reg = &X86_CORE_SOFT_CPU_STATE.data.edi; break;
    default: X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN; break;
    }
    value = x86_core_base_cpu_data_swap32(*reg);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, (lib_uptr)reg,
        X86_CORE_SOFT_CPU_REFERENCE_OF(value), sizeof(value)));
}
static void x86_core_soft_cpu_bt_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_bit_rmimm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bt(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
}
static void x86_core_soft_cpu_shld_rm32_r32_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shld(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    if (X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm) & 0x1f)
    {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_shld_rm32_r32_cl(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shld(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    if (X86_CORE_SOFT_CPU_STATE.data.cl & 0x1f)
    {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_push_gs(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 xs_sel;
    X86_CORE_SOFT_CPU_ADV;
    xs_sel = X86_CORE_SOFT_CPU_STATE.data.gs.selector;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_push(context, X86_CORE_SOFT_CPU_REFERENCE_OF(xs_sel), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_pop_gs(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_pop_sreg(context, &X86_CORE_SOFT_CPU_STATE.data.gs,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}

static void x86_core_soft_cpu_exec_fetch_boundary(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.receip = X86_CORE_SOFT_CPU_STATE.data.eip;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear = X86_CORE_SOFT_CPU_STATE.data.cs.base + X86_CORE_SOFT_CPU_STATE.data.eip;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen = 0u;
    lib_memory_set(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes, 0u, sizeof(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes));
}

/* Instruction fetch and asynchronous entry share bookkeeping, not prefetch.
 * An interrupt must not depend on fetching the interrupted next instruction. */
static void x86_core_soft_cpu_exec_boundary(x86_core_base_machine_cpu_execution_context *context)
{
    /* Accepted asynchronous entry releases an interrupted NEC block before
     * reusing its decoder. Ordinary execution and preview retain the lock. */
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
        if (!context->preview_mode && !context->instruction_in_progress)
            x86_core_soft_cpu_bus_complete_memory_lock(context,LIB_TRUE);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_prefix_bytes = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_opcode = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_suffix = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_modrm = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_repeat_opcode = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_lock_prefix = LIB_FALSE;
    } else if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_previous_gpr_writes = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes;
        /* Only an SP write can qualify for the PUSH/POP dependency exemption. */
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes & 0x10u) {
            const lib_u32 prefixes = x86_core_soft_cpu_instruction_prefix_count(context, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data);
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_previous_opcode = prefixes < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen ?
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[prefixes] : 0u;
            if (prefixes + 1u < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_previous_opcode |=
                    (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[prefixes + 1u] << 8u;
        }
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_stack_access = LIB_FALSE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_base_mask = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_indexed = LIB_FALSE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_ea_displacement = LIB_FALSE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_immediate = LIB_FALSE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_invlpg_hit = LIB_FALSE;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_repeat_previous_misses = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing = (x86_core_soft_cpu_access_timing){0};
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagIgnore = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.msize = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.watch_hit = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.reccs = X86_CORE_SOFT_CPU_STATE.data.cs.selector;
    x86_core_soft_cpu_exec_fetch_boundary(context);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu = X86_CORE_SOFT_CPU_STATE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagLock = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverds = &X86_CORE_SOFT_CPU_STATE.data.ds;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.roverss = &X86_CORE_SOFT_CPU_STATE.data.ss;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep = X86_CORE_SOFT_CPU_PREFIX_REP_NONE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_oprsize = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_addrsize = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagMem = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_type = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_parameters = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_fetch_bus_ticks = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_ticks = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_overflow = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_cache_used = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.source_lsl_granularity_valid = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.source_lsl_page_granular = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop = LIB_FALSE;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf = 0u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.rsreg = LIB_NULL;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mrm.offset = 0u;
    context->debug_tf_before = X86_CORE_SOFT_CPU_GET_EFLAGS_TF;
    context->debug_rf_before = X86_CORE_SOFT_CPU_GET_EFLAGS_RF;
    context->instruction_task_switched = LIB_FALSE;
}

/* Public 486 slots and explicitly modeled reserved slots share one physical
 * image. Hidden attributes use the S7 L2 encoding, never native C layout. */
static void x86_core_soft_cpu_smm_save_segment(lib_u8 *image, lib_u16 offset,
    const x86_core_soft_cpu_data_sreg *segment)
{
    lib_u32 attributes = (segment->flagValid ? 0x80u : 0u) |
        ((lib_u32)segment->dpl << 5u);

    if (segment->sregtype <= X86_CORE_SOFT_CPU_SREG_CODE) {
        attributes |= 0x10u | (segment->accessed ? 1u : 0u) |
            (segment->seg.executable ? 8u : 0u);
        if (segment->seg.executable) {
            attributes |= (segment->seg.exec.readable ? 2u : 0u) |
                (segment->seg.exec.conform ? 4u : 0u) |
                (segment->seg.exec.defsize ? 0x4000u : 0u);
        } else {
            attributes |= (segment->seg.data.writable ? 2u : 0u) |
                (segment->seg.data.expdown ? 4u : 0u) |
                (segment->seg.data.big ? 0x4000u : 0u);
        }
    } else attributes |= segment->sys.type & 15u;
    x86_core_base_sx_put(image, offset, attributes);
    x86_core_base_sx_put(image, offset - 4u, segment->base);
    x86_core_base_sx_put(image, offset - 8u, segment->limit);
}

static void x86_core_soft_cpu_smm_restore_segment(const lib_u8 *image, lib_u16 offset,
    x86_core_soft_cpu_data_sreg *segment)
{
    const lib_u32 attributes = x86_core_base_sx_get(image, offset);

    segment->flagValid = (attributes & 0x80u) != 0u;
    segment->dpl = (attributes >> 5u) & 3u;
    segment->base = x86_core_base_sx_get(image, offset - 4u);
    segment->limit = x86_core_base_sx_get(image, offset - 8u);
    if (segment->sregtype <= X86_CORE_SOFT_CPU_SREG_CODE) {
        segment->accessed = (attributes & 1u) != 0u;
        segment->seg.executable = (attributes & 8u) != 0u;
        if (segment->seg.executable) {
            segment->seg.exec.readable = (attributes & 2u) != 0u;
            segment->seg.exec.conform = (attributes & 4u) != 0u;
            segment->seg.exec.defsize = (attributes & 0x4000u) != 0u;
        } else {
            segment->seg.data.writable = (attributes & 2u) != 0u;
            segment->seg.data.expdown = (attributes & 4u) != 0u;
            segment->seg.data.big = (attributes & 0x4000u) != 0u;
        }
    } else segment->sys.type = attributes & 15u;
}

static void x86_core_soft_cpu_smm_build_image(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 *image)
{
    const lib_u32 registers[] = {X86_CORE_SOFT_CPU_STATE.data.eax, X86_CORE_SOFT_CPU_STATE.data.ecx,
        X86_CORE_SOFT_CPU_STATE.data.edx, X86_CORE_SOFT_CPU_STATE.data.ebx, X86_CORE_SOFT_CPU_STATE.data.esp,
        X86_CORE_SOFT_CPU_STATE.data.ebp, X86_CORE_SOFT_CPU_STATE.data.esi, X86_CORE_SOFT_CPU_STATE.data.edi};
    const x86_core_soft_cpu_data_sreg *selectors[] = {&X86_CORE_SOFT_CPU_STATE.data.es, &X86_CORE_SOFT_CPU_STATE.data.cs,
        &X86_CORE_SOFT_CPU_STATE.data.ss, &X86_CORE_SOFT_CPU_STATE.data.ds, &X86_CORE_SOFT_CPU_STATE.data.fs, &X86_CORE_SOFT_CPU_STATE.data.gs,
        &X86_CORE_SOFT_CPU_STATE.data.ldtr, &X86_CORE_SOFT_CPU_STATE.data.tr};
    const x86_core_soft_cpu_data_sreg *descriptors[] = {&X86_CORE_SOFT_CPU_STATE.data.tr, &X86_CORE_SOFT_CPU_STATE.data.idtr,
        &X86_CORE_SOFT_CPU_STATE.data.gdtr, &X86_CORE_SOFT_CPU_STATE.data.ldtr, &X86_CORE_SOFT_CPU_STATE.data.gs, &X86_CORE_SOFT_CPU_STATE.data.fs,
        &X86_CORE_SOFT_CPU_STATE.data.ds, &X86_CORE_SOFT_CPU_STATE.data.ss, &X86_CORE_SOFT_CPU_STATE.data.cs, &X86_CORE_SOFT_CPU_STATE.data.es};

    lib_memory_set(image, 0u, X86_CORE_BASE_SX_IMAGE_BYTES);
    for (lib_u8 index = 0u; index < 8u; ++index) {
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_GPR + index * 4u, registers[index]);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_SELECTOR + index * 4u, selectors[index]->selector);
    }
    for (lib_u8 index = 0u; index < 10u; ++index)
        x86_core_soft_cpu_smm_save_segment(image, X86_CORE_BASE_SX_DESCRIPTOR - index * 12u, descriptors[index]);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR0, X86_CORE_SOFT_CPU_STATE.data.cr0);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR3, X86_CORE_SOFT_CPU_STATE.data.cr3);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_EFLAGS, X86_CORE_SOFT_CPU_STATE.data.eflags);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_EIP, X86_CORE_SOFT_CPU_STATE.data.eip);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_DR6, X86_CORE_SOFT_CPU_STATE.data.dr6);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_DR7, X86_CORE_SOFT_CPU_STATE.data.dr7);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR4, X86_CORE_SOFT_CPU_STATE.data.cr4);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_RESTART, X86_CORE_SOFT_CPU_STATE.data.flagHalt ? 0x00010000u : 0u);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_REVISION, X86_CORE_BASE_SX_REVISION_ID);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_SMBASE, context->smbase);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR2, X86_CORE_SOFT_CPU_STATE.data.cr2);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_CR1, X86_CORE_SOFT_CPU_STATE.data.cr1);
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_PENDING, (lib_u32)context->interrupt_shadow |
        (context->debug_trap_pending ? 0x100u : 0u));
    x86_core_base_sx_put(image, X86_CORE_BASE_SX_DEBUG_CAUSE, context->debug_trap_cause);
    if (context->io_restart_valid) {
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_EIP, context->io_restart_eip);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_ESI, context->io_restart_esi);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_ECX, context->io_restart_ecx);
        x86_core_base_sx_put(image, X86_CORE_BASE_SX_IO_EDI, context->io_restart_edi);
    }
}

static void x86_core_soft_cpu_smm_initialize_segment(x86_core_soft_cpu_data_sreg *segment,
    lib_u16 selector, lib_u32 base)
{
    segment->flagValid = LIB_TRUE;
    segment->selector = selector;
    segment->base = base;
    segment->limit = LIB_UINT32_MAX;
    segment->dpl = 0u;
    segment->accessed = LIB_TRUE;
    segment->seg.executable = segment->sregtype == X86_CORE_SOFT_CPU_SREG_CODE;
    if (segment->seg.executable) {
        segment->seg.exec.defsize = LIB_FALSE;
        segment->seg.exec.conform = LIB_FALSE;
        segment->seg.exec.readable = LIB_TRUE;
    } else {
        segment->seg.data.big = LIB_FALSE;
        segment->seg.data.expdown = LIB_FALSE;
        segment->seg.data.writable = LIB_TRUE;
    }
}

/* The transfer spans are documented. The individual register slots below
 * are an L2 image, including the firmware-observed DR6/DR7 edits. */
static void x86_core_soft_cpu_amd_smm_image_state(lib_u32 *image, x86_core_soft_cpu_data *state, lib_bool restore)
{
    lib_u32 *registers[] = {&state->cr0, &state->eflags, &state->eip,
        &state->edi, &state->esi, &state->ebp, &state->esp, &state->ebx,
        &state->edx, &state->ecx, &state->eax, &state->dr6, &state->dr7};
    x86_core_soft_cpu_data_sreg *segments[] = {&state->tr, &state->ldtr, &state->gs,
        &state->fs, &state->ds, &state->ss, &state->cs, &state->es};
    lib_u32 *extended[] = {&state->cr2, &state->cr3, &state->dr0, &state->dr1,
        &state->dr2, &state->dr3};

    for (lib_u8 i = 0u; i < sizeof(registers) / sizeof(registers[0]); ++i) {
        if (restore) *registers[i] = image[i];
        else image[i] = *registers[i];
    }
    for (lib_u8 i = 0u; i < sizeof(extended) / sizeof(extended[0]); ++i) {
        if (restore) *extended[i] = image[X86_CORE_BASE_SXLV_EXTENDED + i];
        else image[X86_CORE_BASE_SXLV_EXTENDED + i] = *extended[i];
    }
    for (lib_u8 i = 0u; i < sizeof(segments) / sizeof(segments[0]); ++i) {
        x86_core_soft_cpu_data_sreg *segment = segments[i];
        lib_u32 *selector = &image[X86_CORE_BASE_SXLV_SELECTORS + i];
        lib_u32 *descriptor = x86_core_base_sxlv_descriptor(image, i);
        lib_u8 packed[12];

        if (restore) {
            segment->selector = (lib_u16)*selector;
            x86_core_base_sx_put(packed, X86_CORE_BASE_SX_IMAGE_OFFSET + 8u, descriptor[0] >> 8u);
            x86_core_base_sx_put(packed, X86_CORE_BASE_SX_IMAGE_OFFSET + 4u, descriptor[1]);
            x86_core_base_sx_put(packed, X86_CORE_BASE_SX_IMAGE_OFFSET, descriptor[2]);
            x86_core_soft_cpu_smm_restore_segment(packed, X86_CORE_BASE_SX_IMAGE_OFFSET + 8u, segment);
        } else {
            x86_core_soft_cpu_smm_save_segment(packed, X86_CORE_BASE_SX_IMAGE_OFFSET + 8u, segment);
            *selector = segment->selector;
            descriptor[0] = x86_core_base_sx_get(packed, X86_CORE_BASE_SX_IMAGE_OFFSET + 8u) << 8u;
            descriptor[1] = segment->base;
            descriptor[2] = segment->limit;
        }
    }
    if (restore) {
        state->idtr.base = image[X86_CORE_BASE_SXLV_IDTR];
        state->idtr.limit = image[X86_CORE_BASE_SXLV_IDTR + 1u];
        state->gdtr.base = image[X86_CORE_BASE_SXLV_GDTR];
        state->gdtr.limit = image[X86_CORE_BASE_SXLV_GDTR + 1u];
    } else {
        image[X86_CORE_BASE_SXLV_IDTR] = state->idtr.base;
        image[X86_CORE_BASE_SXLV_IDTR + 1u] = state->idtr.limit;
        image[X86_CORE_BASE_SXLV_GDTR] = state->gdtr.base;
        image[X86_CORE_BASE_SXLV_GDTR + 1u] = state->gdtr.limit;
    }
}

static void x86_core_soft_cpu_amd_smm_transfer(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 base, lib_u32 *image, lib_bool restore)
{
    lib_u32 completed_words = 0u;
    for (lib_u16 offset = 0u; offset < X86_CORE_BASE_SXLV_BYTES; offset = x86_core_base_sxlv_next_word(offset)) {
        const lib_u8 shift = (lib_u8)((offset & 2u) * 8u);
        lib_u16 word = (lib_u16)(image[offset / 4u] >> shift);
        if (restore)
            x86_core_soft_cpu_kma_read_physical(context, base + offset, X86_CORE_SOFT_CPU_REFERENCE_OF(word),
                2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u);
        else
            x86_core_soft_cpu_kma_write_physical(context, base + offset, X86_CORE_SOFT_CPU_REFERENCE_OF(word),
                2u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u);
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) break;
        if (restore) image[offset / 4u] |= (lib_u32)word << shift;
        ++completed_words;
    }
    /* Nominal two clocks per completed bus word, without undocumented
     * management microcode latency or physical HP wait states. */
    (void)x86_core_soft_cpu_e_timing_charge(context, completed_words * 2u);
}

static void x86_core_soft_cpu_smm_enter_execution(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 selector, lib_u32 base, lib_u32 offset)
{
    x86_core_soft_cpu_data_sreg *segments[] = {&X86_CORE_SOFT_CPU_STATE.data.es, &X86_CORE_SOFT_CPU_STATE.data.ss,
        &X86_CORE_SOFT_CPU_STATE.data.ds, &X86_CORE_SOFT_CPU_STATE.data.fs, &X86_CORE_SOFT_CPU_STATE.data.gs};

    X86_CORE_SOFT_CPU_STATE.data.eflags = 2u;
    X86_CORE_SOFT_CPU_STATE.data.cr0 &= ~(X86_CORE_BASE_VCPU_CR0_PE | X86_CORE_BASE_VCPU_CR0_EM | X86_CORE_BASE_VCPU_CR0_TS | X86_CORE_BASE_VCPU_CR0_PG);
    X86_CORE_SOFT_CPU_STATE.data.dr6 = 0u;
    X86_CORE_SOFT_CPU_STATE.data.dr7 &= 0x00003000u;
    X86_CORE_SOFT_CPU_STATE.data.eip = offset;
    X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_FALSE;
    x86_core_soft_cpu_smm_initialize_segment(&X86_CORE_SOFT_CPU_STATE.data.cs, selector, base);
    for (lib_u8 index = 0u; index < 5u; ++index)
        x86_core_soft_cpu_smm_initialize_segment(segments[index], 0u, 0u);
    context->debug_trap_pending = LIB_FALSE;
    context->debug_trap_cause = 0u;
    context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE;
    context->nmi_in_service = LIB_TRUE;
    context->wait_state = X86_CORE_SOFT_CPU_WAIT_STATE_NONE;
    context->wait_poll_remaining_ticks = 0u;
    context->shutdown_state = CPU_SHUTDOWN_NONE;
    context->shutdown_requested = LIB_FALSE;
    context->source_repeat_active = LIB_FALSE;
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    x86_core_soft_cpu_execution_invalidate_tlb(context);
}

static void x86_core_soft_cpu_amd_smm_enter(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 image[X86_CORE_BASE_SXLV_DWORDS] = {0};

    x86_core_soft_cpu_amd_smm_image_state(image, &X86_CORE_SOFT_CPU_STATE.data, LIB_FALSE);
    image[X86_CORE_BASE_SXLV_PENDING] = (lib_u32)context->interrupt_shadow |
        (context->nmi_in_service ? 0x100u : 0u) |
        (context->debug_trap_pending ? 0x200u : 0u) |
        (X86_CORE_SOFT_CPU_STATE.data.flagHalt ? 0x400u : 0u);
    image[X86_CORE_BASE_SXLV_DEBUG] = context->debug_trap_cause;
    if (context->io_restart_valid) image[X86_CORE_BASE_SXLV_RESTART] = context->io_restart_eip;
    context->smm_active = LIB_TRUE;
    context->bus->system_management_active(context->bus_context, LIB_TRUE);
    x86_core_soft_cpu_amd_smm_transfer(context, X86_CORE_BASE_SXLV_SAVE_BASE, image, LIB_FALSE);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) return;
    x86_core_soft_cpu_smm_enter_execution(context, 0xf000u, 0xff0000u, 0xfff0u);
    X86_CORE_SOFT_CPU_STATE.data.cs.limit = 0xffffu;
    X86_CORE_SOFT_CPU_STATE.data.dr7 = 0u;
}

static lib_bool x86_core_soft_cpu_smm_enter_pending(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 image[X86_CORE_BASE_SX_IMAGE_BYTES];
    const lib_u32 physical = context->smbase + X86_CORE_BASE_SX_ENTRY + X86_CORE_BASE_SX_IMAGE_OFFSET;
    lib_u64 prefix_service, ticks;
    const lib_bool amd = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV;

    if ((!amd && context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX) ||
        context->smm_active || x86_core_soft_cpu_is_system_waiting(context) ||
        context->stop_requested || context->debug_pause_requested ||
        (context->shutdown_state != CPU_SHUTDOWN_NONE &&
         context->shutdown_state != CPU_SHUTDOWN_SMM) ||
        context->reset_requested != X86_CORE_SOFT_CPU_RESET_NONE ||
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active) return LIB_FALSE;
    context->repeat_compare_flags_valid = LIB_FALSE;
    if (!amd) x86_core_soft_cpu_smm_build_image(context, image);
    /* No ExecInit/prefetch: SMI must work even when the next guest instruction
     * cannot be fetched. The existing finalizer owns any provider failure. */
    x86_core_soft_cpu_exec_boundary(context);
    context->smi_pending = LIB_FALSE;
    if (amd) {
        x86_core_soft_cpu_amd_smm_enter(context);
        return LIB_TRUE;
    }
    x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
    if (context->bus_timing.invalid) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return LIB_TRUE;
    }
    prefix_service = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.bus_service_ticks;
    context->smm_active = LIB_TRUE;
    context->bus->system_management_active(context->bus_context, LIB_TRUE);
    for (lib_u16 remaining = X86_CORE_BASE_SX_IMAGE_BYTES; remaining != 0u; remaining -= 4u) {
        x86_core_soft_cpu_kma_write_physical(context, physical + remaining - 4u,
            (lib_uptr)(image + remaining - 4u), 4u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u);
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) break;
    }
    x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
    if (!x86_core_soft_cpu_80486_smm_cost(context, LIB_TRUE,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == 0u, prefix_service, &ticks)) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return LIB_TRUE;
    }
    if (!x86_core_soft_cpu_timing_add_ticks(&ticks, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_ticks) ||
        !x86_core_soft_cpu_e_timing_charge(context, ticks)) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return LIB_TRUE;
    }
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    x86_core_soft_cpu_bus_clear_observation(context);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) return LIB_TRUE;
    x86_core_soft_cpu_smm_enter_execution(context, 0x3000u, context->smbase, X86_CORE_BASE_SX_ENTRY);
    return LIB_TRUE;
}

static void x86_core_soft_cpu_res3(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 image[X86_CORE_BASE_SXLV_DWORDS] = {0};
    x86_core_soft_cpu_registers candidate = X86_CORE_SOFT_CPU_STATE;
    const lib_u32 base = X86_CORE_SOFT_CPU_STATE.data.es.base + X86_CORE_SOFT_CPU_STATE.data.edi;

    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_AM386SXLV || !context->smm_active)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    if ((base & 1u) || (base & 0xffffu) > 0x10000u - X86_CORE_BASE_SXLV_BYTES)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0u));
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_amd_smm_transfer(context, base, image, LIB_TRUE));
    x86_core_soft_cpu_amd_smm_image_state(image, &candidate.data, LIB_TRUE);
    if ((candidate.data.cr0 & (X86_CORE_BASE_VCPU_CR0_PG | X86_CORE_BASE_VCPU_CR0_PE)) == X86_CORE_BASE_VCPU_CR0_PG)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_SET_EXCEPT_GP(0u));
    candidate.data.eflags = x86_core_soft_cpu_e_eflags_load(context, candidate.data.eflags);
    const lib_u32 pending = image[X86_CORE_BASE_SXLV_PENDING];
    candidate.data.flagHalt = (pending & 0x400u) != 0u;
    X86_CORE_SOFT_CPU_STATE = candidate;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0xffu;
    context->interrupt_shadow = (x86_core_soft_cpu_interrupt_shadow)(pending & 3u);
    context->nmi_in_service = (pending & 0x100u) != 0u;
    context->debug_trap_pending = (pending & 0x200u) != 0u;
    context->debug_trap_cause = image[X86_CORE_BASE_SXLV_DEBUG];
    context->source_repeat_active = LIB_FALSE;
    context->smm_active = LIB_FALSE;
    context->bus->system_management_active(context->bus_context, LIB_FALSE);
    if (context->smi_asserted) context->smi_pending = LIB_TRUE;
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    x86_core_soft_cpu_execution_invalidate_tlb(context);
}

static void x86_core_soft_cpu_smm_failed_restore(x86_core_base_machine_cpu_execution_context *context, lib_bool released)
{
    const lib_u64 fetch = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_fetch_bus_ticks;
    const lib_u64 exit_ticks = released ? 4u : 0u;
    lib_u64 ticks;

    if (!x86_core_soft_cpu_80486_smm_cost(context, LIB_FALSE, LIB_FALSE, fetch, &ticks) ||
        fetch > LIB_UINT64_MAX - ticks || exit_ticks > LIB_UINT64_MAX - ticks - fetch) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    /* Failed RSM does not retire: accepted fetch/restore work is an event
     * prefix, without the successful restore floor or normal-state restart. */
    ticks += fetch + exit_ticks;
    if (!x86_core_soft_cpu_timing_add_ticks(&ticks, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_external_wait_ticks)) {
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
        return;
    }
    (void)x86_core_soft_cpu_e_timing_charge(context, ticks);
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    x86_core_soft_cpu_bus_clear_observation(context);
}

static void x86_core_soft_cpu_rsm(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 image[X86_CORE_BASE_SX_IMAGE_BYTES];
    x86_core_soft_cpu_registers candidate = X86_CORE_SOFT_CPU_STATE;
    lib_u32 *registers[] = {&candidate.data.eax, &candidate.data.ecx,
        &candidate.data.edx, &candidate.data.ebx, &candidate.data.esp,
        &candidate.data.ebp, &candidate.data.esi, &candidate.data.edi};
    x86_core_soft_cpu_data_sreg *selectors[] = {&candidate.data.es, &candidate.data.cs,
        &candidate.data.ss, &candidate.data.ds, &candidate.data.fs, &candidate.data.gs,
        &candidate.data.ldtr, &candidate.data.tr};
    x86_core_soft_cpu_data_sreg *descriptors[] = {&candidate.data.tr, &candidate.data.idtr,
        &candidate.data.gdtr, &candidate.data.ldtr, &candidate.data.gs, &candidate.data.fs,
        &candidate.data.ds, &candidate.data.ss, &candidate.data.cs, &candidate.data.es};
    const lib_u32 physical = context->smbase + X86_CORE_BASE_SX_ENTRY + X86_CORE_BASE_SX_IMAGE_OFFSET;
    lib_u32 smbase, restart, pending;

    if (!context->smm_active) X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
    X86_CORE_SOFT_CPU_ADV;
    for (lib_u16 remaining = X86_CORE_BASE_SX_IMAGE_BYTES; remaining != 0u; remaining -= 4u) {
        x86_core_soft_cpu_kma_read_physical(context, physical + remaining - 4u,
            (lib_uptr)(image + remaining - 4u), 4u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, 0u);
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            x86_core_soft_cpu_smm_failed_restore(context, LIB_FALSE);
            return;
        }
    }
    smbase = x86_core_base_sx_get(image, X86_CORE_BASE_SX_SMBASE);
    candidate.data.cr0 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR0);
    candidate.data.cr4 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR4);
    context->smm_active = LIB_FALSE;
    context->bus->system_management_active(context->bus_context, LIB_FALSE);
    context->nmi_in_service = LIB_FALSE;
    if (!x86_core_base_sx_valid_control(smbase, candidate.data.cr0, candidate.data.cr4)) {
        x86_core_soft_cpu_smm_failed_restore(context, LIB_TRUE);
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            return;
        }
        context->shutdown_state = CPU_SHUTDOWN_SMM;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_execution_raise_exception(context,
            X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN, 0u));
    }
    for (lib_u8 index = 0u; index < 8u; ++index) {
        *registers[index] = x86_core_base_sx_get(image, X86_CORE_BASE_SX_GPR + index * 4u);
        selectors[index]->selector = (lib_u16)x86_core_base_sx_get(image, X86_CORE_BASE_SX_SELECTOR + index * 4u);
    }
    for (lib_u8 index = 0u; index < 10u; ++index)
        x86_core_soft_cpu_smm_restore_segment(image, X86_CORE_BASE_SX_DESCRIPTOR - index * 12u, descriptors[index]);
    candidate.data.cr1 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR1);
    candidate.data.cr2 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR2);
    candidate.data.cr3 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_CR3);
    candidate.data.dr6 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_DR6);
    candidate.data.dr7 = x86_core_base_sx_get(image, X86_CORE_BASE_SX_DR7);
    candidate.data.eip = x86_core_base_sx_get(image, X86_CORE_BASE_SX_EIP);
    candidate.data.eflags = x86_core_soft_cpu_e_eflags_load(context, x86_core_base_sx_get(image, X86_CORE_BASE_SX_EFLAGS));
    candidate.data.flagHalt = LIB_FALSE;
    restart = x86_core_base_sx_get(image, X86_CORE_BASE_SX_RESTART);
    if ((restart & 0xffffu) == 0x00ffu) {
        candidate.data.eip = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_EIP);
        candidate.data.esi = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_ESI);
        candidate.data.ecx = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_ECX);
        candidate.data.edi = x86_core_base_sx_get(image, X86_CORE_BASE_SX_IO_EDI);
    }
    if (restart & 0x00010000u) --candidate.data.eip;
    X86_CORE_SOFT_CPU_STATE = candidate;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0xffu;
    context->smbase = smbase;
    pending = x86_core_base_sx_get(image, X86_CORE_BASE_SX_PENDING);
    context->interrupt_shadow = (x86_core_soft_cpu_interrupt_shadow)(pending & 3u);
    context->debug_trap_pending = (pending & 0x100u) != 0u;
    context->debug_trap_cause = x86_core_base_sx_get(image, X86_CORE_BASE_SX_DEBUG_CAUSE);
    context->source_repeat_active = LIB_FALSE;
    x86_core_soft_cpu_execution_invalidate_prefetch(context);
    x86_core_soft_cpu_execution_invalidate_tlb(context);
}
static void x86_core_soft_cpu_bts_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_bit_rmimm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bts(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_shrd_rm32_r32_i8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_imm(context, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shrd(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    if (X86_CORE_SOFT_CPU_MASK_U8(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm) & 0x1f)
    {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_shrd_rm32_r32_cl(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_shrd(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_STATE.data.cl, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    if (X86_CORE_SOFT_CPU_STATE.data.cl & 0x1f)
    {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_imul_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_imul2(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_lss_r32_m16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 offset;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
    switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
    {
    case 2:
        offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    case 4:
        offset = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.ss, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_btr_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_bit_rmimm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_btr(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_lfs_r32_m16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 offset;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
    switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
    {
    case 2:
        offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    case 4:
        offset = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.fs, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_lgs_r32_m16_32(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u16 selector;
    lib_u32 offset;
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm_ea(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE,
        X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_pair(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
    switch (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE)
    {
    case 2:
        offset = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    case 4:
        offset = X86_CORE_SOFT_CPU_MASK_U32(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm);
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
    selector = X86_CORE_SOFT_CPU_MASK_U16(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm >> (X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8u));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_load_far(context, &X86_CORE_SOFT_CPU_STATE.data.gs, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, selector, offset, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_movzx_r32_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = x86_core_base_cpu_data_field(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 0u, 8u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_movzx_r32_rm16(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = x86_core_base_cpu_data_field(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 0u, 16u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_ins_0f_ba(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_bit_rmimm(context, 0, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr != 4u)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    else
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    switch (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cr)
    {
    case 0:
    case 1:
    case 2:
    case 3:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_undefined_opcode(context));
        break;
    case 4: /* BT_RM32_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bt(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        break;
    case 5: /* BTS_RM32_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bts(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        break;
    case 6: /* BTR_RM32_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_btr(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        break;
    case 7: /* BTC_RM32_I8 */
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_btc(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
        break;
    default:
        X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
        break;
    }
}
static void x86_core_soft_cpu_btc_rm32_r32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_bit_rmimm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rmw(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_btc(context, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, (lib_u32)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.cimm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_bsf_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bscc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8, 1));
    if (!X86_CORE_SOFT_CPU_GET_EFLAGS_ZF)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_bsr_r32_rm32(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_bscc(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE * 8, 0));
    if (!X86_CORE_SOFT_CPU_GET_EFLAGS_ZF)
    {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
    }
}
static void x86_core_soft_cpu_movsx_r32_rm8(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 1));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 1));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 8u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}
static void x86_core_soft_cpu_movsx_r32_rm16(x86_core_base_machine_cpu_execution_context *context)
{
    X86_CORE_SOFT_CPU_ADV;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_d_modrm(context, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, 2));
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_rm(context, 2));
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm = x86_core_base_cpu_data_signed(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm, 16u);
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.rr, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.crm), X86_CORE_SOFT_CPU_GET_OPERAND_SIZE));
}


static lib_u8 x86_core_soft_cpu_exec_prefetch_available(const x86_core_base_machine_cpu_execution_context *context,
    lib_u32 linear)
{
    if ((context->prefetch_expected_valid && linear != context->prefetch_expected_linear) ||
        !context->prefetch_valid || linear < context->prefetch_linear ||
        linear - context->prefetch_linear >= context->prefetch_count) return 0u;
    return context->prefetch_count - (lib_u8)(linear - context->prefetch_linear);
}

static void x86_core_soft_cpu_exec_prefetch(x86_core_base_machine_cpu_execution_context *context, lib_u8 available)
{
    if (available == 0u) {
        lib_u8 prefetch_bytes = context->prefetch_capacity;
        lib_u32 page_bytes = X86_CORE_SOFT_CPU_GET_PAGE_SIZE - x86_core_base_cpu_address_offset(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear);

        x86_core_soft_cpu_execution_invalidate_prefetch(context);
        if (prefetch_bytes > page_bytes) prefetch_bytes = (lib_u8)page_bytes;
        if (X86_CORE_SOFT_CPU_STATE.data.eip <= X86_CORE_SOFT_CPU_STATE.data.cs.limit) {
            const lib_u32 remaining = X86_CORE_SOFT_CPU_STATE.data.cs.limit - X86_CORE_SOFT_CPU_STATE.data.eip;

            if (remaining < prefetch_bytes) prefetch_bytes = (lib_u8)(remaining + 1u);
        }
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear & 1u) && prefetch_bytes > 1u &&
            (prefetch_bytes & 1u) == 0u) --prefetch_bytes;
        context->memory_access_provenance = X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH;
        x86_core_soft_cpu_kma_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.cs, X86_CORE_SOFT_CPU_STATE.data.eip,
            (lib_uptr)context->prefetch_bytes, prefetch_bytes,
            X86_CORE_SOFT_CPU_GET_CPL, 1);
        context->memory_access_provenance = X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA;
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            context->prefetch_linear = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear;
            context->prefetch_count = prefetch_bytes;
            context->prefetch_valid = LIB_TRUE;
            available = prefetch_bytes;
        }
    }
    if (available != 0u) {
        lib_memory_copy(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes, context->prefetch_bytes +
            (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear - context->prefetch_linear), available);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen = available;
    }

}

static void x86_core_soft_cpu_exec_init(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_exec_boundary(context);
    x86_core_soft_cpu_exec_prefetch(context, x86_core_soft_cpu_exec_prefetch_available(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear));
    /* Entry preparation may fetch through this helper, but it does not begin
     * another instruction or replace the pending retirement observation. */
    if (context->instruction_in_progress && context->diagnostic_provider != LIB_NULL &&
        context->diagnostic_provider->record_instruction != LIB_NULL)
    {
        x86_core_soft_cpu_instruction_observation observation;

        x86_core_soft_cpu_execution_copy_observation(context, &observation);
        context->diagnostic_provider->record_instruction(context->diagnostic_context,
            &observation);
    }
}

/* One documented 8080AF format owner serves execution and context preview.
 * Reserved 8080/8085/Z80 aliases are not native x86 prefixes or instructions. */
x86_core_soft_cpu_nec_emulation_form x86_core_soft_cpu_emulation_form(lib_u8 opcode)
{
    if (opcode >= 0x40u && opcode < 0x80u)
        return opcode == 0x76u ? X86_CORE_SOFT_CPU_NEC_EMULATION_HLT : X86_CORE_SOFT_CPU_NEC_EMULATION_MOV;
    if (opcode >= 0x80u && opcode < 0xc0u) return X86_CORE_SOFT_CPU_NEC_EMULATION_ALU;
    if (opcode < 0x40u) {
        switch (opcode & 0xc7u) {
        case 0x04u: return X86_CORE_SOFT_CPU_NEC_EMULATION_INR;
        case 0x05u: return X86_CORE_SOFT_CPU_NEC_EMULATION_DCR;
        case 0x06u: return X86_CORE_SOFT_CPU_NEC_EMULATION_MVI;
        default: break;
        }
        switch (opcode & 0xcfu) {
        case 0x01u: return X86_CORE_SOFT_CPU_NEC_EMULATION_LXI;
        case 0x03u: return X86_CORE_SOFT_CPU_NEC_EMULATION_INX;
        case 0x0bu: return X86_CORE_SOFT_CPU_NEC_EMULATION_DCX;
        case 0x09u: return X86_CORE_SOFT_CPU_NEC_EMULATION_DAD;
        default: break;
        }
        if ((opcode & 0xefu) == 0x02u) return X86_CORE_SOFT_CPU_NEC_EMULATION_STAX;
        if ((opcode & 0xefu) == 0x0au) return X86_CORE_SOFT_CPU_NEC_EMULATION_LDAX;
        if ((opcode & 0xe7u) == 0x07u) return X86_CORE_SOFT_CPU_NEC_EMULATION_ROTATE;
    } else {
        switch (opcode & 0xc7u) {
        case 0xc0u: return X86_CORE_SOFT_CPU_NEC_EMULATION_RETURN;
        case 0xc2u: return X86_CORE_SOFT_CPU_NEC_EMULATION_JUMP;
        case 0xc4u: return X86_CORE_SOFT_CPU_NEC_EMULATION_CALL;
        case 0xc6u: return X86_CORE_SOFT_CPU_NEC_EMULATION_ALUI;
        case 0xc7u: return X86_CORE_SOFT_CPU_NEC_EMULATION_RST;
        default: break;
        }
        if ((opcode & 0xcfu) == 0xc1u) return X86_CORE_SOFT_CPU_NEC_EMULATION_POP;
        if ((opcode & 0xcfu) == 0xc5u) return X86_CORE_SOFT_CPU_NEC_EMULATION_PUSH;
    }
    switch (opcode) {
    case 0x00u: return X86_CORE_SOFT_CPU_NEC_EMULATION_NOP;
    case 0x27u: return X86_CORE_SOFT_CPU_NEC_EMULATION_DAA;
    case 0x2fu: return X86_CORE_SOFT_CPU_NEC_EMULATION_CMA;
    case 0x37u: return X86_CORE_SOFT_CPU_NEC_EMULATION_STC;
    case 0x3fu: return X86_CORE_SOFT_CPU_NEC_EMULATION_CMC;
    case 0x22u: return X86_CORE_SOFT_CPU_NEC_EMULATION_SHLD;
    case 0x2au: return X86_CORE_SOFT_CPU_NEC_EMULATION_LHLD;
    case 0x32u: return X86_CORE_SOFT_CPU_NEC_EMULATION_STA;
    case 0x3au: return X86_CORE_SOFT_CPU_NEC_EMULATION_LDA;
    case 0xc3u: return X86_CORE_SOFT_CPU_NEC_EMULATION_JUMP;
    case 0xc9u: return X86_CORE_SOFT_CPU_NEC_EMULATION_RETURN;
    case 0xcdu: return X86_CORE_SOFT_CPU_NEC_EMULATION_CALL;
    case 0xd3u: case 0xdbu: return X86_CORE_SOFT_CPU_NEC_EMULATION_PORT;
    case 0xe3u: return X86_CORE_SOFT_CPU_NEC_EMULATION_XTHL;
    case 0xe9u: return X86_CORE_SOFT_CPU_NEC_EMULATION_PCHL;
    case 0xebu: return X86_CORE_SOFT_CPU_NEC_EMULATION_XCHG;
    case 0xedu: return X86_CORE_SOFT_CPU_NEC_EMULATION_ESCAPE;
    case 0xf3u: return X86_CORE_SOFT_CPU_NEC_EMULATION_DI;
    case 0xf9u: return X86_CORE_SOFT_CPU_NEC_EMULATION_SPHL;
    case 0xfbu: return X86_CORE_SOFT_CPU_NEC_EMULATION_EI;
    default: return X86_CORE_SOFT_CPU_NEC_EMULATION_RESERVED;
    }
}

static lib_u8 x86_core_soft_cpu_kdf_emulation_length(const lib_u8 *bytes, lib_u8 count)
{
    if (count == 0u) return 0u;
    switch (x86_core_soft_cpu_emulation_form(bytes[0])) {
    case X86_CORE_SOFT_CPU_NEC_EMULATION_RESERVED: return 0u;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_ESCAPE:
        if (count < 2u) return 0u;
        return bytes[1] == 0xfdu ? 2u : bytes[1] == 0xedu ? 3u : 0u;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_LXI: case X86_CORE_SOFT_CPU_NEC_EMULATION_SHLD: case X86_CORE_SOFT_CPU_NEC_EMULATION_LHLD:
    case X86_CORE_SOFT_CPU_NEC_EMULATION_STA: case X86_CORE_SOFT_CPU_NEC_EMULATION_LDA:
    case X86_CORE_SOFT_CPU_NEC_EMULATION_JUMP: case X86_CORE_SOFT_CPU_NEC_EMULATION_CALL: return 3u;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_MVI: case X86_CORE_SOFT_CPU_NEC_EMULATION_ALUI: case X86_CORE_SOFT_CPU_NEC_EMULATION_PORT: return 2u;
    default: return 1u;
    }
}

static lib_u8 x86_core_soft_cpu_exec_preview_scan(const x86_core_base_machine_cpu_execution_context *context,
    const lib_u8 *bytes, lib_u8 count, x86_core_soft_cpu_instruction_lexeme *out_lexeme)
{
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        !(X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) {
        const lib_u8 length = x86_core_soft_cpu_kdf_emulation_length(bytes, count);

        if (length == 0u || count < length) return LIB_FALSE;
        const lib_u8 components = length == 3u && bytes[0] != 0xedu ? 2u : length;
        *out_lexeme = (x86_core_soft_cpu_instruction_lexeme){length, components, LIB_TRUE};
        return LIB_TRUE;
    }
    return x86_core_soft_cpu_instruction_lexeme_scan_with_options(bytes, count,
        context->cpu_profile, X86_CORE_SOFT_CPU_STATE.data.cs.seg.exec.defsize,
        context->cpu_80386_cr_mov_ignores_mod, out_lexeme);
}

lib_u8 x86_core_soft_cpu_execution_preview_lexeme(
    const x86_core_base_machine_cpu_execution_context *context,
    x86_core_soft_cpu_instruction_lexeme *out_lexeme)
{
    x86_core_base_machine_cpu_execution_context preview;
    x86_core_soft_cpu_registers preview_cpu;
    x86_core_soft_cpu_instruction preview_instructions;
    lib_u32 linear;
    lib_u8 available;

    if (out_lexeme == LIB_NULL) return LIB_FALSE;
    *out_lexeme = (x86_core_soft_cpu_instruction_lexeme) { 0u, 0u, LIB_FALSE };
    if (context == LIB_NULL || context->cpu == LIB_NULL ||
        context->instructions == LIB_NULL || context->bus == LIB_NULL ||
        context->bus->read_memory == LIB_NULL) {
        return LIB_FALSE;
    }
    linear = X86_CORE_SOFT_CPU_STATE.data.cs.base + X86_CORE_SOFT_CPU_STATE.data.eip;
    available = x86_core_soft_cpu_exec_prefetch_available(context, linear);
    if (available != 0u && x86_core_soft_cpu_exec_preview_scan(context,
            context->prefetch_bytes + (linear - context->prefetch_linear),
            available, out_lexeme)) return LIB_TRUE;

    preview_cpu = *context->cpu;
    /* Fetch initializes the opcode record. Preserve lock eligibility for
     * span reads and keep all memory accounting local to the preview. */
    preview_instructions.data.memory_lock_active = context->instructions->data.memory_lock_active;
    preview_instructions.data.access_timing = (x86_core_soft_cpu_access_timing){0};
    {
        /* Fetch uses the bus binding and prefetch state, not retirement,
         * repeat or write-buffer state. Cache and TLB reads borrow the owner. */
        const lib_size bus = lib_offsetof(x86_core_base_machine_cpu_execution_context, timing_bus_active);
        const lib_size end = lib_offsetof(x86_core_base_machine_cpu_execution_context, instruction_task_checkpoint);
        const lib_size fetch = lib_offsetof(x86_core_base_machine_cpu_execution_context, memory_access_provenance);

        lib_memory_copy((lib_u8 *)&preview + bus, (const lib_u8 *)context + bus, end - bus);
        lib_memory_copy((lib_u8 *)&preview + fetch, (const lib_u8 *)context + fetch,
            sizeof(preview) - fetch);
    }
    preview.cpu = &preview_cpu;
    preview.instructions = &preview_instructions;
    preview.diagnostic_provider = LIB_NULL;
    preview.diagnostic_context = LIB_NULL;
    preview.preview_mode = LIB_TRUE;
    preview.preview_memory_source = context;
    x86_core_soft_cpu_exec_fetch_boundary(&preview);
    x86_core_soft_cpu_exec_prefetch(&preview, available);
    if (preview_instructions.data.except) return LIB_FALSE;
    for (;;) {
        lib_u8 byte;
        lib_u32 offset;

        if (preview_instructions.data.oplen != available &&
            x86_core_soft_cpu_exec_preview_scan(&preview, preview_instructions.data.opcodes,
                preview_instructions.data.oplen, out_lexeme)) return LIB_TRUE;
        if (preview_instructions.data.oplen >= sizeof(preview_instructions.data.opcodes))
            return LIB_FALSE;
        offset = preview_instructions.data.receip + preview_instructions.data.oplen;
        if (!x86_core_soft_cpu_profile_has_protected_architecture(preview.cpu_profile))
            offset = X86_CORE_SOFT_CPU_MASK_U16(offset);
        x86_core_soft_cpu_s_read_cs(&preview, offset, (lib_uptr)&byte, 1u);
        if (preview_instructions.data.except) return LIB_FALSE;
    }
}

static lib_u32 x86_core_soft_cpu_debug_breakpoint_address(lib_u8 index,
    const x86_core_soft_cpu_registers *cpu)
{
    switch (index) {
    case 0u: return cpu->data.dr0;
    case 1u: return cpu->data.dr1;
    case 2u: return cpu->data.dr2;
    case 3u: return cpu->data.dr3;
    default: return 0u;
    }
}

static lib_u8 x86_core_soft_cpu_debug_breakpoint_enabled(lib_u8 index,
    const x86_core_soft_cpu_registers *cpu)
{
    lib_u32 enable_mask = ((lib_u32)1u << (index * 2u)) |
        ((lib_u32)1u << (index * 2u + 1u));

    return (cpu->data.dr7 & enable_mask) != 0u;
}

static lib_u8 x86_core_soft_cpu_debug_breakpoint_length(lib_u8 length)
{
    switch (length) {
    case 0u: return 1u;
    case 1u: return 2u;
    case 3u: return 4u;
    default: return 0u;
    }
}

static lib_u32 x86_core_soft_cpu_debug_match_instruction_breakpoint(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 *matched)
{
    lib_u32 enabled = 0u;
    lib_u8 index;

    *matched = 0u;
    if ((X86_CORE_SOFT_CPU_STATE.data.dr7 & 0xffu) == 0u ||
        !x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) ||
        context->debug_rf_before || context->debug_segment_shadow_before) return 0u;
    for (index = 0u; index < 4u; ++index) {
        lib_u32 control = (X86_CORE_SOFT_CPU_STATE.data.dr7 >> (16u + index * 4u)) &
            0x0fu;

        if ((control & 3u) != 0u || (control >> 2u) != 0u ||
            x86_core_soft_cpu_debug_breakpoint_address(index, &X86_CORE_SOFT_CPU_STATE) !=
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear) continue;
        *matched |= (lib_u32)1u << index;
        if (x86_core_soft_cpu_debug_breakpoint_enabled(index, &X86_CORE_SOFT_CPU_STATE)) {
            enabled |= (lib_u32)1u << index;
        }
    }
    return enabled;
}

static lib_u32 x86_core_soft_cpu_debug_match_data_breakpoint(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 *matched)
{
    lib_u32 enabled = 0u;
    lib_u8 index;
    lib_u16 access_index;

    *matched = 0u;
    if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) ||
        (X86_CORE_SOFT_CPU_STATE.data.dr7 & 0xffu) == 0u) return 0u;
    for (access_index = 0u; access_index < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.msize;
        ++access_index) {
        const x86_core_soft_cpu_instruction_data_memory *access =
            &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.mem[access_index];

        for (index = 0u; index < 4u; ++index) {
            lib_u32 control =
                (X86_CORE_SOFT_CPU_STATE.data.dr7 >> (16u + index * 4u)) & 0x0fu;
            lib_u8 rw = control & 3u;
            lib_u8 length = x86_core_soft_cpu_debug_breakpoint_length(control >> 2u);
            lib_u64 address;
            lib_u64 first;
            lib_u64 last;

            if (access->byte == 0u || rw == 0u || rw == 2u ||
                (rw == 1u && !access->flagWrite) ||
                length == 0u) continue;
            address = x86_core_soft_cpu_debug_breakpoint_address(index, &X86_CORE_SOFT_CPU_STATE) &
                ~(lib_u32)(length - 1u);
            first = access->linear;
            last = first + access->byte - 1u;
            if (last < address || first >= address + length) continue;
            *matched |= (lib_u32)1u << index;
            if (x86_core_soft_cpu_debug_breakpoint_enabled(index, &X86_CORE_SOFT_CPU_STATE)) {
                enabled |= (lib_u32)1u << index;
            }
        }
    }
    return enabled;
}

static void x86_core_soft_cpu_debug_schedule_trap(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 cause)
{
    if (cause == 0u) return;
    X86_CORE_SOFT_CPU_STATE.data.dr6 |= cause;
    context->debug_trap_pending = LIB_TRUE;
    context->debug_trap_cause |= cause;
}

static void x86_core_soft_cpu_debug_complete_instruction(
    x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode)
{
    lib_u32 cause;
    lib_u32 matched = 0u;

    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except || context->instruction_software_entry) return;
    cause = context->interrupt_shadow == X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT ?
        0u : x86_core_soft_cpu_debug_match_data_breakpoint(context, &matched);
    if (cause != 0u) X86_CORE_SOFT_CPU_STATE.data.dr6 |= matched;
    /* Explicit interrupt and task entry suppress the outgoing step trap;
     * ordinary completion uses TF sampled before execution, including POPF. */
    if (context->debug_tf_before && !context->instruction_task_switched &&
        context->interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT &&
        opcode != 0xf1u && opcode != 0xccu && opcode != 0xcdu && !(opcode == 0xceu &&
            X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eflags,
                X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF))) cause |= X86_CORE_SOFT_CPU_VCPU_DR6_BS;
    x86_core_soft_cpu_debug_schedule_trap(context, cause);
    if (context->debug_rf_before && opcode != 0xcfu && opcode != 0x9du &&
        !context->instruction_task_switched) X86_CORE_SOFT_CPU_CLR_EFLAGS_RF;
}

static void x86_core_soft_cpu_debug_deliver_trap(x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_registers trap_cpu;
    lib_u32 cause;

    if (!context->debug_trap_pending ||
        context->interrupt_shadow == X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT) return;
    cause = context->debug_trap_cause;
    context->debug_trap_pending = LIB_FALSE;
    context->debug_trap_cause = 0u;
    trap_cpu = X86_CORE_SOFT_CPU_STATE;
    /* PRM Table 9-2: this trap precedes a fault fetching the next instruction. */
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ||
        context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) x86_core_soft_cpu_exec_boundary(context);
    else x86_core_soft_cpu_exec_init(context);
    /* The completed instruction's size does not select an exception frame. */
    x86_core_soft_cpu_e_except_n(context, 0x01u, 2u);
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except && context->diagnostic_provider !=
        LIB_NULL && context->diagnostic_provider->record_delivered_exception !=
        LIB_NULL) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = X86_CORE_BASE_VCPUINS_EXCEPT_DB;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = cause;
        x86_core_soft_cpu_diagnostic_publish_snapshot(
            context->diagnostic_provider->record_delivered_exception,
            context->diagnostic_context, &trap_cpu, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE);
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0u;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = 0u;
    }
    x86_core_soft_cpu_exec_final(context);
}
static lib_u8 x86_core_soft_cpu_e_exception_vector(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 exception)
{
    const lib_u32 supported = X86_CORE_BASE_VCPUINS_EXCEPT_DE | X86_CORE_BASE_VCPUINS_EXCEPT_DB |
        X86_CORE_BASE_VCPUINS_EXCEPT_BR | X86_CORE_BASE_VCPUINS_EXCEPT_UD | X86_CORE_BASE_VCPUINS_EXCEPT_NM |
        X86_CORE_BASE_VCPUINS_EXCEPT_DF | X86_CORE_BASE_VCPUINS_EXCEPT_09 | X86_CORE_BASE_VCPUINS_EXCEPT_TS |
        X86_CORE_BASE_VCPUINS_EXCEPT_NP | X86_CORE_BASE_VCPUINS_EXCEPT_SS | X86_CORE_BASE_VCPUINS_EXCEPT_GP |
        X86_CORE_BASE_VCPUINS_EXCEPT_PF | X86_CORE_BASE_VCPUINS_EXCEPT_MF | X86_CORE_BASE_VCPUINS_EXCEPT_AC;
    lib_u8 vector;

    if ((exception & supported) == 0u) return 0xffu;
    /* Unsupported NEC forms are diagnostics, not an invented hardware INT 6. */
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        exception == X86_CORE_BASE_VCPUINS_EXCEPT_UD) return 0xffu;
    for (vector = 0u; vector <= 17u; ++vector) {
        if (exception != (1u << vector)) continue;
        /* Earlier chips have no protected-mode delivery or vectors 8-16,
         * except the 8087 WAIT-error interface, which reports #MF through
         * the real-mode vector-16 table.  A strict unsupported-op diagnostic
         * is not hardware INT 6. */
        if (!x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile) &&
            (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PE) ||
             (vector >= 8u && exception != X86_CORE_BASE_VCPUINS_EXCEPT_MF)))
            return 0xffu;
        if (!x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile) &&
            vector >= 5u && exception != X86_CORE_BASE_VCPUINS_EXCEPT_MF)
            return 0xffu;
        if (!x86_core_soft_cpu_profile_has_32bit_architecture(context->cpu_profile) &&
            vector == 14u) return 0xffu;
        if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80486SX &&
            vector == 17u) return 0xffu;
        if (!X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PE) &&
            (vector == 9u || vector == 10u || vector == 11u || vector == 14u))
            return 0xffu;
        return vector;
    }
    return 0xffu;
}

static void x86_core_soft_cpu_e_mark_instruction_fault_delivered(
    x86_core_base_machine_cpu_execution_context *context)
{
    if (context != LIB_NULL && context->instruction_in_progress)
        context->instruction_fault_delivered = LIB_TRUE;
}

static void x86_core_soft_cpu_execution_deliver_exception(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 next_eip)
{
    x86_core_soft_cpu_registers fault_cpu;
    lib_u32 active, code, secondary, secondary_code;
    lib_u8 vector;

    /* NEC synchronous divide/index entry may still complete its combined
     * instruction row; only a failed delivery owns an accepted-work prefix. */
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 ||
        (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except != X86_CORE_BASE_VCPUINS_EXCEPT_DE &&
         X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except != X86_CORE_BASE_VCPUINS_EXCEPT_BR))
        x86_core_soft_cpu_e_timing_failed_prefix(context);
    fault_cpu = context->instruction_task_switched ?
        context->instruction_task_checkpoint : X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu;
    if (context->repeat_compare_flags_valid &&
        X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except,
            X86_CORE_BASE_VCPUINS_EXCEPT_GP | X86_CORE_BASE_VCPUINS_EXCEPT_SS | X86_CORE_BASE_VCPUINS_EXCEPT_PF | X86_CORE_BASE_VCPUINS_EXCEPT_AC))
        fault_cpu.data.eflags = context->repeat_compare_flags;
    context->repeat_compare_flags_valid = LIB_FALSE;
    active = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    code = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode;
    if (active == X86_CORE_BASE_VCPUINS_EXCEPT_DB) fault_cpu.data.dr6 = X86_CORE_SOFT_CPU_STATE.data.dr6;
    if (active == X86_CORE_BASE_VCPUINS_EXCEPT_PF) fault_cpu.data.cr2 = X86_CORE_SOFT_CPU_STATE.data.cr2;

    for (;;) {
        if (active == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) {
            X86_CORE_SOFT_CPU_STATE = fault_cpu;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = active;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = code;
            if (context->diagnostic_provider != LIB_NULL &&
                context->diagnostic_provider->record_delivered_exception != LIB_NULL)
                x86_core_soft_cpu_diagnostic_publish_snapshot(
                    context->diagnostic_provider->record_delivered_exception,
                    context->diagnostic_context, &fault_cpu, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE);
            x86_core_soft_cpu_execution_request_shutdown(context);
            x86_core_soft_cpu_e_mark_instruction_fault_delivered(context);
            return;
        }
        vector = x86_core_soft_cpu_e_exception_vector(context, active);
        if (vector == 0xffu) break;
        X86_CORE_SOFT_CPU_STATE = fault_cpu;
        /* NEC divide/index software interrupts save the following PC. */
        if ((active == X86_CORE_BASE_VCPUINS_EXCEPT_DE &&
             !x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile)) ||
            (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
             (active == X86_CORE_BASE_VCPUINS_EXCEPT_DE || active == X86_CORE_BASE_VCPUINS_EXCEPT_BR)))
            X86_CORE_SOFT_CPU_STATE.data.eip = next_eip;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = active;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = code;
        /* Exceptions do not inherit the interrupted instruction's override.
         * Protected entry selects its own gate/TSS width. */
        x86_core_soft_cpu_e_except_n(context, vector, 2u);
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = active;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = code;
            if (context->diagnostic_provider != LIB_NULL &&
                context->diagnostic_provider->record_delivered_exception != LIB_NULL)
                x86_core_soft_cpu_diagnostic_publish_snapshot(
                    context->diagnostic_provider->record_delivered_exception,
                    context->diagnostic_context, &fault_cpu, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE);
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0u;
            if (!context->instruction_software_entry)
                x86_core_soft_cpu_e_mark_instruction_fault_delivered(context);
            return;
        }
        secondary = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
        secondary_code = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode;
        if (context->instruction_task_switched)
            fault_cpu = context->instruction_task_checkpoint;
        if (secondary == X86_CORE_BASE_VCPUINS_EXCEPT_PF)
            fault_cpu.data.cr2 = X86_CORE_SOFT_CPU_STATE.data.cr2;
        if (secondary == X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) {
            active = secondary;
            code = secondary_code;
            continue;
        }
        /* A failed provider is not an architectural second exception. */
        if (x86_core_soft_cpu_e_exception_vector(context, secondary) == 0xffu) {
            active = secondary;
            code = secondary_code;
            break;
        }
        if (active == X86_CORE_BASE_VCPUINS_EXCEPT_DF) {
            active = X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN;
            code = 0u;
            continue;
        }
        if (x86_core_soft_cpu_exception_requires_double_fault(context->cpu_profile, active, secondary)) {
            active = X86_CORE_BASE_VCPUINS_EXCEPT_DF;
            code = 0u;
        } else {
            active = secondary;
            code = secondary_code;
        }
    }
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
        x86_core_soft_cpu_e_timing_failed_prefix(context);
    X86_CORE_SOFT_CPU_STATE = fault_cpu;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = active;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = code;
    if (context->diagnostic_provider != LIB_NULL &&
        context->diagnostic_provider->record_fault != LIB_NULL)
        x86_core_soft_cpu_diagnostic_publish_snapshot(
            context->diagnostic_provider->record_fault,
            context->diagnostic_context, &fault_cpu, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE);
    x86_core_soft_cpu_execution_request_stop(context);
}
static void x86_core_soft_cpu_exec_final(x86_core_base_machine_cpu_execution_context *context)
{
    const lib_u32 next_eip = X86_CORE_SOFT_CPU_STATE.data.eip;

    /* NEC BUSLOCK spans the whole repeated block, not a host execution slice. */
    if (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 ||
        !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop || X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except != 0u)
        x86_core_soft_cpu_bus_complete_memory_lock(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except == 0u);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop) {
        X86_CORE_SOFT_CPU_STATE.data.cs = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.cs;
        X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip;
    }
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop)
            context->repeat_compare_flags_valid = LIB_FALSE;
        return;
    }
    x86_core_soft_cpu_execution_deliver_exception(context, next_eip);
}
static lib_u8 *x86_core_soft_cpu_nec_byte_register(x86_core_base_machine_cpu_execution_context *context, lib_u8 reg)
{
    switch (reg) {
    case 0u: return &X86_CORE_SOFT_CPU_STATE.data.ch;
    case 1u: return &X86_CORE_SOFT_CPU_STATE.data.cl;
    case 2u: return &X86_CORE_SOFT_CPU_STATE.data.dh;
    case 3u: return &X86_CORE_SOFT_CPU_STATE.data.dl;
    case 4u: return &X86_CORE_SOFT_CPU_STATE.data.bh;
    case 5u: return &X86_CORE_SOFT_CPU_STATE.data.bl;
    default: return &X86_CORE_SOFT_CPU_STATE.data.al;
    }
}

static lib_u16 *x86_core_soft_cpu_nec_pair_register(x86_core_base_machine_cpu_execution_context *context, lib_u8 reg)
{
    switch (reg) {
    case 0u: return &X86_CORE_SOFT_CPU_STATE.data.cx;
    case 1u: return &X86_CORE_SOFT_CPU_STATE.data.dx;
    case 2u: return &X86_CORE_SOFT_CPU_STATE.data.bx;
    default: return &X86_CORE_SOFT_CPU_STATE.data.bp;
    }
}

/* M uses the pre-operation HL, including MOV H,M and MOV M,L. All data,
 * including the independent emulation stack, uses the existing DS bus. */
static void x86_core_soft_cpu_nec_read_operand(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 reg, lib_u16 address, lib_u8 *value)
{
    if (reg == 6u)
        x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds, address, (lib_uptr)value, 1u);
    else *value = *x86_core_soft_cpu_nec_byte_register(context, reg);
}

static void x86_core_soft_cpu_nec_write_operand(x86_core_base_machine_cpu_execution_context *context,
    lib_u8 reg, lib_u16 address, lib_u8 value)
{
    if (reg == 6u)
        x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds, address, (lib_uptr)&value, 1u);
    else x86_core_soft_cpu_kma_write_ref(context, (lib_uptr)x86_core_soft_cpu_nec_byte_register(context, reg),
        (lib_uptr)&value, 1u);
}

/* 8080 logical addresses wrap at 16 bits between the two byte operations.
 * The physical lane/acceptance/failure owner remains _m_*_logical. */
static void x86_core_soft_cpu_nec_data_word(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 address, lib_u16 *value, lib_bool write)
{
    lib_u8 low = (lib_u8)*value, high = (lib_u8)(*value >> 8u);
    if (write) {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            address, (lib_uptr)&low, 1u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            (lib_u16)(address + 1u), (lib_uptr)&high, 1u));
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            address, (lib_uptr)&low, 1u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            (lib_u16)(address + 1u), (lib_uptr)&high, 1u));
        *value = (lib_u16)(low | ((lib_u16)high << 8u));
    }
}

static void x86_core_soft_cpu_nec_stack(x86_core_base_machine_cpu_execution_context *context,
    lib_u16 *value, lib_bool push)
{
    lib_u16 next;
    if (push) {
        const lib_u8 high = (lib_u8)(*value >> 8u), low = (lib_u8)*value;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            (lib_u16)(X86_CORE_SOFT_CPU_STATE.data.bp - 1u), (lib_uptr)&high, 1u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            (lib_u16)(X86_CORE_SOFT_CPU_STATE.data.bp - 2u), (lib_uptr)&low, 1u));
        next = (lib_u16)(X86_CORE_SOFT_CPU_STATE.data.bp - 2u);
    } else {
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_data_word(context, X86_CORE_SOFT_CPU_STATE.data.bp, value, LIB_FALSE));
        next = (lib_u16)(X86_CORE_SOFT_CPU_STATE.data.bp + 2u);
    }
    x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp),
        (lib_uptr)&next, 2u);
}

static void x86_core_soft_cpu_nec_commit_flags(x86_core_base_machine_cpu_execution_context *context,
    lib_u32 before, lib_u32 mask)
{
    X86_CORE_SOFT_CPU_STATE.data.eflags = (before & ~(mask | 0x2au)) |
        (X86_CORE_SOFT_CPU_STATE.data.eflags & mask) | 2u;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf &= ~mask;
}

lib_bool x86_core_soft_cpu_emulation_condition(lib_u32 state, lib_u8 condition)
{
    static const lib_u16 flags[] = {X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF,
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF};
    return !!(state & flags[condition >> 1u]) == !!(condition & 1u);
}

static void x86_core_soft_cpu_nec_emulation(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 code[3];
    lib_u8 length, value = 0u;
    lib_u16 word = 0u;
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip,
        (lib_uptr)code, 1u));
    if (code[0] == 0xedu)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip + 1u,
            (lib_uptr)(code + 1u), 1u));
    length = x86_core_soft_cpu_kdf_emulation_length(code, code[0] == 0xedu ? 2u : 1u);
    if (length == 0u) {
        x86_core_soft_cpu_undefined_opcode(context);
        return;
    }
    for (lib_u8 byte = code[0] == 0xedu ? 2u : 1u; byte < length; ++byte)
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip + byte,
            (lib_uptr)(code + byte), 1u));
    const x86_core_soft_cpu_nec_emulation_form form = x86_core_soft_cpu_emulation_form(code[0]);
    /* These existing instructions own their own one-byte advance and shared
     * interrupt-shadow/standby behavior, in both CPU modes. */
    if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_HLT) { x86_core_soft_cpu_hlt(context); return; }
    if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_EI) { x86_core_soft_cpu_sti(context); return; }
    if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_DI) { x86_core_soft_cpu_cli(context); return; }
    for (lib_u8 byte = 0u; byte < length; ++byte) X86_CORE_SOFT_CPU_ADV;
    const lib_u32 before = X86_CORE_SOFT_CPU_STATE.data.eflags;
    const lib_u16 address = X86_CORE_SOFT_CPU_STATE.data.bx;
    const lib_u8 reg = (code[0] >> 3u) & 7u, pair = (code[0] >> 4u) & 3u;
    if (length == 3u) word = (lib_u16)(code[1] | ((lib_u16)code[2] << 8u));
    switch (form) {
    case X86_CORE_SOFT_CPU_NEC_EMULATION_NOP: break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_MOV:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_read_operand(context, code[0] & 7u, address, &value));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, reg, address, value));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_MVI:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, reg, address, code[1]));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_LXI:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, (lib_uptr)x86_core_soft_cpu_nec_pair_register(context, pair),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_STAX:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            *x86_core_soft_cpu_nec_pair_register(context, pair), X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_LDAX:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds,
            *x86_core_soft_cpu_nec_pair_register(context, pair), (lib_uptr)&value, 1u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address, value));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_INX: case X86_CORE_SOFT_CPU_NEC_EMULATION_DCX:
        word = (lib_u16)(*x86_core_soft_cpu_nec_pair_register(context, pair) +
            (form == X86_CORE_SOFT_CPU_NEC_EMULATION_INX ? 1 : -1));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, (lib_uptr)x86_core_soft_cpu_nec_pair_register(context, pair),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_DAD:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, address, *x86_core_soft_cpu_nec_pair_register(context, pair), 16u));
        word = (lib_u16)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx),
            (lib_uptr)&word, 2u));
        x86_core_soft_cpu_nec_commit_flags(context, before, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_INR: case X86_CORE_SOFT_CPU_NEC_EMULATION_DCR:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_read_operand(context, reg, address, &value));
        if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_INR)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_inc(context, value, 8u));
        else {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_dec(context, value, 8u));
            X86_CORE_SOFT_CPU_STATE.data.eflags ^= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
        }
        x86_core_soft_cpu_nec_commit_flags(context, before, 0xd4u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, reg, address,
            (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_ALU: case X86_CORE_SOFT_CPU_NEC_EMULATION_ALUI: {
        static void (*const arithmetic[])(x86_core_base_machine_cpu_execution_context *, lib_u64, lib_u64, lib_u8) = {
            x86_core_soft_cpu_a_add, x86_core_soft_cpu_a_adc, x86_core_soft_cpu_a_sub, x86_core_soft_cpu_a_sbb, x86_core_soft_cpu_a_and, x86_core_soft_cpu_a_xor, x86_core_soft_cpu_a_or, x86_core_soft_cpu_a_cmp
        };
        const lib_u8 accumulator = X86_CORE_SOFT_CPU_STATE.data.al;
        if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_ALUI) value = code[1];
        else X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_read_operand(context, code[0] & 7u, address, &value));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(arithmetic[reg](context, accumulator, value, 8u));
        /* 8080 subtraction exposes nibble carry, not x86 auxiliary borrow.
         * 8080 AND differs from both x86 and 8085. */
        if (reg == 2u || reg == 3u || reg == 7u) X86_CORE_SOFT_CPU_STATE.data.eflags ^= X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF;
        else if (reg == 4u)
            X86_CORE_SOFT_CPU_BIT_MAKE(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF, (accumulator | value) & 8u);
        else if (reg == 5u || reg == 6u) X86_CORE_SOFT_CPU_CLR_EFLAGS_AF;
        x86_core_soft_cpu_nec_commit_flags(context, before, 0xd5u);
        if (reg != 7u)
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address,
                (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result));
        break;
    }
    case X86_CORE_SOFT_CPU_NEC_EMULATION_ROTATE:
        switch ((code[0] >> 3u) & 3u) {
        case 0u: x86_core_soft_cpu_a_rol(context, X86_CORE_SOFT_CPU_STATE.data.al, 1u, 8u); break;
        case 1u: x86_core_soft_cpu_a_ror(context, X86_CORE_SOFT_CPU_STATE.data.al, 1u, 8u); break;
        case 2u: x86_core_soft_cpu_a_rcl(context, X86_CORE_SOFT_CPU_STATE.data.al, 1u, 8u); break;
        default: x86_core_soft_cpu_a_rcr(context, X86_CORE_SOFT_CPU_STATE.data.al, 1u, 8u); break;
        }
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) return;
        x86_core_soft_cpu_nec_commit_flags(context, before, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address,
            (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_DAA: {
        const lib_u8 accumulator = X86_CORE_SOFT_CPU_STATE.data.al;
        const lib_u8 correction =
            ((accumulator & 15u) > 9u || (before & X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF) ? 6u : 0u) |
            (accumulator > 0x99u || (before & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF) ? 0x60u : 0u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_a_add(context, accumulator, correction, 8u));
        X86_CORE_SOFT_CPU_STATE.data.eflags |= before & X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF;
        x86_core_soft_cpu_nec_commit_flags(context, before, 0xd5u);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address,
            (lib_u8)X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.result));
        break;
    }
    case X86_CORE_SOFT_CPU_NEC_EMULATION_CMA:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address, (lib_u8)~X86_CORE_SOFT_CPU_STATE.data.al));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_STC: X86_CORE_SOFT_CPU_SET_EFLAGS_CF; break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_CMC: X86_CORE_SOFT_CPU_STATE.data.eflags ^= X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF; break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_SHLD:
        {
            lib_u16 data = address;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_data_word(context, word, &data, LIB_TRUE));
        }
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_LHLD:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_data_word(context, word, &word, LIB_FALSE));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_STA:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_write_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds, word,
            X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_LDA:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_m_read_logical(context, &X86_CORE_SOFT_CPU_STATE.data.ds, word, (lib_uptr)&value, 1u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address, value));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_JUMP: case X86_CORE_SOFT_CPU_NEC_EMULATION_CALL:
        if (code[0] == 0xc3u || code[0] == 0xcdu ||
            x86_core_soft_cpu_emulation_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, reg)) {
            if (form == X86_CORE_SOFT_CPU_NEC_EMULATION_CALL) {
                lib_u16 next = (lib_u16)X86_CORE_SOFT_CPU_STATE.data.eip;
                X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_stack(context, &next, LIB_TRUE));
            }
            X86_CORE_SOFT_CPU_STATE.data.eip = word;
        }
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_RETURN:
        if (code[0] == 0xc9u || x86_core_soft_cpu_emulation_condition(X86_CORE_SOFT_CPU_STATE.data.eflags, reg)) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_stack(context, &word, LIB_FALSE));
            X86_CORE_SOFT_CPU_STATE.data.eip = word;
        }
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_RST:
        word = (lib_u16)X86_CORE_SOFT_CPU_STATE.data.eip;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_stack(context, &word, LIB_TRUE));
        X86_CORE_SOFT_CPU_STATE.data.eip = code[0] & 0x38u;
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_PUSH:
        word = pair == 3u ? (lib_u16)(((lib_u16)X86_CORE_SOFT_CPU_STATE.data.al << 8u) |
            (before & 0xd5u) | 2u) : *x86_core_soft_cpu_nec_pair_register(context, pair);
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_stack(context, &word, LIB_TRUE));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_POP:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_stack(context, &word, LIB_FALSE));
        if (pair == 3u) {
            X86_CORE_SOFT_CPU_STATE.data.eflags = (before & ~0xffu) | (word & 0xd5u) | 2u;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.udf &= ~0xd5u;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_write_operand(context, 7u, address, (lib_u8)(word >> 8u)));
        } else X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, (lib_uptr)x86_core_soft_cpu_nec_pair_register(context, pair),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_XTHL:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_data_word(context, X86_CORE_SOFT_CPU_STATE.data.bp, &word, LIB_FALSE));
        {
            lib_u16 data = address;
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_nec_data_word(context, X86_CORE_SOFT_CPU_STATE.data.bp, &data, LIB_TRUE));
        }
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_PCHL: X86_CORE_SOFT_CPU_STATE.data.eip = address; break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_XCHG:
        word = X86_CORE_SOFT_CPU_STATE.data.dx;
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.dx),
            (lib_uptr)&address, 2u));
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bx),
            (lib_uptr)&word, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_SPHL:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_kma_write_ref(context, X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.bp),
            (lib_uptr)&address, 2u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_PORT:
        X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_p_transfer(context, code[0] != 0xdbu, code[1],
            X86_CORE_SOFT_CPU_REFERENCE_OF(X86_CORE_SOFT_CPU_STATE.data.al), 1u));
        break;
    case X86_CORE_SOFT_CPU_NEC_EMULATION_ESCAPE:
        if (length == 3u) {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_ser_int_real(context, code[2], 2u, LIB_FALSE));
        } else {
            X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(x86_core_soft_cpu_e_iret(context, 2u));
            context->nec_md_write_enabled = LIB_FALSE;
        }
        break;
    default: X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN;
    }
}

static void x86_core_soft_cpu_dispatch_primary(x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode)
{
    if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.dispatch_initialized) return;
    switch (opcode) {
    case 0x00: x86_core_soft_cpu_add_rm8_r8(context); break;
    case 0x01: x86_core_soft_cpu_add_rm32_r32(context); break;
    case 0x02: x86_core_soft_cpu_add_r8_rm8(context); break;
    case 0x03: x86_core_soft_cpu_add_r32_rm32(context); break;
    case 0x04: x86_core_soft_cpu_add_al_i8(context); break;
    case 0x05: x86_core_soft_cpu_add_eax_i32(context); break;
    case 0x06: x86_core_soft_cpu_push_es(context); break;
    case 0x07: x86_core_soft_cpu_pop_es(context); break;
    case 0x08: x86_core_soft_cpu_or_rm8_r8(context); break;
    case 0x09: x86_core_soft_cpu_or_rm32_r32(context); break;
    case 0x0a: x86_core_soft_cpu_or_r8_rm8(context); break;
    case 0x0b: x86_core_soft_cpu_or_r32_rm32(context); break;
    case 0x0c: x86_core_soft_cpu_or_al_i8(context); break;
    case 0x0d: x86_core_soft_cpu_or_eax_i32(context); break;
    case 0x0e: x86_core_soft_cpu_push_cs(context); break;
    case 0x0f: x86_core_soft_cpu_ins_0f(context); break;
    case 0x10: x86_core_soft_cpu_adc_rm8_r8(context); break;
    case 0x11: x86_core_soft_cpu_adc_rm32_r32(context); break;
    case 0x12: x86_core_soft_cpu_adc_r8_rm8(context); break;
    case 0x13: x86_core_soft_cpu_adc_r32_rm32(context); break;
    case 0x14: x86_core_soft_cpu_adc_al_i8(context); break;
    case 0x15: x86_core_soft_cpu_adc_eax_i32(context); break;
    case 0x16: x86_core_soft_cpu_push_ss(context); break;
    case 0x17: x86_core_soft_cpu_pop_ss(context); break;
    case 0x18: x86_core_soft_cpu_sbb_rm8_r8(context); break;
    case 0x19: x86_core_soft_cpu_sbb_rm32_r32(context); break;
    case 0x1a: x86_core_soft_cpu_sbb_r8_rm8(context); break;
    case 0x1b: x86_core_soft_cpu_sbb_r32_rm32(context); break;
    case 0x1c: x86_core_soft_cpu_sbb_al_i8(context); break;
    case 0x1d: x86_core_soft_cpu_sbb_eax_i32(context); break;
    case 0x1e: x86_core_soft_cpu_push_ds(context); break;
    case 0x1f: x86_core_soft_cpu_pop_ds(context); break;
    case 0x20: x86_core_soft_cpu_and_rm8_r8(context); break;
    case 0x21: x86_core_soft_cpu_and_rm32_r32(context); break;
    case 0x22: x86_core_soft_cpu_and_r8_rm8(context); break;
    case 0x23: x86_core_soft_cpu_and_r32_rm32(context); break;
    case 0x24: x86_core_soft_cpu_and_al_i8(context); break;
    case 0x25: x86_core_soft_cpu_and_eax_i32(context); break;
    case 0x26: x86_core_soft_cpu_prefix_es(context); break;
    case 0x27: x86_core_soft_cpu_daa(context); break;
    case 0x28: x86_core_soft_cpu_sub_rm8_r8(context); break;
    case 0x29: x86_core_soft_cpu_sub_rm32_r32(context); break;
    case 0x2a: x86_core_soft_cpu_sub_r8_rm8(context); break;
    case 0x2b: x86_core_soft_cpu_sub_r32_rm32(context); break;
    case 0x2c: x86_core_soft_cpu_sub_al_i8(context); break;
    case 0x2d: x86_core_soft_cpu_sub_eax_i32(context); break;
    case 0x2e: x86_core_soft_cpu_prefix_cs(context); break;
    case 0x2f: x86_core_soft_cpu_das(context); break;
    case 0x30: x86_core_soft_cpu_xor_rm8_r8(context); break;
    case 0x31: x86_core_soft_cpu_xor_rm32_r32(context); break;
    case 0x32: x86_core_soft_cpu_xor_r8_rm8(context); break;
    case 0x33: x86_core_soft_cpu_xor_r32_rm32(context); break;
    case 0x34: x86_core_soft_cpu_xor_al_i8(context); break;
    case 0x35: x86_core_soft_cpu_xor_eax_i32(context); break;
    case 0x36: x86_core_soft_cpu_prefix_ss(context); break;
    case 0x37: x86_core_soft_cpu_aaa(context); break;
    case 0x38: x86_core_soft_cpu_cmp_rm8_r8(context); break;
    case 0x39: x86_core_soft_cpu_cmp_rm32_r32(context); break;
    case 0x3a: x86_core_soft_cpu_cmp_r8_rm8(context); break;
    case 0x3b: x86_core_soft_cpu_cmp_r32_rm32(context); break;
    case 0x3c: x86_core_soft_cpu_cmp_al_i8(context); break;
    case 0x3d: x86_core_soft_cpu_cmp_eax_i32(context); break;
    case 0x3e: x86_core_soft_cpu_prefix_ds(context); break;
    case 0x3f: x86_core_soft_cpu_aas(context); break;
    case 0x40: x86_core_soft_cpu_inc_eax(context); break;
    case 0x41: x86_core_soft_cpu_inc_ecx(context); break;
    case 0x42: x86_core_soft_cpu_inc_edx(context); break;
    case 0x43: x86_core_soft_cpu_inc_ebx(context); break;
    case 0x44: x86_core_soft_cpu_inc_esp(context); break;
    case 0x45: x86_core_soft_cpu_inc_ebp(context); break;
    case 0x46: x86_core_soft_cpu_inc_esi(context); break;
    case 0x47: x86_core_soft_cpu_inc_edi(context); break;
    case 0x48: x86_core_soft_cpu_dec_eax(context); break;
    case 0x49: x86_core_soft_cpu_dec_ecx(context); break;
    case 0x4a: x86_core_soft_cpu_dec_edx(context); break;
    case 0x4b: x86_core_soft_cpu_dec_ebx(context); break;
    case 0x4c: x86_core_soft_cpu_dec_esp(context); break;
    case 0x4d: x86_core_soft_cpu_dec_ebp(context); break;
    case 0x4e: x86_core_soft_cpu_dec_esi(context); break;
    case 0x4f: x86_core_soft_cpu_dec_edi(context); break;
    case 0x50: x86_core_soft_cpu_push_eax(context); break;
    case 0x51: x86_core_soft_cpu_push_ecx(context); break;
    case 0x52: x86_core_soft_cpu_push_edx(context); break;
    case 0x53: x86_core_soft_cpu_push_ebx(context); break;
    case 0x54: x86_core_soft_cpu_push_esp(context); break;
    case 0x55: x86_core_soft_cpu_push_ebp(context); break;
    case 0x56: x86_core_soft_cpu_push_esi(context); break;
    case 0x57: x86_core_soft_cpu_push_edi(context); break;
    case 0x58: x86_core_soft_cpu_pop_eax(context); break;
    case 0x59: x86_core_soft_cpu_pop_ecx(context); break;
    case 0x5a: x86_core_soft_cpu_pop_edx(context); break;
    case 0x5b: x86_core_soft_cpu_pop_ebx(context); break;
    case 0x5c: x86_core_soft_cpu_pop_esp(context); break;
    case 0x5d: x86_core_soft_cpu_pop_ebp(context); break;
    case 0x5e: x86_core_soft_cpu_pop_esi(context); break;
    case 0x5f: x86_core_soft_cpu_pop_edi(context); break;
    case 0x60: x86_core_soft_cpu_pusha(context); break;
    case 0x61: x86_core_soft_cpu_popa(context); break;
    case 0x62: x86_core_soft_cpu_bound_r16_m16_16(context); break;
    case 0x63: x86_core_soft_cpu_arpl_rm16_r16(context); break;
    case 0x64: x86_core_soft_cpu_prefix_fs(context); break;
    case 0x65: x86_core_soft_cpu_prefix_gs(context); break;
    case 0x68: x86_core_soft_cpu_push_i32(context); break;
    case 0x69: x86_core_soft_cpu_imul_r32_rm32_i32(context); break;
    case 0x6a: x86_core_soft_cpu_push_i8(context); break;
    case 0x6b: x86_core_soft_cpu_imul_r32_rm32_i8(context); break;
    case 0x6c: x86_core_soft_cpu_insb(context); break;
    case 0x6d: x86_core_soft_cpu_insw(context); break;
    case 0x6e: x86_core_soft_cpu_outsb(context); break;
    case 0x6f: x86_core_soft_cpu_outsw(context); break;
    case 0x70: x86_core_soft_cpu_jo_rel8(context); break;
    case 0x71: x86_core_soft_cpu_jno_rel8(context); break;
    case 0x72: x86_core_soft_cpu_jc_rel8(context); break;
    case 0x73: x86_core_soft_cpu_jnc_rel8(context); break;
    case 0x74: x86_core_soft_cpu_jz_rel8(context); break;
    case 0x75: x86_core_soft_cpu_jnz_rel8(context); break;
    case 0x76: x86_core_soft_cpu_jna_rel8(context); break;
    case 0x77: x86_core_soft_cpu_ja_rel8(context); break;
    case 0x78: x86_core_soft_cpu_js_rel8(context); break;
    case 0x79: x86_core_soft_cpu_jns_rel8(context); break;
    case 0x7a: x86_core_soft_cpu_jp_rel8(context); break;
    case 0x7b: x86_core_soft_cpu_jnp_rel8(context); break;
    case 0x7c: x86_core_soft_cpu_jl_rel8(context); break;
    case 0x7d: x86_core_soft_cpu_jnl_rel8(context); break;
    case 0x7e: x86_core_soft_cpu_jng_rel8(context); break;
    case 0x7f: x86_core_soft_cpu_jg_rel8(context); break;
    case 0x80: case 0x82: x86_core_soft_cpu_ins_80(context); break;
    case 0x81: x86_core_soft_cpu_ins_81(context); break;
    case 0x83: x86_core_soft_cpu_ins_83(context); break;
    case 0x84: x86_core_soft_cpu_test_rm8_r8(context); break;
    case 0x85: x86_core_soft_cpu_test_rm32_r32(context); break;
    case 0x86: x86_core_soft_cpu_xchg_rm8_r8(context); break;
    case 0x87: x86_core_soft_cpu_xchg_rm32_r32(context); break;
    case 0x88: x86_core_soft_cpu_mov_rm8_r8(context); break;
    case 0x89: x86_core_soft_cpu_mov_rm32_r32(context); break;
    case 0x8a: x86_core_soft_cpu_mov_r8_rm8(context); break;
    case 0x8b: x86_core_soft_cpu_mov_r32_rm32(context); break;
    case 0x8c: x86_core_soft_cpu_mov_rm16_sreg(context); break;
    case 0x8d: x86_core_soft_cpu_lea_r32_m32(context); break;
    case 0x8e: x86_core_soft_cpu_mov_sreg_rm16(context); break;
    case 0x8f: x86_core_soft_cpu_ins_8f(context); break;
    case 0x90: x86_core_soft_cpu_nop(context); break;
    case 0x91: x86_core_soft_cpu_xchg_ecx_eax(context); break;
    case 0x92: x86_core_soft_cpu_xchg_edx_eax(context); break;
    case 0x93: x86_core_soft_cpu_xchg_ebx_eax(context); break;
    case 0x94: x86_core_soft_cpu_xchg_esp_eax(context); break;
    case 0x95: x86_core_soft_cpu_xchg_ebp_eax(context); break;
    case 0x96: x86_core_soft_cpu_xchg_esi_eax(context); break;
    case 0x97: x86_core_soft_cpu_xchg_edi_eax(context); break;
    case 0x98: x86_core_soft_cpu_cbw(context); break;
    case 0x99: x86_core_soft_cpu_cwd(context); break;
    case 0x9a: x86_core_soft_cpu_call_ptr16_32(context); break;
    case 0x9b: x86_core_soft_cpu_wait(context); break;
    case 0x9c: x86_core_soft_cpu_pushf(context); break;
    case 0x9d: x86_core_soft_cpu_popf(context); break;
    case 0x9e: x86_core_soft_cpu_sahf(context); break;
    case 0x9f: x86_core_soft_cpu_lahf(context); break;
    case 0xa0: x86_core_soft_cpu_mov_al_moffs8(context); break;
    case 0xa1: x86_core_soft_cpu_mov_eax_moffs32(context); break;
    case 0xa2: x86_core_soft_cpu_mov_moffs8_al(context); break;
    case 0xa3: x86_core_soft_cpu_mov_moffs32_eax(context); break;
    case 0xa4: x86_core_soft_cpu_movsb(context); break;
    case 0xa5: x86_core_soft_cpu_movsw(context); break;
    case 0xa6: x86_core_soft_cpu_cmpsb(context); break;
    case 0xa7: x86_core_soft_cpu_cmpsw(context); break;
    case 0xa8: x86_core_soft_cpu_test_al_i8(context); break;
    case 0xa9: x86_core_soft_cpu_test_eax_i32(context); break;
    case 0xaa: x86_core_soft_cpu_stosb(context); break;
    case 0xab: x86_core_soft_cpu_stosw(context); break;
    case 0xac: x86_core_soft_cpu_lodsb(context); break;
    case 0xad: x86_core_soft_cpu_lodsw(context); break;
    case 0xae: x86_core_soft_cpu_scasb(context); break;
    case 0xaf: x86_core_soft_cpu_scasw(context); break;
    case 0xb0: x86_core_soft_cpu_mov_al_i8(context); break;
    case 0xb1: x86_core_soft_cpu_mov_cl_i8(context); break;
    case 0xb2: x86_core_soft_cpu_mov_dl_i8(context); break;
    case 0xb3: x86_core_soft_cpu_mov_bl_i8(context); break;
    case 0xb4: x86_core_soft_cpu_mov_ah_i8(context); break;
    case 0xb5: x86_core_soft_cpu_mov_ch_i8(context); break;
    case 0xb6: x86_core_soft_cpu_mov_dh_i8(context); break;
    case 0xb7: x86_core_soft_cpu_mov_bh_i8(context); break;
    case 0xb8: x86_core_soft_cpu_mov_eax_i32(context); break;
    case 0xb9: x86_core_soft_cpu_mov_ecx_i32(context); break;
    case 0xba: x86_core_soft_cpu_mov_edx_i32(context); break;
    case 0xbb: x86_core_soft_cpu_mov_ebx_i32(context); break;
    case 0xbc: x86_core_soft_cpu_mov_esp_i32(context); break;
    case 0xbd: x86_core_soft_cpu_mov_ebp_i32(context); break;
    case 0xbe: x86_core_soft_cpu_mov_esi_i32(context); break;
    case 0xbf: x86_core_soft_cpu_mov_edi_i32(context); break;
    case 0xc0: x86_core_soft_cpu_ins_c0(context); break;
    case 0xc1: x86_core_soft_cpu_ins_c1(context); break;
    case 0xc2: x86_core_soft_cpu_ret_i16(context); break;
    case 0xc3: x86_core_soft_cpu_ret(context); break;
    case 0xc4: x86_core_soft_cpu_les_r32_m16_32(context); break;
    case 0xc5: x86_core_soft_cpu_lds_r32_m16_32(context); break;
    case 0xc6: x86_core_soft_cpu_ins_c6(context); break;
    case 0xc7: x86_core_soft_cpu_ins_c7(context); break;
    case 0xc8: x86_core_soft_cpu_enter(context); break;
    case 0xc9: x86_core_soft_cpu_leave(context); break;
    case 0xca: x86_core_soft_cpu_retf_i16(context); break;
    case 0xcb: x86_core_soft_cpu_retf(context); break;
    case 0xcc: x86_core_soft_cpu_int3(context); break;
    case 0xcd: x86_core_soft_cpu_int_i8(context); break;
    case 0xce: x86_core_soft_cpu_into(context); break;
    case 0xcf: x86_core_soft_cpu_iret(context); break;
    case 0xd0: x86_core_soft_cpu_ins_d0(context); break;
    case 0xd1: x86_core_soft_cpu_ins_d1(context); break;
    case 0xd2: x86_core_soft_cpu_ins_d2(context); break;
    case 0xd3: x86_core_soft_cpu_ins_d3(context); break;
    case 0xd4: x86_core_soft_cpu_aam(context); break;
    case 0xd5: x86_core_soft_cpu_aad(context); break;
    case 0xd6: x86_core_soft_cpu_salc(context); break;
    case 0xd7: x86_core_soft_cpu_xlat(context); break;
    case 0xd8: case 0xd9: case 0xda: case 0xdb: case 0xdc: case 0xdd: case 0xde: case 0xdf: x86_core_soft_cpu_fpu_escape(context); break;
    case 0xe0: x86_core_soft_cpu_loopnz_rel8(context); break;
    case 0xe1: x86_core_soft_cpu_loopz_rel8(context); break;
    case 0xe2: x86_core_soft_cpu_loop_rel8(context); break;
    case 0xe3: x86_core_soft_cpu_jcxz_rel8(context); break;
    case 0xe4: x86_core_soft_cpu_in_al_i8(context); break;
    case 0xe5: x86_core_soft_cpu_in_eax_i8(context); break;
    case 0xe6: x86_core_soft_cpu_out_i8_al(context); break;
    case 0xe7: x86_core_soft_cpu_out_i8_eax(context); break;
    case 0xe8: x86_core_soft_cpu_call_rel32(context); break;
    case 0xe9: x86_core_soft_cpu_jmp_rel32(context); break;
    case 0xea: x86_core_soft_cpu_jmp_ptr16_32(context); break;
    case 0xeb: x86_core_soft_cpu_jmp_rel8(context); break;
    case 0xec: x86_core_soft_cpu_in_al_dx(context); break;
    case 0xed: x86_core_soft_cpu_in_eax_dx(context); break;
    case 0xee: x86_core_soft_cpu_out_dx_al(context); break;
    case 0xef: x86_core_soft_cpu_out_dx_eax(context); break;
    case 0xf0: x86_core_soft_cpu_prefix_lock(context); break;
    case 0xf1: x86_core_soft_cpu_int1(context); break;
    case 0xf2: x86_core_soft_cpu_prefix_repnz(context); break;
    case 0xf3: x86_core_soft_cpu_prefix_repz(context); break;
    case 0xf4: x86_core_soft_cpu_hlt(context); break;
    case 0xf5: x86_core_soft_cpu_cmc(context); break;
    case 0xf6: x86_core_soft_cpu_ins_f6(context); break;
    case 0xf7: x86_core_soft_cpu_ins_f7(context); break;
    case 0xf8: x86_core_soft_cpu_clc(context); break;
    case 0xf9: x86_core_soft_cpu_stc(context); break;
    case 0xfa: x86_core_soft_cpu_cli(context); break;
    case 0xfb: x86_core_soft_cpu_sti(context); break;
    case 0xfc: x86_core_soft_cpu_cld(context); break;
    case 0xfd: x86_core_soft_cpu_std(context); break;
    case 0xfe: x86_core_soft_cpu_ins_fe(context); break;
    case 0xff: x86_core_soft_cpu_ins_ff(context); break;
    case 0x66:
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.dispatch_v30) x86_core_soft_cpu_fpu_escape(context);
        else x86_core_soft_cpu_prefix_opr_size(context);
        break;
    case 0x67:
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.dispatch_v30) x86_core_soft_cpu_fpu_escape(context);
        else x86_core_soft_cpu_prefix_addr_size(context);
        break;
    default: x86_core_soft_cpu_undefined_opcode(context); break;
    }
}

static void x86_core_soft_cpu_dispatch_0f(x86_core_base_machine_cpu_execution_context *context, lib_u8 opcode)
{
    const lib_bool umov = context->smm_active && x86_core_soft_cpu_amd_umov_opcode(context->cpu_profile, opcode);
    if (umov) context->memory_access_provenance = X86_CORE_SOFT_CPU_AMD_SMM_NORMAL_DATA;
    switch (opcode) {
    case 0x00: x86_core_soft_cpu_ins_0f_00(context); break;
    case 0x01: x86_core_soft_cpu_ins_0f_01(context); break;
    case 0x02: x86_core_soft_cpu_lar_r32_rm32(context); break;
    case 0x03: x86_core_soft_cpu_lsl_r32_rm32(context); break;
    case 0x06: x86_core_soft_cpu_clts(context); break;
    case 0x07: x86_core_soft_cpu_res3(context); break;
    case 0x08: x86_core_soft_cpu_invd(context); break;
    case 0x09: x86_core_soft_cpu_wbinvd(context); break;
    case 0x10: x86_core_soft_cpu_mov_rm8_r8(context); break;
    case 0x11: x86_core_soft_cpu_mov_rm32_r32(context); break;
    case 0x12: x86_core_soft_cpu_mov_r8_rm8(context); break;
    case 0x13: x86_core_soft_cpu_mov_r32_rm32(context); break;
    case 0x20: x86_core_soft_cpu_mov_r32_cr(context); break;
    case 0x21: x86_core_soft_cpu_mov_r32_dr(context); break;
    case 0x22: x86_core_soft_cpu_mov_cr_r32(context); break;
    case 0x23: x86_core_soft_cpu_mov_dr_r32(context); break;
    case 0x24: x86_core_soft_cpu_mov_r32_tr(context); break;
    case 0x26: x86_core_soft_cpu_mov_tr_r32(context); break;
    case 0x30: x86_core_soft_cpu_wrmsr(context); break;
    case 0x32: x86_core_soft_cpu_rdmsr(context); break;
    case 0x80: x86_core_soft_cpu_jo_rel32(context); break;
    case 0x81: x86_core_soft_cpu_jno_rel32(context); break;
    case 0x82: x86_core_soft_cpu_jc_rel32(context); break;
    case 0x83: x86_core_soft_cpu_jnc_rel32(context); break;
    case 0x84: x86_core_soft_cpu_jz_rel32(context); break;
    case 0x85: x86_core_soft_cpu_jnz_rel32(context); break;
    case 0x86: x86_core_soft_cpu_jna_rel32(context); break;
    case 0x87: x86_core_soft_cpu_ja_rel32(context); break;
    case 0x88: x86_core_soft_cpu_js_rel32(context); break;
    case 0x89: x86_core_soft_cpu_jns_rel32(context); break;
    case 0x8a: x86_core_soft_cpu_jp_rel32(context); break;
    case 0x8b: x86_core_soft_cpu_jnp_rel32(context); break;
    case 0x8c: x86_core_soft_cpu_jl_rel32(context); break;
    case 0x8d: x86_core_soft_cpu_jnl_rel32(context); break;
    case 0x8e: x86_core_soft_cpu_jng_rel32(context); break;
    case 0x8f: x86_core_soft_cpu_jg_rel32(context); break;
    case 0x90: x86_core_soft_cpu_seto_rm8(context); break;
    case 0x91: x86_core_soft_cpu_setno_rm8(context); break;
    case 0x92: x86_core_soft_cpu_setc_rm8(context); break;
    case 0x93: x86_core_soft_cpu_setnc_rm8(context); break;
    case 0x94: x86_core_soft_cpu_setz_rm8(context); break;
    case 0x95: x86_core_soft_cpu_setnz_rm8(context); break;
    case 0x96: x86_core_soft_cpu_setna_rm8(context); break;
    case 0x97: x86_core_soft_cpu_seta_rm8(context); break;
    case 0x98: x86_core_soft_cpu_sets_rm8(context); break;
    case 0x99: x86_core_soft_cpu_setns_rm8(context); break;
    case 0x9a: x86_core_soft_cpu_setp_rm8(context); break;
    case 0x9b: x86_core_soft_cpu_setnp_rm8(context); break;
    case 0x9c: x86_core_soft_cpu_setl_rm8(context); break;
    case 0x9d: x86_core_soft_cpu_setnl_rm8(context); break;
    case 0x9e: x86_core_soft_cpu_setng_rm8(context); break;
    case 0x9f: x86_core_soft_cpu_setg_rm8(context); break;
    case 0xa0: x86_core_soft_cpu_push_fs(context); break;
    case 0xa1: x86_core_soft_cpu_pop_fs(context); break;
    case 0xa2: x86_core_soft_cpu_cpuid(context); break;
    case 0xa3: x86_core_soft_cpu_bt_rm32_r32(context); break;
    case 0xa4: x86_core_soft_cpu_shld_rm32_r32_i8(context); break;
    case 0xa5: x86_core_soft_cpu_shld_rm32_r32_cl(context); break;
    case 0xa8: x86_core_soft_cpu_push_gs(context); break;
    case 0xa9: x86_core_soft_cpu_pop_gs(context); break;
    case 0xaa: x86_core_soft_cpu_rsm(context); break;
    case 0xab: x86_core_soft_cpu_bts_rm32_r32(context); break;
    case 0xac: x86_core_soft_cpu_shrd_rm32_r32_i8(context); break;
    case 0xad: x86_core_soft_cpu_shrd_rm32_r32_cl(context); break;
    case 0xaf: x86_core_soft_cpu_imul_r32_rm32(context); break;
    case 0xb0: x86_core_soft_cpu_cmpxchg_rm8_r8(context); break;
    case 0xb1: x86_core_soft_cpu_cmpxchg_rm32_r32(context); break;
    case 0xb2: x86_core_soft_cpu_lss_r32_m16_32(context); break;
    case 0xb3: x86_core_soft_cpu_btr_rm32_r32(context); break;
    case 0xb4: x86_core_soft_cpu_lfs_r32_m16_32(context); break;
    case 0xb5: x86_core_soft_cpu_lgs_r32_m16_32(context); break;
    case 0xb6: x86_core_soft_cpu_movzx_r32_rm8(context); break;
    case 0xb7: x86_core_soft_cpu_movzx_r32_rm16(context); break;
    case 0xba: x86_core_soft_cpu_ins_0f_ba(context); break;
    case 0xbb: x86_core_soft_cpu_btc_rm32_r32(context); break;
    case 0xbc: x86_core_soft_cpu_bsf_r32_rm32(context); break;
    case 0xbd: x86_core_soft_cpu_bsr_r32_rm32(context); break;
    case 0xbe: x86_core_soft_cpu_movsx_r32_rm8(context); break;
    case 0xbf: x86_core_soft_cpu_movsx_r32_rm16(context); break;
    case 0xc0: x86_core_soft_cpu_xadd_rm8_r8(context); break;
    case 0xc1: x86_core_soft_cpu_xadd_rm32_r32(context); break;
    case 0xc8: case 0xc9: case 0xca: case 0xcb: case 0xcc: case 0xcd: case 0xce: case 0xcf: x86_core_soft_cpu_bswap_r32(context); break;
    default: x86_core_soft_cpu_undefined_opcode(context); break;
    }
    if (umov) context->memory_access_provenance = X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA;
}

enum x86_core_soft_cpu_primary_opcode_trait {
    X86_CORE_SOFT_CPU_PRIMARY_OPCODE_ADMITTED = 1u,
    X86_CORE_SOFT_CPU_PRIMARY_OPCODE_PREFIX = 2u
};

static void x86_core_soft_cpu_prepare_primary_opcode_traits(
    x86_core_base_machine_cpu_execution_context *context)
{
    for (lib_size index = 0u; index < sizeof(context->primary_opcode_traits); ++index) {
        const lib_u8 opcode = (lib_u8)index;
        lib_u8 traits = 0u;

        if (x86_core_soft_cpu_profile_allows_form(context,
                X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, opcode, 0u))
            traits |= X86_CORE_SOFT_CPU_PRIMARY_OPCODE_ADMITTED;
        if (x86_core_soft_cpu_instruction_is_prefix(opcode, context->cpu_profile))
            traits |= X86_CORE_SOFT_CPU_PRIMARY_OPCODE_PREFIX;
        context->primary_opcode_traits[index] = traits;
    }
    context->primary_opcode_profile = context->cpu_profile;
    context->primary_opcode_traits_valid = LIB_TRUE;
}

static void x86_core_soft_cpu_exec_ins(x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 opcode = 0;
    lib_bool is_prefix = LIB_FALSE;
    lib_u32 debug_cause;
    lib_u32 debug_matches;
    const lib_bool smm_before = context->smm_active;
    lib_u8 held_bytes[sizeof(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes)];
    lib_u32 held_count = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active ?
        x86_core_soft_cpu_instruction_prefix_count(context, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data)+1u : 0u;
    const lib_u32 held_cs = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.cs.base;
    const lib_u32 held_eip = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip;

    if (held_count > sizeof(held_bytes)) held_count = 0u;
    if (held_count) lib_memory_copy(held_bytes,X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes,held_count);
    if (held_count && (!(X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD) ||
        held_cs != X86_CORE_SOFT_CPU_STATE.data.cs.base || held_eip != X86_CORE_SOFT_CPU_STATE.data.eip)) {
        x86_core_soft_cpu_bus_complete_memory_lock(context,LIB_FALSE);
        held_count = 0u;
    }

    context->io_restart_valid = LIB_FALSE;
    x86_core_soft_cpu_exec_init(context);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
        x86_core_soft_cpu_exec_final(context);
        return;
    }
    debug_cause = x86_core_soft_cpu_debug_match_instruction_breakpoint(context, &debug_matches);
    if (debug_cause != 0u) {
        X86_CORE_SOFT_CPU_STATE.data.dr6 |= debug_matches;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = X86_CORE_BASE_VCPUINS_EXCEPT_DB;
        x86_core_soft_cpu_exec_final(context);
        return;
    }
    if (x86_core_soft_cpu_e_vm86_interrupts_virtualized(context) && X86_CORE_SOFT_CPU_GET_EFLAGS_VIF && X86_CORE_SOFT_CPU_GET_EFLAGS_VIP) {
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = X86_CORE_BASE_VCPUINS_EXCEPT_GP;
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.excode = 0u;
        x86_core_soft_cpu_exec_final(context);
        return;
    }
    if (!context->primary_opcode_traits_valid ||
        context->primary_opcode_profile != context->cpu_profile)
        x86_core_soft_cpu_prepare_primary_opcode_traits(context);
    const lib_u8 prefetched = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen;
    do
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
            !(X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) {
            x86_core_soft_cpu_nec_emulation(context);
            break;
        }
        /* Prefixes advance sequentially through the original prefetch.
         * A later code read can extend oplen beyond those bytes. */
        const lib_u32 offset = X86_CORE_SOFT_CPU_STATE.data.eip - X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.receip;
        if (context->prefetch_valid && offset < prefetched &&
            (!is_prefix || ((offset < 10u || context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_80286) &&
                X86_CORE_SOFT_CPU_STATE.data.cs.base + X86_CORE_SOFT_CPU_STATE.data.eip >= context->prefetch_linear)) &&
            (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 || X86_CORE_SOFT_CPU_STATE.data.eip <= 0xffffu)) {
            opcode = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[offset];
        } else {
            x86_core_soft_cpu_s_read_cs(context, X86_CORE_SOFT_CPU_STATE.data.eip, X86_CORE_SOFT_CPU_REFERENCE_OF(opcode), 1);
            if (X86_CORE_SOFT_CPU_TRACE_ERROR) break;
        }
        const lib_u8 traits = context->primary_opcode_traits[opcode];
        if ((traits & X86_CORE_SOFT_CPU_PRIMARY_OPCODE_ADMITTED) == 0u) {
            x86_core_soft_cpu_undefined_opcode(context);
            break;
        }
        is_prefix = (traits & X86_CORE_SOFT_CPU_PRIMARY_OPCODE_PREFIX) != 0u;
        if (is_prefix) {
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
                ++X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_prefix_bytes;
                if (opcode == 0xf0u) X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_lock_prefix = LIB_TRUE;
                if (opcode == 0xf2u || opcode == 0xf3u || opcode == 0x64u || opcode == 0x65u)
                    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_repeat_opcode = opcode;
            }
        } else {
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_opcode = opcode;
            if ((X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep == X86_CORE_SOFT_CPU_PREFIX_REP_REPC ||
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep == X86_CORE_SOFT_CPU_PREFIX_REP_REPNC) &&
                !x86_core_soft_cpu_kdf_is_comparison_string(opcode)) {
                x86_core_soft_cpu_undefined_opcode(context);
                break;
            }
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 &&
                (x86_core_soft_cpu_kdf_is_nec_escape(context->cpu_profile, opcode) || x86_core_base_cpu_decode_modrm_present(opcode, LIB_FALSE))) {
                lib_u8 modrm;
                x86_core_soft_cpu_s_read_cs(context,
                    X86_CORE_SOFT_CPU_STATE.data.eip + 1u, X86_CORE_SOFT_CPU_REFERENCE_OF(modrm), 1);
                if (X86_CORE_SOFT_CPU_TRACE_ERROR) break;
                if (!x86_core_soft_cpu_kdf_modrm_form_valid(opcode, LIB_FALSE, modrm, LIB_FALSE,
                        context->cpu_profile) ||
                    !x86_core_soft_cpu_profile_allows_form(context,
                        X86_CORE_SOFT_CPU_INSTRUCTION_PRIMARY, opcode, modrm)) {
                    x86_core_soft_cpu_undefined_opcode(context);
                    break;
                }
            }
            /* A changed code/context is a new block, not a continuation of its lock. */
            if (held_count && X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active) {
                const lib_u32 prefixes = x86_core_soft_cpu_instruction_prefix_count(context, &X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data);
                if (held_count != prefixes+1u ||
                    lib_memory_compare(held_bytes,X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes,held_count) != 0) {
                    x86_core_soft_cpu_bus_complete_memory_lock(context,LIB_FALSE);
                    if (x86_core_soft_cpu_instruction_has_lock_prefix(&X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data,prefixes)) {
                        x86_core_soft_cpu_kma_begin_memory_lock(context);
                        if (X86_CORE_SOFT_CPU_TRACE_ERROR) break;
                    }
                }
            }
            const lib_bool comparing = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.prefix_rep != X86_CORE_SOFT_CPU_PREFIX_REP_NONE &&
                x86_core_soft_cpu_kdf_is_comparison_string(opcode);

            if (comparing && !context->repeat_compare_flags_valid) {
                context->repeat_compare_flags = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eflags;
                context->repeat_compare_flags_valid = LIB_TRUE;
            } else if (!comparing) context->repeat_compare_flags_valid = LIB_FALSE;
        }
        x86_core_soft_cpu_dispatch_primary(context, opcode);
        if (X86_CORE_SOFT_CPU_TRACE_ERROR) break;
        if (is_prefix && context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
            /* Successful nominal rows already contain this decode term.
             * Failed work consumes it through the same accepted-work owner. */
            if (!x86_core_soft_cpu_timing_add_ticks(&X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks,2u)) {
                X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
                break;
            }
        }
    } while (is_prefix);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) context->io_restart_valid = LIB_FALSE;
    if (!smm_before || context->smm_active) x86_core_soft_cpu_debug_complete_instruction(context, opcode);
    if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagWE && X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.weLinear == X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.linear)
    {
        x86_core_soft_cpu_debug_record_watchpoint(context, X86_CORE_BASE_CPU_WATCH_EXECUTE,
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.weLinear);
    }
    x86_core_soft_cpu_exec_final(context);
}

static void x86_core_soft_cpu_legacy_string_interrupt_resume(
    x86_core_base_machine_cpu_execution_context *context)
{
    lib_u32 prefixes = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ?
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.nec_prefix_bytes : 0u;

    if ((x86_core_soft_cpu_profile_has_186_integer(context->cpu_profile) &&
         context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30) ||
        !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagInsLoop) return;
    while (context->cpu_profile != X86_CORE_BASE_CPU_PROFILE_V30 &&
        prefixes < X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oplen &&
        x86_core_soft_cpu_instruction_is_prefix(X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.opcodes[prefixes], context->cpu_profile))
        ++prefixes;
    const lib_u8 retained = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30 ? 3u : 1u;
    if (prefixes > retained)
        X86_CORE_SOFT_CPU_STATE.data.eip = X86_CORE_SOFT_CPU_MASK_U16(
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip + prefixes - retained);
}

static void x86_core_soft_cpu_exec_int(x86_core_base_machine_cpu_execution_context *context, lib_bool preserve_access)
{
    lib_u8 intr = 0x00;
    lib_status acknowledge_status;
    const lib_bool debug_first =
        x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile);

    if (context->stop_requested || x86_core_soft_cpu_is_system_waiting(context)) return;
    lib_bool intr_pending = LIB_FALSE;

    /* Keep the one interrupt sample for entry. No other entry source can
     * modify access timing when these pending sources and HALT are absent. */
    if (!context->flush_pending && !context->flush_asserted && !context->smi_pending &&
        !context->debug_trap_pending && !context->nmi_pending && !X86_CORE_SOFT_CPU_STATE.data.flagHalt) {
        if (context->interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE || !X86_CORE_SOFT_CPU_GET_EFLAGS_IF ||
            !context->bus->interrupt_pending(context->bus_context)) return;
        intr_pending = LIB_TRUE;
    }
    x86_core_soft_cpu_access_timing access;
    if (preserve_access) access = x86_core_soft_cpu_e_begin_access(context);
    if (x86_core_soft_cpu_system_flush_pending(context) && context->flush_asserted) goto complete;
    if (context->smi_pending && x86_core_soft_cpu_smm_enter_pending(context)) {
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) x86_core_soft_cpu_exec_final(context);
        goto complete;
    }
    if (X86_CORE_SOFT_CPU_STATE.data.flagHalt) {
        const lib_bool nmi_ready =
            context->interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT &&
            !context->nmi_masked && !context->nmi_in_service && context->nmi_pending;
        const lib_bool intr_ready =
            context->interrupt_shadow == X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE &&
            (X86_CORE_SOFT_CPU_GET_EFLAGS_IF || context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) &&
            context->bus->interrupt_pending(context->bus_context);
        /* A queued step trap cannot wake HALT. Recheck delivery inputs after
         * the accepted wake, since handler entry can itself produce an edge. */
        if (!nmi_ready && !intr_ready) goto complete;
        context->wait_state = X86_CORE_SOFT_CPU_WAIT_STATE_NONE;
        context->wait_poll_remaining_ticks = 0u;
        X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_FALSE;
    }
    if (debug_first) x86_core_soft_cpu_debug_deliver_trap(context);
    if (context->stop_requested) goto complete;
    /* hardware interrupt handler */
    if (context->interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT &&
        !context->nmi_masked && !context->nmi_in_service && context->nmi_pending)
    {
        context->nmi_pending = LIB_FALSE;
        context->nmi_in_service =
            x86_core_soft_cpu_profile_has_protected_architecture(context->cpu_profile);
        x86_core_soft_cpu_legacy_string_interrupt_resume(context);
        /* SX/NEC entry does not fetch an interrupted next instruction.
         * The other existing Intel prefetch paths remain unchanged. */
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ||
            context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) x86_core_soft_cpu_exec_boundary(context);
        else x86_core_soft_cpu_exec_init(context);
        x86_core_soft_cpu_e_intr_n(context, 0x02, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_TRUE);
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_FALSE;
        }
        else context->nmi_pending = LIB_TRUE;
        x86_core_soft_cpu_exec_final(context);
    }
    if (context->stop_requested) goto complete;
    if (context->interrupt_shadow == X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE && X86_CORE_SOFT_CPU_GET_EFLAGS_IF &&
        (intr_pending || context->bus->interrupt_pending(context->bus_context)))
    {
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30)
            x86_core_soft_cpu_bus_complete_memory_lock(context,LIB_TRUE);
        acknowledge_status = context->bus->acknowledge_interrupt(
            context->bus_context, &intr);
        if (acknowledge_status != LIB_STATUS_OK) {
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ||
                context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) x86_core_soft_cpu_exec_boundary(context);
            else x86_core_soft_cpu_exec_init(context);
            X86_CORE_SOFT_CPU_SET_EXCEPT_CE((lib_u32)acknowledge_status);
            x86_core_soft_cpu_exec_final(context);
            goto complete;
        }
        x86_core_soft_cpu_legacy_string_interrupt_resume(context);
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX ||
            context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_V30) x86_core_soft_cpu_exec_boundary(context);
        else x86_core_soft_cpu_exec_init(context);
        x86_core_soft_cpu_e_intr_n(context, intr, X86_CORE_SOFT_CPU_GET_OPERAND_SIZE, LIB_FALSE);
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_FALSE;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.flagIgnore = LIB_TRUE;
        }
        x86_core_soft_cpu_exec_final(context);
    }
    if (!context->stop_requested && !debug_first) x86_core_soft_cpu_debug_deliver_trap(context);
complete:
    if (preserve_access) x86_core_soft_cpu_e_end_access(context, &access);
}

/* external interface */
lib_u8 x86_core_soft_cpu_execution_load_segment(
    x86_core_base_machine_cpu_execution_context *context, x86_core_soft_cpu_data_sreg *rsreg,
    lib_u16 selector)
{
    lib_u8 fail;
    lib_u32 oldexcept = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0;
    x86_core_soft_cpu_ksa_load_sreg(context, rsreg, selector);
    fail = !!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = oldexcept;
    return fail;
}
lib_u8 x86_core_soft_cpu_execution_read_linear(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 linear,
    lib_uptr rdata, lib_u8 byte)
{
    lib_u8 fail;
    lib_u32 oldexcept = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0;
    x86_core_soft_cpu_kma_read_linear(context, linear, rdata, byte, 0x00);
    fail = !!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = oldexcept;
    return fail;
}
lib_u8 x86_core_soft_cpu_execution_write_linear(
    x86_core_base_machine_cpu_execution_context *context, lib_u32 linear,
    lib_uptr rdata, lib_u8 byte)
{
    lib_u8 fail;
    lib_u32 oldexcept = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0;
    x86_core_soft_cpu_kma_write_linear(context, linear, rdata, byte, 0x00);
    fail = !!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except;
    X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = oldexcept;
    return fail;
}

static void x86_core_soft_cpu_system_poll_cycle(x86_core_base_machine_cpu_execution_context *context)
{
    const x86_core_base_cpu_special_cycle cycle = context->special_cycle;
    lib_bool acknowledged = LIB_FALSE;

    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX) {
        const lib_u64 before = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.bus_stall_ticks;

        x86_core_soft_cpu_bus_drain(context, LIB_TRUE);
        if (context->bus_timing.invalid || !x86_core_soft_cpu_e_timing_charge(context,
                X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.access_timing.bus_stall_ticks - before)) {
            X86_CORE_SOFT_CPU_SET_EXCEPT_CE(LIB_STATUS_LIMIT_EXCEEDED);
            x86_core_soft_cpu_exec_final(context);
            return;
        }
    }
    const lib_bool provided = context->bus->special_cycle != LIB_NULL &&
        context->bus->cancel_special_cycle != LIB_NULL;
    const lib_status status = provided ?
        context->bus->special_cycle(context->bus_context, cycle, &acknowledged) : LIB_STATUS_UNSUPPORTED;
    if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        x86_core_soft_cpu_bus_clear_observation(context);

    if (status != LIB_STATUS_OK) {
        if (provided)
            context->bus->cancel_special_cycle(context->bus_context, cycle);
        context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_NONE;
        X86_CORE_SOFT_CPU_SET_EXCEPT_CE((lib_u32)status);
        x86_core_soft_cpu_exec_final(context);
    } else if (acknowledged) {
        context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_NONE;
        if (cycle == X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT) context->stop_granted = LIB_TRUE;
        /* L2 minimum nonburst service (273021-001 10.3.1/10.3.11).
         * HLT already owns its indication in its nominal/wake envelope. */
        if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
            cycle != X86_CORE_BASE_CPU_SPECIAL_HALT &&
            !x86_core_soft_cpu_e_timing_charge(context, X86_CORE_BASE_CPU_SPECIAL_SERVICE_TICKS)) x86_core_soft_cpu_exec_final(context);
    }
}

static lib_bool x86_core_soft_cpu_system_boundary(x86_core_base_machine_cpu_execution_context *context)
{
    lib_bool released = LIB_FALSE;

    if (context->special_cycle != X86_CORE_BASE_CPU_SPECIAL_NONE) {
        x86_core_soft_cpu_exec_boundary(context);
        x86_core_soft_cpu_system_poll_cycle(context);
        return LIB_TRUE;
    }
    if (context->stop_granted) {
        if (!context->clock_running || context->stop_clock_asserted) return LIB_TRUE;
        /* 273021-001 9.6.4.2 gives approximately 10--20 CLK. Use the
         * upper endpoint as L2, not the figure's ten-clock example as L3. */
        if (!x86_core_soft_cpu_e_timing_charge(context, X86_CORE_BASE_CPU_STOP_RELEASE_TICKS)) {
            x86_core_soft_cpu_exec_final(context);
            return LIB_TRUE;
        }
        context->stop_granted = LIB_FALSE;
        released = LIB_TRUE;
        if (context->smi_asserted) context->smi_pending = LIB_TRUE;
        if (context->nmi_asserted && !context->nmi_masked) context->nmi_pending = LIB_TRUE;
        if (X86_CORE_SOFT_CPU_STATE.data.flagHalt) {
            x86_core_soft_cpu_exec_boundary(context);
            context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_HALT;
            x86_core_soft_cpu_system_poll_cycle(context);
            return LIB_TRUE;
        }
    }
    if (x86_core_soft_cpu_system_flush_pending(context) && context->flush_asserted) return LIB_TRUE;
    if (released || (context->stop_clock_asserted && !x86_core_soft_cpu_is_shutdown(context) &&
        !context->stop_requested && !context->debug_pause_requested &&
        context->reset_requested == X86_CORE_SOFT_CPU_RESET_NONE &&
        !X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.memory_lock_active)) {
        x86_core_soft_cpu_exec_boundary(context);
        x86_core_soft_cpu_exec_int(context, LIB_FALSE);
        if (context->stop_requested || context->instruction_fault_delivered ||
            X86_CORE_SOFT_CPU_STATE.data.eip != X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.eip ||
            X86_CORE_SOFT_CPU_STATE.data.cs.base != X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.cs.base ||
            X86_CORE_SOFT_CPU_STATE.data.esp != X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.oldcpu.data.esp) {
            context->instruction_fault_delivered = LIB_TRUE;
            return LIB_TRUE;
        }
        if (!context->stop_clock_asserted) return LIB_FALSE;
        context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_STOP_GRANT;
        x86_core_soft_cpu_system_poll_cycle(context);
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

void x86_core_soft_cpu_execution_reset(
    x86_core_base_machine_cpu_execution_context *context)
{
    x86_core_soft_cpu_execution_finalize(context);
    context->smi_asserted = context->smi_pending = LIB_FALSE;
    context->stop_clock_asserted = context->stop_granted = LIB_FALSE;
    context->clock_running = LIB_TRUE;
    context->flush_asserted = context->flush_pending = context->nmi_asserted = LIB_FALSE;
    context->io_restart_valid = LIB_FALSE;
    context->io_restart_eip = context->io_restart_esi = 0u;
    context->io_restart_ecx = context->io_restart_edi = 0u;
    lib_memory_set(context->tlb, 0u, sizeof(context->tlb));
    lib_memory_set(context->tlb_lru, 0u, sizeof(context->tlb_lru));
    lib_memory_set(context->cache, 0u, sizeof(context->cache));
    lib_memory_set(context->cache_valid, 0u, sizeof(context->cache_valid));
    lib_memory_set(context->cache_lru, 0u, sizeof(context->cache_lru));
    lib_memory_set(context->cache_fill, 0u, sizeof(context->cache_fill));
    lib_memory_set(context->cache_read, 0u, sizeof(context->cache_read));
    x86_core_soft_cpu_bus_reset(context);
    lib_memory_set((void *)(&X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data), 0u, sizeof(x86_core_soft_cpu_instruction_data));
    context->debug_pause_requested = LIB_FALSE;
    context->debug_trap_pending = LIB_FALSE;
    context->debug_tf_before = LIB_FALSE;
    context->debug_rf_before = LIB_FALSE;
    context->instruction_task_switched = LIB_FALSE;
    context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE;
    context->debug_segment_shadow_before = LIB_FALSE;
    context->nmi_in_service = LIB_FALSE;
    context->nmi_masked = LIB_FALSE;
    context->nmi_pending = LIB_FALSE;
    context->shutdown_state = CPU_SHUTDOWN_NONE;
    context->shutdown_requested = LIB_FALSE;
    context->debug_trap_cause = 0u;
    context->instruction_in_progress = LIB_FALSE;
    context->completed_observation = (x86_core_soft_cpu_instruction_observation){0};
    context->completed_observation_valid = LIB_FALSE;
    context->instruction_fault_delivered = LIB_FALSE;
    context->instruction_wait_stall = LIB_FALSE;
    context->wait_state = X86_CORE_SOFT_CPU_WAIT_STATE_NONE;
    context->wait_poll_remaining_ticks = 0u;
    context->nec_md_write_enabled = LIB_FALSE;
    context->instruction_software_entry = LIB_FALSE;
}
static void x86_core_soft_cpu_execution_refresh_state(
    x86_core_base_machine_cpu_execution_context *context)
{
    lib_bool executed = LIB_FALSE;

    /* The invalid observation is rebuilt before publication; timing may
     * write this field before that rebuild. */
    context->completed_observation.next_lexeme_components = 0u;
    context->completed_observation_valid = LIB_FALSE;
    context->timing_result = (x86_core_soft_cpu_timing_result) {0};
    context->instruction_fault_delivered = LIB_FALSE;
    context->instruction_wait_stall = LIB_FALSE;
    context->instruction_software_entry = LIB_FALSE;
    if (x86_core_soft_cpu_system_boundary(context)) {
        if (!context->instruction_fault_delivered) context->instruction_wait_stall = LIB_TRUE;
        return;
    }
    if (context->smi_pending && x86_core_soft_cpu_smm_enter_pending(context)) {
        if (X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) x86_core_soft_cpu_exec_final(context);
        context->instruction_fault_delivered = LIB_TRUE;
        return;
    }
    if (x86_core_soft_cpu_is_shutdown(context)) {
        const lib_bool nmi = !context->nmi_masked &&
            !context->nmi_in_service && context->nmi_pending;
        const lib_bool intr = context->shutdown_state == CPU_SHUTDOWN_SMM &&
            context->bus->interrupt_pending(context->bus_context);
        lib_u8 vector = 0x02u;

        /* Only invalid-RSM shutdown additionally admits INTR/SMI; ordinary
         * shutdown and the 286 RESET-only state retain their existing rule. */
        if (context->shutdown_state == CPU_SHUTDOWN_RESET_ONLY || (!nmi && !intr)) return;
        x86_core_soft_cpu_exec_boundary(context);
        if (nmi) context->nmi_pending = LIB_FALSE;
        else {
            const lib_status status = context->bus->acknowledge_interrupt(context->bus_context, &vector);

            if (status != LIB_STATUS_OK) {
                X86_CORE_SOFT_CPU_SET_EXCEPT_CE((lib_u32)status);
                x86_core_soft_cpu_exec_final(context);
                return;
            }
        }
        x86_core_soft_cpu_e_intr_n(context, vector, 2u, nmi);
        if (!X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) {
            context->shutdown_state = CPU_SHUTDOWN_NONE;
            context->shutdown_requested = LIB_FALSE;
            context->nmi_in_service = nmi;
            X86_CORE_SOFT_CPU_STATE.data.flagHalt = LIB_FALSE;
            /* Entry alone is not a retired instruction; Core starts the NMI
             * handler in the next execution round through this existing outcome. */
            context->instruction_fault_delivered = LIB_TRUE;
        } else if (x86_core_soft_cpu_e_exception_vector(context, X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except) == 0xffu &&
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except != X86_CORE_BASE_VCPUINS_EXCEPT_SHUTDOWN) {
            x86_core_soft_cpu_exec_final(context);
        } else {
            /* The 286 requires RESET after unsuccessful shutdown-NMI service. */
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80286)
                context->shutdown_state = CPU_SHUTDOWN_RESET_ONLY;
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.except = 0u;
        }
        return;
    }
    if (!X86_CORE_SOFT_CPU_STATE.data.flagHalt)
    {
        executed = LIB_TRUE;
        context->debug_segment_shadow_before =
            context->interrupt_shadow == X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_SEGMENT;
        context->interrupt_shadow = X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_NONE;
        context->instruction_in_progress = LIB_TRUE;
        x86_core_soft_cpu_exec_ins(context);
        context->instruction_in_progress = LIB_FALSE;
        /* Interrupt entry reuses the decoder record. Select the completed
         * instruction's timing while both its operands and result are intact. */
        if (context->instruction_fault_delivered || context->instruction_wait_stall ||
            context->stop_requested) {
            X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_gpr_writes = 0u;
            if (context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
                context->source_repeat_active = LIB_FALSE;
        } else if (!x86_core_soft_cpu_timing_select(context)) {
            context->timing_result = (x86_core_soft_cpu_timing_result) {0};
        } else if (context->diagnostic_provider == LIB_NULL ||
                !context->diagnostic_provider->omit_completed_observation) {
            const lib_u8 next_components = context->completed_observation.next_lexeme_components;

            x86_core_soft_cpu_execution_copy_observation(context, &context->completed_observation);
            context->completed_observation.next_lexeme_components = next_components;
            context->completed_observation_valid = LIB_TRUE;
        }
    }
    const lib_bool retired_sx = context->cpu_profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        context->timing_result.ticks != 0u;
    if (retired_sx)
        X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_entry_transfer_ticks = X86_CORE_SOFT_CPU_INSTRUCTION_STATE.data.timing_transfer_ticks;
    if (context->special_cycle != X86_CORE_BASE_CPU_SPECIAL_NONE) {
        x86_core_soft_cpu_access_timing access;
        if (retired_sx) access = x86_core_soft_cpu_e_begin_access(context);
        x86_core_soft_cpu_system_poll_cycle(context);
        if (retired_sx) x86_core_soft_cpu_e_end_access(context, &access);
    }
    const lib_bool dispatch_ready = context->special_cycle == X86_CORE_BASE_CPU_SPECIAL_NONE &&
        !context->stop_requested && !context->debug_pause_requested &&
        !context->instruction_software_entry;
    if (dispatch_ready) x86_core_soft_cpu_exec_int(context, retired_sx);
    if (dispatch_ready && !executed && !X86_CORE_SOFT_CPU_STATE.data.flagHalt &&
        !context->stop_requested)
        context->instruction_fault_delivered = LIB_TRUE;
}

/* One actual execution scope, including asynchronous entry; host debugger
 * accesses and preview never become write-buffer timing observations. */
void x86_core_soft_cpu_execution_refresh(x86_core_base_machine_cpu_execution_context *context)
{
    if (context == LIB_NULL) return;
    context->timing_bus_active = LIB_TRUE;
    x86_core_soft_cpu_execution_refresh_state(context);
    context->timing_bus_active = LIB_FALSE;
}

lib_u8 x86_core_soft_cpu_execution_consume_instruction_fault_delivery(
    x86_core_base_machine_cpu_execution_context *context)
{
    lib_u8 delivered;

    if (context == LIB_NULL) return LIB_FALSE;
    delivered = context->instruction_fault_delivered;
    context->instruction_fault_delivered = LIB_FALSE;
    return delivered;
}

void x86_core_soft_cpu_execution_finalize(
    x86_core_base_machine_cpu_execution_context *context)
{
    if (context == LIB_NULL) return;
    if (context->instructions != LIB_NULL && context->bus != LIB_NULL)
        x86_core_soft_cpu_bus_complete_memory_lock(context,LIB_FALSE);
    if (context->special_cycle != X86_CORE_BASE_CPU_SPECIAL_NONE) {
        if (context->bus->cancel_special_cycle != LIB_NULL)
            context->bus->cancel_special_cycle(context->bus_context, context->special_cycle);
        context->special_cycle = X86_CORE_BASE_CPU_SPECIAL_NONE;
    }
    if (context->smm_active) {
        context->smm_active = LIB_FALSE;
        context->bus->system_management_active(context->bus_context, LIB_FALSE);
    }
}
