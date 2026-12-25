#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "support/memory_alias_fixture.h"

#define X86_CORE_SOFT_TEST_MACHINE_RESET_LINEAR 0xfffffff0u
#define X86_CORE_SOFT_TEST_MACHINE_RESET_PHYSICAL 0x000ffff0u

static lib_status x86_core_soft_test_machine_rejected_firmware(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    const lib_u8 image[] = {0x90u, 0xf4u};

    (void)owner;
    if (x86_core_base_machine_firmware_register_immutable_rom(firmware,
            0xe0000u, image, sizeof(image)) != LIB_STATUS_OK ||
        x86_core_base_machine_firmware_register_immutable_rom_alias(firmware,
            0xe0000u, 0xf0000u, sizeof(image)) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    return LIB_STATUS_IO_ERROR;
}

static lib_status x86_core_soft_test_machine_unused_firmware_reset(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)owner;
    (void)firmware;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_firmware_rollback_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_firmware_provider provider = {
        x86_core_soft_test_machine_rejected_firmware, x86_core_soft_test_machine_unused_firmware_reset, LIB_NULL
    };
    const lib_u8 prior = 0xebu;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_memory_route route;
    lib_size mappings_before;
    lib_u8 observed = 0u;
    lib_i32 failed;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return 1;
    failed = x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xd0000u, &prior, sizeof(prior)) != LIB_STATUS_OK;
    mappings_before = x86_core_base_machine_memory_map_rom_count(machine->executor_memory);
    failed |= x86_core_base_machine_bind_firmware_provider(machine, &provider,
        LIB_NULL) != LIB_STATUS_IO_ERROR ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != mappings_before ||
        x86_core_base_machine_firmware_state(machine->firmware_binding) != X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND;
    failed |= x86_core_base_machine_memory_query_physical(machine->executor_memory,
        0xd0000u, 1u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route, LIB_TRUE) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
    failed |= x86_core_base_machine_memory_read_physical(machine->executor_memory,
        0xd0000u, (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK || observed != prior;
    for (lib_u32 address = 0xe0000u; address <= 0xf0000u; address += 0x10000u)
        failed |= x86_core_base_machine_memory_query_physical(machine->executor_memory,
            address, 1u, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route, LIB_TRUE) != LIB_STATUS_OK ||
            route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM;
    x86_core_base_machine_destroy(machine);
    return failed;
}

/* Window intersection and registry representation belong to Machine; a board
 * decides whether to request an alias and which physical window to supply. */
static lib_i32 x86_core_soft_test_machine_reset_window_segments(lib_u32 target, lib_u32 mode)
{
    static const lib_u8 source[16] = {0xeau};
    static const lib_u8 high[16] = {0xccu};
    const lib_size counts[] = {1u, 2u, 2u, 4u};
    const lib_size bytes = mode == 0u ? 14u : mode == 1u ? 15u : 16u;
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 byte = 0u;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return 1;
    if (x86_core_base_machine_register_immutable_rom_mapping(machine, 0xffff0u,
            source, bytes) != LIB_STATUS_OK) goto done;
    if (mode == 2u && x86_core_base_machine_register_immutable_rom_mapping(machine,
            target + 0xfff0u, high, sizeof(high)) != LIB_STATUS_OK) goto done;
    if (mode == 3u && x86_core_base_machine_register_immutable_rom_mapping(machine,
            0xefffeu, source, 4u) != LIB_STATUS_OK) goto done;
    if ((mode == 1u || mode == 3u) &&
        x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0xf0000u, target, 0x10000u) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != counts[mode]) goto done;
    if (mode == 0u) {
        if (x86_core_base_machine_immutable_rom_mapping_contains(machine,
                target + 0xfff0u, 1u)) goto done;
    } else {
        if (x86_core_base_machine_memory_read_reset_physical(machine->executor_memory,
                target + 0xfff0u, (lib_uptr)&byte, 1u, LIB_FALSE) != LIB_STATUS_OK ||
            byte != (mode == 2u ? 0xccu : 0xeau)) goto done;
        if (mode == 1u &&
            (!x86_core_base_machine_immutable_rom_mapping_contains(machine,
                target + 0xfff0u, 15u) ||
             x86_core_base_machine_immutable_rom_mapping_contains(machine,
                target + 0xfff0u, 16u))) goto done;
        if (mode == 3u &&
            (!x86_core_base_machine_immutable_rom_mapping_contains(machine, target, 2u) ||
             x86_core_base_machine_immutable_rom_mapping_contains(machine,
                target + 2u, 1u))) goto done;
    }
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_am386sxlv_reset_bus(void)
{
    static const lib_u8 reset[16] = {
        0xeau, 0x00u, 0x10u, 0x00u, 0x00u, [14] = 0x78u, [15] = 0x56u
    };
    static const lib_u8 program[32] = {
        0xb8u, 0xffu, 0xffu, 0x8eu, 0xd8u, /* MOV AX,FFFF; MOV DS,AX */
        0x66u, 0xc7u, 0x06u, 0x30u, 0x00u, /* MOV DWORD PTR [0030], immediate */
        0x78u, 0x56u, 0x34u, 0x12u, 0xf4u
    };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .address_decode = {0u, LIB_UINT32_MAX, 0x00100000u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_state state = {0};
    x86_core_base_cpu_profile selected = X86_CORE_BASE_CPU_PROFILE_DEFAULT;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return 1;
    if (x86_core_base_machine_get_cpu_profile(machine, &selected) != LIB_STATUS_OK ||
        selected != X86_CORE_BASE_CPU_PROFILE_AM386SXLV ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0x1000u,
            program, sizeof(program)) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0xffff0u,
            reset, sizeof(reset)) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping_reset_alias(machine,
            0xffff0u, 0xfffff0u, sizeof(reset)) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK)
        goto done;
    for (lib_u32 enabled = 0u; enabled < 2u; ++enabled) {
        lib_u8 actual[4];
        lib_u32 revision;
        const lib_u32 address = enabled ? 0x100020u : 0x20u;
        if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EDX,
                &revision) != LIB_STATUS_OK || revision != 0x2300u ||
            x86_core_base_machine_set_address_clear_mask(machine,
                enabled ? 0u : 0x00100000u) != LIB_STATUS_OK ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u},
                &result) != LIB_STATUS_OK || result.executed != 1u ||
            x86_core_base_machine_get_cpu_state(machine, &state) != LIB_STATUS_OK ||
            state.cs_base != 0u || state.eip != 0x1000u ||
            x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){8u, 0u},
                &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
            x86_core_base_machine_memory_read(machine, address, actual, sizeof(actual)) != LIB_STATUS_OK ||
            lib_memory_compare(actual, program + 10u, sizeof(actual)) != 0)
            goto done;
    }
    {
        static const lib_u8 low[] = {0x34u, 0x12u};
        static const lib_u8 expected[] = {0x78u, 0x56u, 0x34u, 0x12u};
        static const lib_u8 replaced[] = {0x11u, 0x22u, 0x33u, 0x44u};
        static const lib_u8 after_write[] = {0x78u, 0x56u, 0x33u, 0x44u};
        lib_u8 actual[sizeof(expected)];
        if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
            x86_core_base_machine_set_address_clear_mask(machine, 0u) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_write(machine, 0u, low, sizeof(low)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_linear(machine, 0x01fffffeu, actual,
                sizeof(actual)) != LIB_STATUS_OK ||
            lib_memory_compare(actual, expected, sizeof(actual)) != 0 ||
            x86_core_base_machine_debug_write_linear(machine, 0x01fffffeu, replaced,
                sizeof(replaced)) != LIB_STATUS_OK ||
            x86_core_base_machine_debug_read_linear(machine, 0x01fffffeu, actual,
                sizeof(actual)) != LIB_STATUS_OK ||
            lib_memory_compare(actual, after_write, sizeof(actual)) != 0)
            goto done;
    }
    failed = 0;
