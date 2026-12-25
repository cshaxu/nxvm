#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_BUS_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_BUS_FIXTURE_H

#include "lib/types/memory_interface.h"
#include "x86-core-soft/cpu/cpu.h"
#include "x86-core-soft/cpu/cpu_instructions.h"

typedef struct x86_core_soft_test_cpu_support_bus_fixture {
    x86_core_soft_cpu_registers cpu;
    x86_core_soft_cpu_instruction instructions;
    x86_core_base_machine_cpu_execution_context execution;
    lib_u8 memory[2048];
    lib_u32 last_address;
    lib_u32 port_value;
    lib_u32 observations;
    lib_u32 reset_fetches;
    lib_u32 completions;
    lib_u32 acknowledgements;
    lib_u32 interrupt_queries;
    x86_core_base_cpu_state write_cpu;
    lib_u32 writes;
    x86_core_base_cpu_fault_snapshot fault;
    lib_u32 faults;
    x86_core_base_cpu_fault_snapshot delivered_exception;
    lib_u32 delivered_exceptions;
    x86_core_soft_cpu_instruction_observation instruction;
    lib_u32 instruction_count;
    lib_bool port_active;
    lib_bool fail_transfer;
    lib_bool fail_port;
    lib_bool fail_acknowledge;
    lib_bool interrupt;
    lib_bool failed;
} x86_core_soft_test_cpu_support_bus_fixture;

static lib_status x86_core_soft_test_cpu_support_bus_read(void *opaque, lib_u32 address, void *destination,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;
    lib_u8 *output = (lib_u8 *)destination;

    (void)provenance;
    fixture->last_address = address;
    if (observe_only) ++fixture->observations;
    if (reset_fetch) ++fixture->reset_fetches;
    if (fixture->fail_transfer) return LIB_STATUS_IO_ERROR;
    for (lib_u8 index = 0u; index < bytes; ++index)
        output[index] = fixture->memory[(address + index) % sizeof(fixture->memory)];
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_cpu_support_bus_write(void *opaque, lib_u32 address, const void *source,
    lib_u8 bytes, x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    (void)cache_control;
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;
    const lib_u8 *input = (const lib_u8 *)source;

    (void)provenance;
    fixture->last_address = address;
    if (fixture->fail_transfer) return LIB_STATUS_IO_ERROR;
    for (lib_u8 index = 0u; index < bytes; ++index)
        fixture->memory[(address + index) % sizeof(fixture->memory)] = input[index];
    x86_core_soft_cpu_capture_state(&fixture->execution, &fixture->write_cpu);
    ++fixture->writes;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_cpu_support_bus_port(void *opaque, lib_u16 port, lib_u8 bytes,
    lib_bool write, lib_u32 *value)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    fixture->failed |= port != 0x1234u || fixture->port_active ||
        (bytes != 1u && bytes != 2u && bytes != 4u);
    if (fixture->fail_port) return LIB_STATUS_IO_ERROR;
    fixture->port_active = LIB_TRUE;
    if (write) fixture->port_value = *value;
    else *value = fixture->port_value;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_cpu_support_bus_complete(void *opaque, lib_u16 port, lib_u8 bytes,
    lib_bool write)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;
    lib_u32 mask = bytes == 1u ? 0xffu : bytes == 2u ? 0xffffu : LIB_UINT32_MAX;

    fixture->failed |= port != 0x1234u || !fixture->port_active ||
        !fixture->instructions.data.flagIgnore;
    if (!write)
        fixture->failed |= (fixture->cpu.data.eax & mask) != (fixture->port_value & mask);
    fixture->port_active = LIB_FALSE;
    ++fixture->completions;
}

static lib_bool x86_core_soft_test_cpu_support_bus_pending(void *opaque)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    ++fixture->interrupt_queries;
    return fixture->interrupt;
}

static lib_status x86_core_soft_test_cpu_support_bus_acknowledge(void *opaque, lib_u8 *vector)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    if (fixture->fail_acknowledge) return LIB_STATUS_IO_ERROR;
    *vector = 0x30u;
    fixture->interrupt = LIB_FALSE;
    ++fixture->acknowledgements;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_cpu_support_bus_extension(void *opaque, lib_u8 opcode, lib_u8 modrm)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    (void)opcode;
    (void)modrm;
    fixture->failed = LIB_TRUE;
}

