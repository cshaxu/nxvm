#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "cpu_bus_fixture.h"
#include "cpu_v30_timing.h"
#include "lib/types/file_interface.h"

#define X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_RECORD_CAPACITY 2048u

typedef struct x86_core_soft_test_cpu_support_v30_memory_record {
    lib_u32 address;
    lib_u8 bytes;
    lib_bool write, observe, accepted;
    x86_core_base_cpu_memory_access_provenance provenance;
} x86_core_soft_test_cpu_support_v30_memory_record;

typedef struct x86_core_soft_test_cpu_support_v30_memory_fixture {
    x86_core_soft_test_cpu_support_bus_fixture bus;
    x86_core_soft_test_cpu_support_bus_fixture initial_bus;
    lib_u8 memory[0x100000u];
    x86_core_soft_test_cpu_support_v30_memory_record records[X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_RECORD_CAPACITY];
    x86_core_soft_cpu_external_cycle_phase phases[2u * X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_RECORD_CAPACITY];
    lib_u32 record_count, phase_count, reads, writes, fetches, observations;
    lib_u32 fail_read, fail_write, fail_fetch, fail_observe;
    lib_bool invalid;
} x86_core_soft_test_cpu_support_v30_memory_fixture;

static lib_status x86_core_soft_test_cpu_support_v30_memory_transfer(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, lib_u32 address,
    void *data, lib_u8 bytes, lib_bool write, lib_bool observe,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    const lib_bool refused = observe ? ++fixture->observations == fixture->fail_observe :
        write ? ++fixture->writes == fixture->fail_write :
        provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA ? ++fixture->reads == fixture->fail_read :
        ++fixture->fetches == fixture->fail_fetch;
    if (fixture->record_count >= X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_RECORD_CAPACITY || bytes == 0u || bytes > 2u ||
        (bytes == 2u && (address & 1u)) || address + bytes > sizeof(fixture->memory)) {
        fixture->invalid = LIB_TRUE;
        return LIB_STATUS_IO_ERROR;
    }
    fixture->records[fixture->record_count++] = (x86_core_soft_test_cpu_support_v30_memory_record){
        address, bytes, write, observe, !refused, provenance};
    if (refused) return LIB_STATUS_IO_ERROR;
    if (write) lib_memory_copy(fixture->memory + address, data, bytes);
    else lib_memory_copy(data, fixture->memory + address, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_cpu_support_v30_memory_read(void *opaque, lib_u32 address, void *destination,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    (void)reset_fetch;
    (void)cache_control;
    return x86_core_soft_test_cpu_support_v30_memory_transfer(opaque, address, destination, bytes,
        LIB_FALSE, observe_only, provenance);
}

static lib_status x86_core_soft_test_cpu_support_v30_memory_write(void *opaque, lib_u32 address, const void *source,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    (void)cache_control;
    return x86_core_soft_test_cpu_support_v30_memory_transfer(opaque, address, (void *)source, bytes,
        LIB_TRUE, LIB_FALSE, provenance);
}

static lib_u64 x86_core_soft_test_cpu_support_v30_memory_cycle(void *opaque, x86_core_soft_cpu_external_cycle_phase phase,
    x86_core_base_cpu_external_cycle_space space, lib_u32 address, lib_u8 bytes,
    lib_u8 write, x86_core_base_cpu_memory_access_provenance provenance)
{
    x86_core_soft_test_cpu_support_v30_memory_fixture *fixture = opaque;
    (void)address;
    (void)bytes;
    (void)write;
    if (space != X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_MEMORY) fixture->invalid = LIB_TRUE;
    if (provenance == X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA) {
        if (fixture->phase_count >= 2u * X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_RECORD_CAPACITY) fixture->invalid = LIB_TRUE;
        else fixture->phases[fixture->phase_count++] = phase;
    }
    return 0u;
}

/* Restart CPU/probes without clearing RAM. Reusing callers must initialize
 * every code/operand byte; unexpected transfers remain visible in records. */
static void x86_core_soft_test_cpu_support_v30_memory_restart(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture)
{
    static const x86_core_soft_cpu_bus_provider provider = {
        .read_memory = x86_core_soft_test_cpu_support_v30_memory_read, .write_memory = x86_core_soft_test_cpu_support_v30_memory_write,
        .interrupt_pending = x86_core_soft_test_cpu_support_bus_pending
    };
    lib_memory_set(&fixture->record_count, 0,
        sizeof(*fixture) - lib_offsetof(x86_core_soft_test_cpu_support_v30_memory_fixture, record_count));
    /* The initial image is local to this fixture: its CPU, instruction and
     * provider pointers point back into the live bus. Keep only the immutable
     * V30 opcode traits from a completed vector. Restore all dynamic state,
     * including TLB, cache, observation counters and injected failures. */
    x86_core_base_machine_cpu_execution_context *execution = &fixture->bus.execution;
    if (fixture->initial_bus.execution.bus_context == fixture &&
        execution->primary_opcode_traits_valid &&
        execution->primary_opcode_profile == X86_CORE_BASE_CPU_PROFILE_V30) {
        const lib_size start = lib_offsetof(x86_core_soft_test_cpu_support_bus_fixture, execution) +
            lib_offsetof(x86_core_base_machine_cpu_execution_context, primary_opcode_profile);
        const lib_size end = lib_offsetof(x86_core_soft_test_cpu_support_bus_fixture, execution) +
            lib_offsetof(x86_core_base_machine_cpu_execution_context, tlb);
        lib_memory_copy(&fixture->bus, &fixture->initial_bus, start);
        lib_memory_copy((lib_u8 *)&fixture->bus + end,
            (const lib_u8 *)&fixture->initial_bus + end, sizeof(fixture->bus) - end);
        return;
    }
    x86_core_soft_test_cpu_support_bus_prepare(&fixture->bus, X86_CORE_BASE_CPU_PROFILE_V30);
    fixture->bus.execution.bus = &provider;
    fixture->bus.execution.bus_context = fixture;
    fixture->bus.cpu.data.cs.base = 0x80000u;
    fixture->bus.cpu.data.cs.selector = 0x8000u;
    fixture->bus.cpu.data.ds.base = 0x10000u;
    fixture->bus.cpu.data.ds.selector = 0x1000u;
    fixture->bus.cpu.data.ss.base = 0x20000u;
    fixture->bus.cpu.data.ss.selector = 0x2000u;
    fixture->bus.cpu.data.es.base = 0x30000u;
    fixture->bus.cpu.data.es.selector = 0x3000u;
    fixture->bus.cpu.data.ax = 0x9a78u;
    x86_core_soft_cpu_execution_context_bind_external_cycle_provider(&fixture->bus.execution,
        x86_core_soft_test_cpu_support_v30_memory_cycle, fixture);
    fixture->initial_bus = fixture->bus;
}

static inline void x86_core_soft_test_cpu_support_v30_memory_prepare(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture)
{
    lib_memory_set(fixture, 0, sizeof(*fixture));
    x86_core_soft_test_cpu_support_v30_memory_restart(fixture);
}

#define X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_PLAN_CAPACITY 14u

typedef struct x86_core_soft_test_cpu_support_v30_memory_expected_transfer {
    lib_u32 address;
    lib_u16 value, initial;
    lib_u8 bytes;
    lib_bool write;
} x86_core_soft_test_cpu_support_v30_memory_expected_transfer;

typedef struct x86_core_soft_test_cpu_support_v30_memory_plan {
    x86_core_soft_test_cpu_support_v30_memory_expected_transfer transfers[X86_CORE_SOFT_TEST_CPU_SUPPORT_V30_MEMORY_PLAN_CAPACITY];
    lib_u8 count;
} x86_core_soft_test_cpu_support_v30_memory_plan;

static inline void x86_core_soft_test_cpu_support_v30_memory_plan_transfer(x86_core_soft_test_cpu_support_v30_memory_plan *plan, const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    lib_u32 address, lib_u8 bytes, lib_bool write, lib_u16 value)
{
    for (lib_u8 offset = 0u; offset < bytes;) {
        const lib_u8 part = bytes-offset >= 2 && !((address+offset) & 1u) ? 2u : 1u;
        const lib_u16 initial = fixture->memory[address+offset] |
            (part == 2u ? 256u*fixture->memory[address+offset+1u] : 0u);
        plan->transfers[plan->count++] = (x86_core_soft_test_cpu_support_v30_memory_expected_transfer){address+offset,
            (lib_u16)(value >> (8u*offset)),initial,part,write};
        offset += part;
    }
}

static inline lib_i32 x86_core_soft_test_cpu_support_v30_memory_check_plan(const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    const x86_core_soft_test_cpu_support_v30_memory_plan *plan, lib_bool failed)
{
    lib_u32 reads = 0u, writes = 0u;
    lib_u8 used = 0u;
    lib_bool refused = LIB_FALSE;
    for (lib_u32 index = 0u; index < fixture->record_count; ++index) {
        const x86_core_soft_test_cpu_support_v30_memory_record *record = &fixture->records[index];
        if (record->observe || record->provenance != X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA) continue;
        if (refused || used >= plan->count) return 1;
        const x86_core_soft_test_cpu_support_v30_memory_expected_transfer *transfer = &plan->transfers[used];
        const lib_u32 ordinal = transfer->write ? ++writes : ++reads;
        const lib_bool accepted = ordinal != (transfer->write ? fixture->fail_write : fixture->fail_read);
        if (record->address != transfer->address || record->bytes != transfer->bytes ||
            record->write != transfer->write || record->accepted != accepted ||
            fixture->phases[2u*used] != X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN ||
            fixture->phases[2u*used+1u] != (accepted ? X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT :
                X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL)) return 1;
        refused = !accepted;
        ++used;
    }
    if (fixture->invalid || fixture->reads != reads || fixture->writes != writes ||
        fixture->phase_count != 2u*used || refused != failed || (!failed && used != plan->count)) return 1;
    /* Only accepted writes can supersede the original byte. The latest
     * one wins even for overlapping transfers and partially refused plans. */
    const lib_u8 committed = writes ? (lib_u8)(used - refused) : 0u;
    for (lib_u8 index = 0u; index < plan->count; ++index) {
        const x86_core_soft_test_cpu_support_v30_memory_expected_transfer *transfer = &plan->transfers[index];
        for (lib_u8 byte = 0u; byte < transfer->bytes; ++byte) {
            const lib_u32 address = transfer->address+byte;
            lib_u8 value = (lib_u8)(transfer->initial >> (8u*byte));
            for (lib_u8 write = committed; write > 0u; --write) {
                const x86_core_soft_test_cpu_support_v30_memory_expected_transfer *prior = &plan->transfers[write - 1u];
                if (prior->write &&
                    address >= prior->address && address-prior->address < prior->bytes) {
                    value = (lib_u8)(prior->value >> (8u*(address-prior->address)));
                    break;
                }
            }
            if (fixture->memory[address] != value) return 1;
        }
    }
    return 0;
}

/* Completion and event-only delivery are separate from clock allocation.
 * The public event query consumes its result, never the saved observation. */
static inline lib_i32 x86_core_soft_test_cpu_support_v30_memory_check_completion(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    lib_bool completed, lib_bool event_only)
{
    x86_core_base_machine_cpu_execution_context *execution = &fixture->bus.execution;
    const lib_bool delivered = x86_core_soft_cpu_execution_consume_instruction_fault_delivery(execution);
    const lib_bool consumed = x86_core_soft_cpu_execution_consume_instruction_fault_delivery(execution);
    if (execution->completed_observation_valid != completed || delivered != event_only || consumed ||
        (!completed && x86_core_soft_cpu_capture_timing(execution).ticks != 0u)) {
        lib_c_printf("V30:COMPLETION:FAIL completed=%u/%u event=%u/%u consumed=%u pc=%x halt=%u stop=%u\n",
            execution->completed_observation_valid,completed,delivered,event_only,consumed,
            fixture->bus.cpu.data.eip,fixture->bus.cpu.data.flagHalt,execution->stop_requested);
        return 1;
    }
    return 0;
}

/* Preserve the independent nominal oracle at the actual execution seam. */
static inline lib_i32 x86_core_soft_test_cpu_support_v30_memory_check_nominal(const x86_core_soft_test_cpu_support_v30_memory_fixture *fixture,
    lib_u64 ticks, lib_u32 key, lib_u32 inputs, x86_core_base_cpu_retirement_timing_origin origin)
{
    const x86_core_soft_cpu_timing_result actual = x86_core_soft_cpu_capture_timing(&fixture->bus.execution);
    if (x86_core_soft_test_cpu_support_v30_timing_check(&fixture->bus.execution,(x86_core_soft_cpu_timing_result){
        .ticks=ticks,.key_id=key,.form_id=key,.formula_inputs=inputs,
        .retirement_origin=origin},
        fixture->bus.instructions.data.timing_fetch_bus_ticks) || fixture->observations) {
        lib_c_printf("V30:NOMINAL-CONTROL:FAIL clocks=%llu/%llu key=%x/%x inputs=%x/%x origin=%u/%u\n",
            actual.ticks,ticks,actual.key_id,key,actual.formula_inputs,inputs,actual.retirement_origin,origin);
        lib_c_printf("V30:NOMINAL-CONTROL:DECODE bytes=%u opcode=%02x/%02x/%02x oldflags=%x\n",
            fixture->bus.instructions.data.oplen,fixture->bus.instructions.data.opcodes[0],
            fixture->bus.instructions.data.opcodes[1],fixture->bus.instructions.data.opcodes[2],
            fixture->bus.instructions.data.oldcpu.data.eflags);
        return 1;
    }
    return 0;
}

static inline lib_u32 *x86_core_soft_test_cpu_support_v30_memory_gpr(x86_core_soft_cpu_registers *cpu, lib_u8 reg)
{
    lib_u32 *words[] = {&cpu->data.eax,&cpu->data.ecx,&cpu->data.edx,&cpu->data.ebx,
        &cpu->data.esp,&cpu->data.ebp,&cpu->data.esi,&cpu->data.edi};
    return words[reg];
}

static inline lib_u16 x86_core_soft_test_cpu_support_v30_memory_flags_bits(lib_u16 bits)
{
    static const lib_u16 masks[] = {X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF,
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF,X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF};
    lib_u16 flags = 0u;
    for (lib_u8 bit = 0u; bit < sizeof(masks)/sizeof(masks[0]); ++bit)
        if (bits & (1u << bit)) flags |= masks[bit];
    return flags;
}

static inline void x86_core_soft_test_cpu_support_v30_memory_store_word(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture, lib_u32 address, lib_u16 value)
{
    fixture->memory[address]=(lib_u8)value;
    fixture->memory[address+1u]=(lib_u8)(value >> 8u);
}

static inline void x86_core_soft_test_cpu_support_v30_memory_clear_interrupt_trace(x86_core_soft_test_cpu_support_v30_memory_fixture *fixture)
{
    lib_memory_set(&fixture->record_count,0,
        sizeof(*fixture)-lib_offsetof(x86_core_soft_test_cpu_support_v30_memory_fixture,record_count));
    fixture->bus.faults=fixture->bus.delivered_exceptions=fixture->bus.instruction_count=0u;
    fixture->bus.acknowledgements=0u;
}

static inline lib_u16 *x86_core_soft_test_cpu_support_v30_memory_gpr16(x86_core_soft_cpu_registers *cpu, lib_u8 reg)
{
    lib_u16 *registers[] = {&cpu->data.ax,&cpu->data.cx,&cpu->data.dx,&cpu->data.bx,
        &cpu->data.sp,&cpu->data.bp,&cpu->data.si,&cpu->data.di};
    return registers[reg];
}

#endif
