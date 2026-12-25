#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_OPERAND_PROBE_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_OPERAND_PROBE_FIXTURE_H

#include "cpu_instruction_fixture.h"

typedef struct x86_core_soft_test_cpu_support_operand_probe_fixture {
    x86_core_soft_test_cpu_support_instruction_fixture instruction;
    lib_u32 operand_reads;
    lib_u32 operand_writes;
} x86_core_soft_test_cpu_support_operand_probe_fixture;

static lib_status x86_core_soft_test_cpu_support_operand_probe_read(void *opaque, lib_u32 address,
    void *destination, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_support_operand_probe_fixture *fixture = (x86_core_soft_test_cpu_support_operand_probe_fixture *)opaque;

    if (address == 0x5000u && !observe_only) ++fixture->operand_reads;
    return x86_core_soft_test_cpu_support_instruction_read(&fixture->instruction, address, destination,
        bytes, provenance, observe_only, reset_fetch, cache_control);
}

static lib_status x86_core_soft_test_cpu_support_operand_probe_write(void *opaque, lib_u32 address,
    const void *source, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_support_operand_probe_fixture *fixture = (x86_core_soft_test_cpu_support_operand_probe_fixture *)opaque;

    if (address == 0x5000u) ++fixture->operand_writes;
    return x86_core_soft_test_cpu_support_instruction_write(&fixture->instruction, address, source,
        bytes, provenance, cache_control);
}

static const x86_core_soft_cpu_bus_provider x86_core_soft_test_cpu_support_operand_probe_bus = {
    .read_memory = x86_core_soft_test_cpu_support_operand_probe_read,
    .write_memory = x86_core_soft_test_cpu_support_operand_probe_write,
    .interrupt_pending = x86_core_soft_test_cpu_support_instruction_interrupt_pending
};

static void x86_core_soft_test_cpu_support_operand_probe_prepare(x86_core_soft_test_cpu_support_operand_probe_fixture *fixture,
    x86_core_base_cpu_profile profile)
{
    x86_core_soft_test_cpu_support_instruction_prepare(&fixture->instruction, profile);
    fixture->operand_reads = 0u;
    fixture->operand_writes = 0u;
    fixture->instruction.execution.bus = &x86_core_soft_test_cpu_support_operand_probe_bus;
    fixture->instruction.execution.bus_context = fixture;
}

#endif
