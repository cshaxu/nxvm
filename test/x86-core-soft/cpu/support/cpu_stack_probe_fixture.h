#ifndef TEST_CPU_STACK_PROBE_FIXTURE_H
#define TEST_CPU_STACK_PROBE_FIXTURE_H

#include "cpu_instruction_fixture.h"

typedef struct cpu_stack_probe_fixture {
    cpu_instruction_fixture instruction;
    lib_u32 frame_accesses;
    lib_u32 frame_base;
    lib_u32 frame_size;
    lib_u32 reject_at;
} cpu_stack_probe_fixture;

static lib_status cpu_stack_probe_read(void *opaque, lib_u32 address,
    void *destination, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_bool observe_only, lib_bool reset_fetch, lib_u8 cache_control)
{
    cpu_stack_probe_fixture *fixture = opaque;
    if (!observe_only && address >= fixture->frame_base &&
        address - fixture->frame_base < fixture->frame_size) {
        ++fixture->frame_accesses;
        if (fixture->frame_accesses == fixture->reject_at) return LIB_STATUS_IO_ERROR;
    }
    return cpu_instruction_read(&fixture->instruction, address, destination,
        bytes, provenance, observe_only, reset_fetch, cache_control);
}

static lib_status cpu_stack_probe_write(void *opaque, lib_u32 address,
    const void *source, lib_u8 bytes,
    x86_core_base_cpu_memory_access_provenance provenance, lib_u8 cache_control)
{
    cpu_stack_probe_fixture *fixture = opaque;
    if (address >= fixture->frame_base &&
        address - fixture->frame_base < fixture->frame_size) {
        ++fixture->frame_accesses;
        if (fixture->frame_accesses == fixture->reject_at) return LIB_STATUS_IO_ERROR;
    }
    return cpu_instruction_write(&fixture->instruction, address, source,
        bytes, provenance, cache_control);
}

static inline lib_bool cpu_instruction_stack_state_same(const x86_core_soft_cpu_registers *before, const x86_core_soft_cpu_registers *after)
{
    return cpu_instruction_gprs_flags_same(before, after) &&
        before->data.eip == after->data.eip &&
        cpu_instruction_segments_same(before, after);
}

#endif