done:
    if (failed)
        lib_c_printf("Am386SXLV reset test failed: profile=%u reason=%u pc=%08x cs_base=%08x eip=%08x\n",
            (lib_u32)selected, (lib_u32)result.reason, result.linear_pc, state.cs_base, state.eip);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static void x86_core_soft_test_machine_record_prefetch_access(void *owner, x86_core_base_machine_transaction_owner actor,
    x86_core_base_machine_transaction_kind kind, x86_core_base_machine_transaction_phase phase,
    lib_u32 address, lib_u32 value, lib_u32 detail)
{
    (void)actor;
    (void)kind;
    (void)phase;
    (void)address;
    (void)value;
    (void)detail;
    ++*(lib_u32 *)owner;
}

static lib_i32 x86_core_soft_test_machine_cached_prefetch_span(void)
{
    static const lib_u8 image[4096] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u};
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .address_decode = {0u, LIB_UINT32_MAX, 0u}
    };
    const x86_core_soft_cpu_bus_provider *bus = &x86_core_soft_machine_cpu_bus;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 bytes[6];
    lib_u32 trace_count = 0u;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return 1;
    if (x86_core_base_machine_register_immutable_rom_mapping(machine, 0x1000u,
            image, sizeof(image)) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0x3000u,
            image, 4u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK)
        goto done;

    x86_core_base_machine_transaction_state *state = &machine->transaction;
    lib_memory_set(bytes, 0xff, sizeof(bytes));
    if (bus->read_prefetch_span(machine, 0x1001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_prefetch_span(machine, 0x1001u, bytes, sizeof(bytes), LIB_TRUE) ||
        bus->read_memory(machine, 0x1000u, bytes, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        bytes[1] != 0xffu)
        goto done;

    for (lib_u32 offset = 1u; offset <= 2u; ++offset) {
        const lib_u32 address = 0x1000u + offset;
        const lib_u64 previous = state->committed_count;
        const lib_u8 last_width = offset == 1u ? 1u : 2u;
        if (!bus->read_prefetch_span(machine, address, bytes, sizeof(bytes), LIB_FALSE) ||
            lib_memory_compare(bytes, image + offset, sizeof(bytes)) != 0 ||
            state->committed_count != previous + (offset == 1u ? 4u : 3u) ||
            state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
            state->kind != X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ ||
            state->address != address + sizeof(bytes) - last_width ||
            state->value != last_width ||
            state->detail != X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH)
            goto done;
    }

    const lib_u64 previous = state->committed_count;
    lib_memory_set(bytes, 0xff, sizeof(bytes));
    if (bus->read_prefetch_span(machine, 0x1ffdu, bytes, sizeof(bytes), LIB_FALSE))
        goto done;
    x86_core_base_machine_transaction_bind_trace(state, x86_core_soft_test_machine_record_prefetch_access, &trace_count);
    if (bus->read_prefetch_span(machine, 0x1001u, bytes, sizeof(bytes), LIB_FALSE) ||
        state->committed_count != previous || trace_count != 0u || bytes[0] != 0xffu)
        goto done;

    x86_core_base_machine_transaction_state snapshot;
    lib_memory_copy(&snapshot, state, sizeof(snapshot));
    if (!bus->read_prefetch_span(machine, 0x1001u, bytes, sizeof(bytes), LIB_TRUE) ||
        lib_memory_compare(bytes, image + 1u, sizeof(bytes)) != 0 ||
        lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0 || trace_count != 0u)
        goto done;
    lib_memory_set(bytes, 0xff, sizeof(bytes));
    if (bus->read_prefetch_span(machine, 0x1ffdu, bytes, sizeof(bytes), LIB_TRUE) ||
        bytes[0] != 0xffu || lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0)
        goto done;

    /* A scalar read can warm a ROM address on a page shared with RAM. */
    lib_u8 prefix;
    if (bus->read_memory(machine, 0x3001u, &prefix, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_TRUE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        prefix != image[1] ||
        bus->read_prefetch_span(machine, 0x3001u, bytes, sizeof(bytes), LIB_TRUE) ||
        bytes[0] != 0xffu || trace_count != 0u ||
        lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0 ||
        bus->read_memory(machine, 0x3003u, bytes, 2u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_TRUE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        bytes[0] != image[3] || bytes[1] != 0u ||
        lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0)
        goto done;

    lib_memory_set(bytes, 0xff, sizeof(bytes));
    const lib_u32 ram_address = 0x00102001u;
    lib_u8 observed;
    x86_core_base_machine_transaction_bind_trace(state, LIB_NULL, LIB_NULL);
    if (x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, ram_address, image, sizeof(bytes)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, ram_address - 0x00100000u, image + 2u, 1u) != LIB_STATUS_OK ||
        bus->read_memory(machine, ram_address, &observed, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_TRUE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        observed != image[0])
        goto done;
    const lib_u64 ram_previous = state->committed_count;
    if (!bus->read_prefetch_span(machine, ram_address, bytes, sizeof(bytes), LIB_FALSE) ||
        lib_memory_compare(bytes, image, sizeof(bytes)) != 0 ||
        state->committed_count != ram_previous + 4u ||
        state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        state->address != ram_address + sizeof(bytes) - 1u || state->value != 1u)
        goto done;
    state->hold_owner = X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA;
    lib_memory_copy(&snapshot, state, sizeof(snapshot));
    lib_memory_set(bytes, 0xff, sizeof(bytes));
    if (bus->read_prefetch_span(machine, ram_address, bytes, sizeof(bytes), LIB_FALSE) ||
        bytes[0] != 0xffu || lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0)
        goto done;
    state->hold_owner = X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE;
    trace_count = 0u;
    x86_core_base_machine_transaction_bind_trace(state, x86_core_soft_test_machine_record_prefetch_access, &trace_count);
    lib_memory_copy(&snapshot, state, sizeof(snapshot));
    if (!bus->read_prefetch_span(machine, ram_address, bytes, sizeof(bytes), LIB_TRUE) ||
        lib_memory_compare(bytes, image, sizeof(bytes)) != 0 ||
        lib_memory_compare(&snapshot, state, sizeof(snapshot)) != 0 || trace_count != 0u ||
        x86_core_base_machine_memory_write(machine, ram_address, image + 1u, sizeof(bytes)) != LIB_STATUS_OK ||
        !bus->read_prefetch_span(machine, ram_address, bytes, sizeof(bytes), LIB_TRUE) ||
        lib_memory_compare(bytes, image + 1u, sizeof(bytes)) != 0)
        goto done;
    lib_memory_set(bytes, 0xff, sizeof(bytes));
    if (bus->read_prefetch_span(machine, 0x00102ffdu, bytes, sizeof(bytes), LIB_TRUE) ||
        x86_core_base_machine_set_address_clear_mask(machine, 0x00100000u) != LIB_STATUS_OK ||
        bus->read_prefetch_span(machine, ram_address, bytes, sizeof(bytes), LIB_TRUE) ||
        bytes[0] != 0xffu ||
        bus->read_memory(machine, ram_address, &observed, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_TRUE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        observed != image[2])
        goto done;

    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    static const lib_u8 image[] = { 0xf4u, 0x90u, 0x90u };
    static const lib_u8 high_image[] = { 0x5au };
    static const lib_u8 reset_jump[] = { 0xeau, 0x00u, 0x10u, 0x00u, 0x00u };
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const x86_core_base_machine_run_budget budget = { 16u, 0u };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_memory_route route;
    x86_core_base_machine_run_result result;
    lib_u8 observed[sizeof(image)] = { 0u };
    lib_u8 overwrite = 0u;
    lib_i32 failed = 0;

    failed |= x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
    failed |= machine == LIB_NULL;
    if (!failed) {
        failed |= x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine, X86_CORE_SOFT_TEST_MACHINE_RESET_LINEAR,
            X86_CORE_SOFT_TEST_MACHINE_RESET_PHYSICAL, 16u) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_register_immutable_rom_mapping(machine, 0x1000u,
            image, sizeof(image)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_register_immutable_rom_mapping(machine, 0xf0000u,
            high_image, sizeof(high_image)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_register_immutable_rom_mapping(machine, 0x1001u,
            image, 1u) != LIB_STATUS_INVALID_ARGUMENT;
        failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_register_immutable_rom_mapping(machine, 0x2000u,
            image, 1u) != LIB_STATUS_INVALID_STATE;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_query(machine, 0x1000u, sizeof(image),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
            route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
        failed |= x86_core_base_machine_memory_query(machine, 0x1000u, 1u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &route) != LIB_STATUS_OK ||
            route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER;
        failed |= x86_core_base_machine_memory_read(machine, 0x1000u, observed,
            sizeof(observed)) != LIB_STATUS_OK ||
            lib_memory_compare(image, observed, sizeof(image)) != 0;
        failed |= x86_core_base_machine_memory_write(machine, 0x1000u, &overwrite, 1u) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_read(machine, 0x1000u, observed,
            sizeof(observed)) != LIB_STATUS_OK ||
            lib_memory_compare(image, observed, sizeof(image)) != 0;
        failed |= x86_core_base_machine_memory_write(machine, 0xf0000u, &overwrite, 1u) !=
            LIB_STATUS_OK;
        failed |= x86_core_base_machine_memory_read(machine, 0xf0000u, observed, 1u) !=
            LIB_STATUS_OK || observed[0u] != high_image[0u];
        failed |= x86_core_base_machine_memory_write(machine, X86_CORE_SOFT_TEST_MACHINE_RESET_LINEAR, reset_jump,
            sizeof(reset_jump)) != LIB_STATUS_OK;
        failed |= x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
        failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
        lib_memory_set(observed, 0, sizeof(observed));
        failed |= x86_core_base_machine_memory_read(machine, 0x1000u, observed,
            sizeof(observed)) != LIB_STATUS_OK ||
            lib_memory_compare(image, observed, sizeof(image)) != 0;
    }
    x86_core_base_machine_destroy(machine);
    if (failed || x86_core_soft_test_machine_firmware_rollback_contract() || x86_core_soft_test_machine_am386sxlv_reset_bus() ||
        x86_core_soft_test_machine_cached_prefetch_span()) return 1;
    for (lib_u32 mode = 0u; mode < 4u; ++mode)
        if (x86_core_soft_test_machine_reset_window_segments(0xffff0000u, mode) ||
            x86_core_soft_test_machine_reset_window_segments(0x00ff0000u, mode)) return 1;
    lib_c_printf("%s\n", "IMMUTABLE-ROM-MAPPING:OK");
    lib_c_printf("%s\n", "ROM-PREFETCH-BOUNDARY:OK");
    return 0;
}
