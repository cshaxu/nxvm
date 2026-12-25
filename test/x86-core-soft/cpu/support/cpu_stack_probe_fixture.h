#ifndef X86_CORE_SOFT_TEST_CPU_SUPPORT_STACK_PROBE_FIXTURE_H
#define X86_CORE_SOFT_TEST_CPU_SUPPORT_STACK_PROBE_FIXTURE_H

#include "cpu_instruction_fixture.h"

typedef struct x86_core_soft_test_cpu_support_stack_probe_fixture {
    x86_core_soft_test_cpu_support_instruction_fixture instruction;
    lib_u32 frame_accesses;
    lib_u32 frame_base;
    lib_u32 frame_size;
    lib_u32 reject_at;
} x86_core_soft_test_cpu_support_stack_probe_fixture;

static lib_status x86_core_soft_test_cpu_support_stack_probe_read(void *opaque, lib_u32 address,
    void *destination, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_support_stack_probe_fixture *fixture = opaque;
    if (!observe_only && address >= fixture->frame_base &&
        address - fixture->frame_base < fixture->frame_size) {
        ++fixture->frame_accesses;
        if (fixture->frame_accesses == fixture->reject_at) return LIB_STATUS_IO_ERROR;
    }
    return x86_core_soft_test_cpu_support_instruction_read(&fixture->instruction, address, destination,
        bytes, provenance, observe_only, reset_fetch, cache_control);
}

static lib_status x86_core_soft_test_cpu_support_stack_probe_write(void *opaque, lib_u32 address,
    const void *source, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    x86_core_soft_test_cpu_support_stack_probe_fixture *fixture = opaque;
    if (address >= fixture->frame_base &&
        address - fixture->frame_base < fixture->frame_size) {
        ++fixture->frame_accesses;
        if (fixture->frame_accesses == fixture->reject_at) return LIB_STATUS_IO_ERROR;
    }
    return x86_core_soft_test_cpu_support_instruction_write(&fixture->instruction, address, source,
        bytes, provenance, cache_control);
}

static inline lib_bool x86_core_soft_test_cpu_support_instruction_stack_state_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return x86_core_soft_test_cpu_support_instruction_gprs_flags_same(before, after) &&
        before->data.eip == after->data.eip &&
        x86_core_soft_test_cpu_support_instruction_segments_same(before, after);
}

#endif