static inline lib_status x86_core_soft_test_cpu_support_bus_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle, lib_bool *acknowledged)
{
    (void)opaque;
    (void)cycle;
    *acknowledged = LIB_TRUE;
    return LIB_STATUS_OK;
}

static inline void x86_core_soft_test_cpu_support_bus_cancel_special_cycle(void *opaque,
    x86_core_base_cpu_special_cycle cycle)
{
    (void)opaque;
    (void)cycle;
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_support_bus_provider = {
    .read_memory = x86_core_soft_test_cpu_support_bus_read,
    .write_memory = x86_core_soft_test_cpu_support_bus_write,
    .ports = {x86_core_soft_test_cpu_support_bus_port, x86_core_soft_test_cpu_support_bus_complete},
    .interrupt_pending = x86_core_soft_test_cpu_support_bus_pending,
    .acknowledge_interrupt = x86_core_soft_test_cpu_support_bus_acknowledge,
    .extension_command = x86_core_soft_test_cpu_support_bus_extension,
    .special_cycle = x86_core_soft_test_cpu_support_bus_special_cycle,
    .cancel_special_cycle = x86_core_soft_test_cpu_support_bus_cancel_special_cycle
};

static void x86_core_soft_test_cpu_support_bus_fault(void *opaque,
    const x86_core_base_cpu_fault_snapshot *snapshot)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    fixture->fault = *snapshot;
    ++fixture->faults;
}

static void x86_core_soft_test_cpu_support_bus_delivered_exception(void *opaque,
    const x86_core_base_cpu_fault_snapshot *snapshot)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    fixture->delivered_exception = *snapshot;
    ++fixture->delivered_exceptions;
}

static void x86_core_soft_test_cpu_support_bus_instruction(void *opaque,
    const x86_core_soft_cpu_instruction_observation *observation)
{
    x86_core_soft_test_cpu_support_bus_fixture *fixture = (x86_core_soft_test_cpu_support_bus_fixture *)opaque;

    fixture->instruction = *observation;
    ++fixture->instruction_count;
}

static const x86_core_soft_cpu_execution_diagnostic_provider x86_core_soft_test_cpu_support_bus_diagnostics = {
    .record_instruction = x86_core_soft_test_cpu_support_bus_instruction,
    .record_fault = x86_core_soft_test_cpu_support_bus_fault,
    .record_delivered_exception = x86_core_soft_test_cpu_support_bus_delivered_exception
};

static void x86_core_soft_test_cpu_support_bus_prepare(x86_core_soft_test_cpu_support_bus_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    const x86_core_base_cpu_instruction_timing timing = { .base_ticks = 1u };

    lib_memory_set(fixture, 0, sizeof(*fixture));
    x86_core_soft_cpu_execution_context_initialize(&fixture->execution,
        &fixture->cpu, &fixture->instructions, &x86_core_soft_test_cpu_support_bus_provider, fixture);
    x86_core_soft_cpu_execution_context_bind_profiles(&fixture->execution,
        profile, X86_CORE_BASE_FPU_PROFILE_NONE, LIB_FALSE,
        X86_CORE_BASE_CPU_PROTECTED_DATA_RELOAD_STRICT, &timing);
    x86_core_soft_cpu_state_initialize(&fixture->execution);
    x86_core_soft_cpu_state_reset(&fixture->execution);
    x86_core_soft_cpu_execution_context_bind_diagnostic_provider(
        &fixture->execution, &x86_core_soft_test_cpu_support_bus_diagnostics, fixture);
    fixture->cpu.data.cs.selector = 0u;
    fixture->cpu.data.cs.base = 0u;
    fixture->cpu.data.eip = 0x100u;
    fixture->cpu.data.sp = 0x700u;
    fixture->cpu.data.dx = 0x1234u;
    fixture->cpu.data.eax = 0x76543210u;
    fixture->port_value = 0x12345678u;
}

#endif
