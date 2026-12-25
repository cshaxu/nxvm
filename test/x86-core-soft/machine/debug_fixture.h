#ifndef X86_CORE_SOFT_TEST_MACHINE_DEBUG_FIXTURE_H
#define X86_CORE_SOFT_TEST_MACHINE_DEBUG_FIXTURE_H

#include "lib/types/scalar_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/memory_interface.h"

static inline lib_u32 x86_core_soft_test_machine_fixture_read_register(
    const x86_core_base_machine_context *machine, x86_core_base_cpu_debug_register register_id)
{
    lib_u32 value;
    if (x86_core_base_machine_debug_read_register(machine, register_id, &value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
    return value;
}

static inline void x86_core_soft_test_machine_fixture_write_register(
    x86_core_base_machine_context *machine, x86_core_base_cpu_debug_register register_id, lib_u32 value)
{
    if (x86_core_base_machine_debug_write_register(machine, register_id, value) != LIB_STATUS_OK)
        lib_test_assert(LIB_FALSE);
}

/* Historical word seeds change the low half, not the whole 32-bit register. */
static inline void x86_core_soft_test_machine_fixture_write_word(
    x86_core_base_machine_context *machine, x86_core_base_cpu_debug_register register_id, lib_u16 value)
{
    const lib_u32 previous = x86_core_soft_test_machine_fixture_read_register(machine, register_id);
    x86_core_soft_test_machine_fixture_write_register(machine, register_id,
        (previous & 0xffff0000u) | value);
}

/* Preserve the production delivery/handler rounds for corpus tests whose
 * assertions observe the executed exception handler. */
static inline lib_status x86_core_soft_test_machine_fixture_run_after_delivery(
    x86_core_base_machine_context *machine, x86_core_base_machine_run_budget budget,
    x86_core_base_machine_run_result *out_result)
{
    lib_status status = x86_core_base_machine_run(machine, budget, out_result);
    x86_core_base_cpu_diagnostic diagnostic;
    lib_u8 delivered = LIB_FALSE;

    if (status == LIB_STATUS_OK && out_result != LIB_NULL &&
        out_result->reason == X86_CORE_BASE_MACHINE_STOP_BUDGET &&
        x86_core_base_machine_get_cpu_diagnostic(machine, &diagnostic) == LIB_STATUS_OK) {
        delivered = diagnostic.last_delivered_exception.valid;
    }
    if (delivered) {
        status = x86_core_base_machine_run(machine, budget, out_result);
    }
    return status;
}

static inline lib_i32 x86_core_soft_test_machine_fixture_write_u32(x86_core_base_machine_context *machine, lib_u32 address,
    lib_u32 value)
{
    return x86_core_base_machine_memory_write(machine, address, &value, sizeof(value)) ==
        LIB_STATUS_OK;
}

static inline lib_bool x86_core_soft_test_machine_fixture_patch_register(x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_register register_id, lib_u32 mask, lib_u32 value)
{
    lib_u32 previous;
    return x86_core_base_machine_debug_read_register(machine, register_id, &previous) ==
            LIB_STATUS_OK &&
        x86_core_base_machine_debug_write_register(machine, register_id,
            (previous & ~mask) | value) == LIB_STATUS_OK;
}

static inline lib_bool x86_core_soft_test_machine_fixture_register_matches(const x86_core_base_machine_context *machine,
    x86_core_base_cpu_debug_register register_id, lib_u32 mask, lib_u32 expected)
{
    lib_u32 value;
    return x86_core_base_machine_debug_read_register(machine, register_id, &value) ==
            LIB_STATUS_OK && (value & mask) == expected;
}

static inline x86_core_base_cpu_debug_cpu_snapshot x86_core_soft_test_machine_fixture_capture_cpu(const x86_core_base_machine_context *machine)
{
    x86_core_base_cpu_debug_cpu_snapshot snapshot = {0};
    if (x86_core_base_machine_debug_capture_cpu_snapshot(machine, X86_CORE_BASE_CPU_SNAPSHOT_CURRENT,
            &snapshot) != LIB_STATUS_OK) lib_test_assert(LIB_FALSE);
    return snapshot;
}

static inline lib_i32 x86_core_soft_test_machine_fixture_write_bytes(x86_core_base_machine_context *machine, lib_u32 address,
    const lib_u8 *bytes, lib_size count)
{
    return x86_core_base_machine_memory_write(machine, address, bytes, count) ==
        LIB_STATUS_OK;
}

#endif
