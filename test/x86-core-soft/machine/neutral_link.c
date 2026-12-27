#include "support/deterministic_time.h"
#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"
#include "x86-core-soft/machine/machine.h"
#include "x86-core-base/machine/debug_interface.h"

typedef struct x86_core_soft_test_machine_neutral_probe {
    lib_u32 port_value;
    lib_u32 trace_events;
    lib_u64 read_tick;
    lib_status port_status;
    lib_u32 reads, writes;
    lib_bool firmware_alias;
    lib_bool firmware_fail;
    x86_core_base_machine_firmware_context *expired;
} x86_core_soft_test_machine_neutral_probe;

static lib_status x86_core_soft_test_machine_neutral_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    x86_core_soft_test_machine_neutral_probe *probe = owner;
    if (port != 0x1234u) return LIB_STATUS_INVALID_ARGUMENT;
    if (probe->port_status != LIB_STATUS_OK) return probe->port_status;
    probe->read_tick = tick;
    ++probe->reads;
    *out_value = probe->port_value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_neutral_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    x86_core_soft_test_machine_neutral_probe *probe = owner;
    if (port != 0x1234u) return LIB_STATUS_INVALID_ARGUMENT;
    if (probe->port_status != LIB_STATUS_OK) return probe->port_status;
    ++probe->writes;
    probe->port_value = value;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_machine_neutral_trace(void *owner, const x86_core_base_machine_trace_event *event)
{
    x86_core_soft_test_machine_neutral_probe *probe = owner;
    if (event != LIB_NULL) ++probe->trace_events;
}

static void x86_core_soft_test_machine_neutral_time_reset(void *owner) { *(lib_u64 *)owner = 0u; }
static void x86_core_soft_test_machine_neutral_time_advance(void *owner, lib_u64 ticks) { *(lib_u64 *)owner = ticks; }
typedef struct x86_core_soft_test_machine_neutral_deadline_probe {
    lib_u64 due_tick;
    lib_u64 delivered_tick;
    lib_u32 deliveries;
    lib_bool armed;
} x86_core_soft_test_machine_neutral_deadline_probe;

static void x86_core_soft_test_machine_neutral_deadline_observe(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    const x86_core_soft_test_machine_neutral_deadline_probe *probe = owner;
    if (!probe->armed) return;
    if (probe->due_tick <= now) {
        out_observation->immediate_due = LIB_TRUE;
    } else {
        out_observation->source_ticks = probe->due_tick - now;
    }
}

static void x86_core_soft_test_machine_neutral_deadline_advance(void *owner, lib_u64 source_ticks, lib_u64 due_tick)
{
    x86_core_soft_test_machine_neutral_deadline_probe *probe = owner;
    (void)source_ticks;
    if (probe->armed && due_tick >= probe->due_tick) {
        ++probe->deliveries;
        probe->delivered_tick = due_tick;
        probe->armed = LIB_FALSE;
    }
}

static void x86_core_soft_test_machine_neutral_deadline_reset(void *owner)
{
    *(x86_core_soft_test_machine_neutral_deadline_probe *)owner = (x86_core_soft_test_machine_neutral_deadline_probe){0};
}

static lib_i32 x86_core_soft_test_machine_neutral_time_publication(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const x86_core_base_machine_execution_provider provider = {x86_core_soft_test_machine_neutral_time_reset, x86_core_soft_test_machine_neutral_time_advance};
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_time_observation observed;
    lib_u64 delivered = 99u, ticks = 99u;
    x86_core_soft_test_machine_neutral_deadline_probe event = {0};
    const x86_core_base_machine_attachment attachment = {
        .deadline = x86_core_soft_test_machine_neutral_deadline_observe,
        .after_internal_advance = x86_core_soft_test_machine_neutral_deadline_advance,
        .reset_clocks = x86_core_soft_test_machine_neutral_deadline_reset,
        .finalize_devices = x86_core_soft_test_machine_neutral_deadline_reset,
        .context = &event
    };
    lib_u8 advanced = 0xa5u;
    lib_i32 failed = 1;
    if (x86_core_soft_test_machine_support_advance_time(LIB_NULL, 1u) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_execution_provider(machine, &provider, &delivered) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK || delivered != 0u) goto done;
    if (x86_core_soft_test_machine_support_advance_time(machine, 0u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_soft_test_machine_support_advance_time(machine, 37u) != LIB_STATUS_OK || delivered != 37u ||
        x86_core_base_machine_capture_time_observation(machine, &observed) != LIB_STATUS_OK ||
        observed.elapsed_ticks != 37u ||
        x86_core_soft_test_machine_support_advance_time(machine, LIB_UINT64_MAX) != LIB_STATUS_INVALID_ARGUMENT || delivered != 37u ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 37u ||
        x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK || delivered != 1u ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 38u ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK || delivered != 0u ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 0u) goto done;
    if (x86_core_base_machine_advance_to_next_deadline(LIB_NULL, &advanced) != LIB_STATUS_INVALID_STATE || advanced != 0xa5u ||
        x86_core_base_machine_advance_to_next_deadline(machine, LIB_NULL) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK || advanced) goto done;

    event.due_tick = 5u;
    event.armed = LIB_TRUE;
    if (x86_core_base_machine_capture_time_observation(machine, &observed) != LIB_STATUS_OK ||
        !observed.next_deadline_valid || observed.next_deadline_tick != 5u ||
        x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK ||
        !advanced || event.delivered_tick != 5u || event.deliveries != 1u || event.armed ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 5u ||
        x86_core_base_machine_advance_l1_compatibility(machine, &advanced) != LIB_STATUS_OK || advanced ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 5u) goto done;

    event.due_tick = 5u;
    event.armed = LIB_TRUE;
    if (x86_core_base_machine_capture_time_observation(machine, &observed) != LIB_STATUS_OK ||
        observed.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IMMEDIATE || observed.next_deadline_valid ||
        x86_core_base_machine_advance_to_next_deadline(machine, &advanced) != LIB_STATUS_OK || advanced ||
        !event.armed || event.deliveries != 1u ||
        x86_core_base_machine_get_elapsed_ticks(machine, &ticks) != LIB_STATUS_OK || ticks != 5u ||
        x86_core_soft_test_machine_support_advance_time(machine, 1u) != LIB_STATUS_OK || event.armed ||
        event.deliveries != 2u || event.delivered_tick != 6u ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK || event.deliveries != 0u) goto done;
    const lib_u8 nop = 0x90u;
    x86_core_base_machine_run_result result;
    event.due_tick = 0u;
    event.armed = LIB_TRUE;
    if (x86_core_base_machine_memory_write(machine, 0x000ffff0u, &nop, sizeof(nop)) != LIB_STATUS_OK ||
        x86_core_base_machine_capture_time_observation(machine, &observed) != LIB_STATUS_OK ||
        observed.progress_disposition != X86_CORE_BASE_MACHINE_TIME_PROGRESS_IMMEDIATE ||
        observed.next_deadline_valid ||
        x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){1u, 0u}, &result) != LIB_STATUS_OK ||
        result.executed != 1u || result.reason != X86_CORE_BASE_MACHINE_STOP_BUDGET ||
        result.elapsed_ticks != 3u || event.deliveries != 1u || event.armed ||
        event.delivered_tick != result.elapsed_ticks) goto done;

    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_neutral_port_routes(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    x86_core_soft_test_machine_neutral_probe first = {.port_value = 0x0fu}, second = {.port_value = 0xf0u};
    const x86_core_base_machine_port_route initial = {
        .address = 0x1234u, .read = x86_core_soft_test_machine_neutral_port_read, .write = x86_core_soft_test_machine_neutral_port_write, .owner = &first
    };
    const x86_core_base_machine_port_route rejected[] = {
        {.address = 0x1235u, .read = x86_core_soft_test_machine_neutral_port_read, .owner = &second},
        {.address = 0x1234u, .read = x86_core_soft_test_machine_neutral_port_read, .owner = &second}
    };
    const x86_core_base_machine_port_route joined = {
        .address = 0x1234u, .read = x86_core_soft_test_machine_neutral_port_read, .owner = &second, .wired_or_read = LIB_TRUE
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u32 value = 0u;
    lib_i32 failed = 1;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_install_port_routes(machine, LIB_NULL, 1u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_port_routes(machine, &initial, 0u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_port_routes(machine, &initial, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_routes(machine, rejected, 2u) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_port_map_has_read(machine->executor_port, 0x1235u) ||
        x86_core_base_machine_install_port_routes(machine, &joined, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_bus_read(machine, 0x1234u, &value) != LIB_STATUS_OK ||
        value != 0xffu || first.reads != 1u || second.reads != 1u ||
        first.read_tick != second.read_tick ||
        x86_core_base_machine_bus_write(machine, 0x1234u, 0x5au) != LIB_STATUS_OK ||
        first.port_value != 0x5au || first.writes != 1u || second.writes != 0u) goto done;
    second.port_status = LIB_STATUS_IO_ERROR;
    value = 0x12345678u;
    const lib_u32 prior_latch = machine->port_value;
    if (x86_core_base_machine_bus_read(machine, 0x1234u, &value) != LIB_STATUS_IO_ERROR ||
        value != 0x12345678u || machine->port_value != prior_latch ||
        x86_core_base_machine_remove_port_routes(machine, &second) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x1234u, &value) != LIB_STATUS_OK || value != 0x5au) goto done;
    first.port_status = LIB_STATUS_IO_ERROR;
    if (x86_core_base_machine_bus_write(machine, 0x1234u, 0xffu) != LIB_STATUS_IO_ERROR ||
        first.port_value != 0x5au || machine->port_value != 0x5au ||
        x86_core_base_machine_install_port_routes(machine, &initial, 1u) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_remove_port_routes(machine, &first) != LIB_STATUS_OK ||
        x86_core_base_machine_bus_read(machine, 0x1234u, &value) != LIB_STATUS_UNSUPPORTED ||
        x86_core_base_machine_bus_write(machine, 0x1234u, 1u) != LIB_STATUS_UNSUPPORTED) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

typedef struct x86_core_soft_test_machine_bank_probe {
    lib_u8 values[2];
    lib_u32 reads, writes;
    lib_bool fail_second;
} x86_core_soft_test_machine_bank_probe;
static lib_status x86_core_soft_test_machine_bank_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out_value)
{
    x86_core_soft_test_machine_bank_probe *probe = owner;
    if (port < 0x2000u || port > 0x2001u || tick != 7u) return LIB_STATUS_INVALID_ARGUMENT;
    if (port == 0x2001u && probe->fail_second) return LIB_STATUS_IO_ERROR;
    ++probe->reads;
    *out_value = probe->values[port - 0x2000u];
    return LIB_STATUS_OK;
}
static lib_status x86_core_soft_test_machine_bank_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_bank_probe *probe = owner;
    if (port < 0x2000u || port > 0x2001u || value > 0xffu || access_bytes != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    ++probe->writes;
    probe->values[port - 0x2000u] = (lib_u8)value;
    return LIB_STATUS_OK;
}
static lib_i32 x86_core_soft_test_machine_neutral_port_bank(void)
{
    const x86_core_base_machine_executor_config config = {.memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086};
    x86_core_soft_test_machine_bank_probe probe = {.values = {0x12u, 0x34u}};
    const x86_core_base_machine_port_route route = {.address = 0x2000u, .read = x86_core_soft_test_machine_bank_read,
        .write = x86_core_soft_test_machine_bank_write, .owner = &probe, .byte_lane_end = 0x2002u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 1;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_routes(machine, &route, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_port_map_read(machine->executor_port, 0x2000u, 2u, 7u, &machine->port_value) != LIB_STATUS_OK ||
        machine->port_value != 0x3412u || probe.reads != 2u) goto done;
    probe.fail_second = LIB_TRUE;
    machine->port_value = 0xdeadbeefu;
    if (x86_core_base_machine_port_map_read(machine->executor_port, 0x2000u, 2u, 7u, &machine->port_value) != LIB_STATUS_IO_ERROR ||
        machine->port_value != 0xdeadbeefu || probe.reads != 3u) goto done;
    probe.fail_second = LIB_FALSE;
    machine->port_value = 0x7856u;
    if (x86_core_base_machine_port_map_write(machine->executor_port, 0x2000u, 2u, machine->port_value) != LIB_STATUS_OK ||
        probe.writes != 2u || probe.values[0] != 0x56u || probe.values[1] != 0x78u ||
        x86_core_base_machine_port_map_read(machine->executor_port, 0x2000u, 3u, 7u, &machine->port_value) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_port_map_read(machine->executor_port, 0xffffu, 2u, 7u, &machine->port_value) != LIB_STATUS_INVALID_ARGUMENT) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_neutral_memory_aliases(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const x86_core_base_machine_memory_alias_config aliases[2] = {
        {0x20000u, 0x100u, 16u}, {0x30000u, 0x100u, 0u}
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    const lib_u8 written = 0x5au;
    lib_u8 read = 0u;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_install_memory_aliases(machine, LIB_NULL, 1u, LIB_TRUE) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_memory_aliases(machine, aliases, 1u, 2u) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_memory_aliases(machine, aliases, 2u, LIB_TRUE) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_memory_aliases(machine, aliases, 1u, LIB_TRUE) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_aliases(machine, aliases, 2u, LIB_FALSE) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_memory_aliases(machine, LIB_NULL, 0u, LIB_FALSE) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_aliases(machine, aliases, 1u, LIB_TRUE) !=
            LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x20000u, &written, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x100u, &read, 1u) != LIB_STATUS_OK ||
        read != written ||
        x86_core_base_machine_memory_read(machine, 0x20000u, &read, 1u) != LIB_STATUS_OK ||
        read != written) goto done;
    /* Runtime decode changes reuse the installed backing and reject unknown
     * windows without changing the accepted mapping. */
    if (x86_core_base_machine_set_memory_alias_decode(machine, 0x30000u, 16u,
            LIB_TRUE, LIB_TRUE) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_alias_decode(machine, 0x20000u, 16u,
            LIB_TRUE, LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x20000u, &(lib_u8){0x96u}, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x100u, &read, 1u) != LIB_STATUS_OK ||
        read != written ||
        x86_core_base_machine_set_memory_alias_decode(machine, 0x20000u, 16u,
            LIB_TRUE, LIB_TRUE) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x20000u, &(lib_u8){0x96u}, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x100u, &read, 1u) != LIB_STATUS_OK ||
        read != 0x96u) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_neutral_ready_configure(void *owner, x86_core_base_machine_firmware_context *firmware)
{
    x86_core_base_machine_context *machine = owner;
    if (firmware == LIB_NULL ||
        x86_core_base_machine_destroy(machine) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_firmware_reset(machine->firmware_binding) != LIB_STATUS_INVALID_STATE)
        return LIB_STATUS_INTERNAL_ERROR;
    if (x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        x86_core_base_machine_configuration_is_open(machine) ||
        x86_core_base_machine_mutable_operation_is_allowed(LIB_NULL) ||
        x86_core_base_machine_set_cpu_bus_ready(machine, 0) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_dma_bus_ready(machine, 0) != LIB_STATUS_INVALID_ARGUMENT ||
        !machine->cpu_cycle_bus_ready || !machine->dma_cycle_bus_ready) return LIB_STATUS_INTERNAL_ERROR;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_neutral_ready_reset(void *owner, x86_core_base_machine_firmware_context *firmware)
{
    (void)firmware;
    return x86_core_base_machine_mutable_operation_is_allowed(owner) ?
        LIB_STATUS_INTERNAL_ERROR : LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_neutral_ready_levels(void)
{
    x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const lib_i32 levels[] = {0, 1, -3};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = 1;

    if (x86_core_base_machine_set_cpu_bus_ready(LIB_NULL, 1) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_dma_bus_ready(LIB_NULL, 1) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_set_cpu_bus_ready(machine, 0) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_dma_bus_ready(machine, 0) != LIB_STATUS_INVALID_ARGUMENT ||
        !machine->cpu_cycle_bus_ready || !machine->dma_cycle_bus_ready) goto done;
    x86_core_base_machine_destroy(machine);
    machine = LIB_NULL;
    config.transaction_contract.cpu_cycle_bus_ready_gate_enabled = LIB_TRUE;
    config.transaction_contract.dma_cycle_bus_ready_gate_enabled = LIB_TRUE;
    if (x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK) goto done;
    for (lib_size index = 0u; index < sizeof(levels) / sizeof(levels[0]); ++index) {
        const lib_bool expected = levels[index] != 0 ? LIB_TRUE : LIB_FALSE;
        if (x86_core_base_machine_set_cpu_bus_ready(machine, levels[index]) != LIB_STATUS_OK ||
            x86_core_base_machine_set_dma_bus_ready(machine, levels[index]) != LIB_STATUS_OK ||
            machine->cpu_cycle_bus_ready != expected ||
            machine->dma_cycle_bus_ready != expected) goto done;
    }
    const x86_core_base_machine_firmware_provider guard = {
        x86_core_soft_test_machine_neutral_ready_configure, x86_core_soft_test_machine_neutral_ready_reset, LIB_NULL
    };
    if (x86_core_base_machine_bind_firmware_provider(machine, &guard, machine) != LIB_STATUS_OK)
        goto done;
    if (!x86_core_base_machine_mutable_operation_is_allowed(machine) ||
        !x86_core_base_machine_configuration_is_open(machine) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_set_cpu_bus_ready(machine, 0) != LIB_STATUS_OK ||
        x86_core_base_machine_set_dma_bus_ready(machine, 0) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        !machine->cpu_cycle_bus_ready || !machine->dma_cycle_bus_ready) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_neutral_firmware_configure(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    static const lib_u8 code[16] = {0xb8u, 0x34u, 0x12u, 0x90u, 0xf4u};
    x86_core_soft_test_machine_neutral_probe *probe = owner;
    lib_u8 unchanged = 0xa5u;
    if (probe != LIB_NULL) probe->expired = firmware;
    if (x86_core_base_machine_firmware_memory_read(firmware, 0u, &unchanged, 1u) !=
            LIB_STATUS_INVALID_STATE || unchanged != 0xa5u) return LIB_STATUS_INTERNAL_ERROR;
    lib_status status = x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0xffff0u, code, sizeof(code));
    if (status == LIB_STATUS_OK && probe != LIB_NULL && probe->firmware_alias)
        status = x86_core_base_machine_firmware_register_immutable_rom_alias(firmware,
            0xffff0u, 0x1000u, sizeof(code));
    if (status == LIB_STATUS_OK && probe != LIB_NULL && probe->firmware_fail)
        return LIB_STATUS_IO_ERROR;
    return status;
}

static lib_status x86_core_soft_test_machine_neutral_firmware_reset(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)owner;
    const lib_u8 written = 0x6bu, clear = 0u;
    lib_u8 read = 0u;
    lib_u32 port = 0u;
    if (x86_core_base_machine_firmware_memory_write(firmware, 0x120u, &written, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_firmware_memory_read(firmware, 0x120u, &read, 1u) != LIB_STATUS_OK || read != written ||
        x86_core_base_machine_firmware_memory_write(firmware, 0x120u, &clear, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_firmware_port_write(firmware, 0x1234u, 0xa5u) != LIB_STATUS_OK ||
        x86_core_base_machine_firmware_port_read(firmware, 0x1234u, &port) != LIB_STATUS_OK || port != 0xa5u ||
        x86_core_base_machine_firmware_port_write(firmware, 0x1234u, 0u) != LIB_STATUS_OK) return LIB_STATUS_INTERNAL_ERROR;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_neutral_firmware_alias_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const x86_core_base_machine_firmware_provider firmware = {x86_core_soft_test_machine_neutral_firmware_configure, x86_core_soft_test_machine_neutral_firmware_reset, LIB_NULL};
    const x86_core_base_machine_port_provider ports = {x86_core_soft_test_machine_neutral_port_read, x86_core_soft_test_machine_neutral_port_write};
    x86_core_soft_test_machine_neutral_probe probe = {.firmware_alias = LIB_TRUE, .firmware_fail = LIB_TRUE};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 byte = 0xa5u;
    lib_u32 port = 0xfeedu;
    x86_core_base_machine_memory_route route;
    lib_i32 failed = 1;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_install_port_provider(machine, 0x1234u, 0x1234u, &ports, &probe) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_firmware_provider(machine, &firmware, &probe) != LIB_STATUS_IO_ERROR ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != 0u || x86_core_base_machine_firmware_state(machine->firmware_binding) != X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND ||
        x86_core_base_machine_memory_query_physical(machine->executor_memory, 0x1000u, 1u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route, LIB_TRUE) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM) goto done;
    if (probe.expired == LIB_NULL ||
        x86_core_base_machine_firmware_port_read(probe.expired, 0x1234u, &port) != LIB_STATUS_INVALID_STATE ||
        port != 0xfeedu) goto done;
    probe.firmware_fail = LIB_FALSE;
    if (x86_core_base_machine_bind_firmware_provider(machine, &firmware, &probe) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != 2u ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x1000u, &byte, 1u) != LIB_STATUS_OK || byte != 0xb8u ||
        x86_core_base_machine_firmware_memory_read(probe.expired, 0x1000u, &byte, 1u) != LIB_STATUS_INVALID_STATE ||
        byte != 0xb8u || x86_core_base_machine_firmware_port_read(probe.expired, 0x1234u, &port) != LIB_STATUS_INVALID_STATE ||
        port != 0xfeedu) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_neutral_rom_windows(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    const lib_u8 image[4] = {0x11u, 0x22u, 0x33u, 0x44u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 observed[2] = {0};
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_register_immutable_rom_mapping(machine, 0x100u,
            image, sizeof(image)) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0x108u,
            image, sizeof(image)) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0x200u,
            image, LIB_SIZE_MAX) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_register_immutable_rom_mapping_alias(machine, 0x101u,
            0x200u, LIB_SIZE_MAX) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_immutable_rom_mapping_contains(LIB_NULL, 0x100u, 1u) ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x100u, 0u) ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, LIB_UINT32_MAX, 2u) ||
        x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0x102u, LIB_UINT32_MAX, 8u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0x800u, 0x20000u, 8u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0x102u, 0x20000u, 8u) != LIB_STATUS_OK ||
        !x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x20000u, 2u) ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x20002u, 1u) ||
        !x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x20006u, 2u) ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x20008u, 1u) ||
        x86_core_base_machine_memory_read_reset_physical(machine->executor_memory,
            0x20000u, (lib_uptr)observed, 2u, LIB_FALSE) != LIB_STATUS_OK ||
        observed[0] != 0x33u || observed[1] != 0x44u) goto done;
    while (x86_core_base_machine_memory_map_rom_count(machine->executor_memory) <
            X86_CORE_BASE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY - 1u) {
        if (x86_core_base_machine_register_immutable_rom_mapping(machine,
                0x1000u + (lib_u32)x86_core_base_machine_memory_map_rom_count(machine->executor_memory),
                image, 1u) != LIB_STATUS_OK) goto done;
    }
    if (x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0x102u, 0x30000u, 8u) != LIB_STATUS_NO_MEMORY ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) !=
            X86_CORE_BASE_MACHINE_IMMUTABLE_ROM_MAPPING_CAPACITY - 1u ||
        x86_core_base_machine_immutable_rom_mapping_contains(machine, 0x30000u, 1u) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping_reset_window(machine,
            0x102u, 0x40000u, 8u) != LIB_STATUS_INVALID_STATE) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_neutral_construction_rejects_invalid_input(void)
{
    x86_core_base_machine_context sentinel = {0};
    x86_core_base_machine_context *machine = &sentinel;
    x86_core_base_machine_executor_config unsupported = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
            X86_CORE_BASE_MACHINE_CAP_INSTRUCTION_BUDGET
    };
    if (!x86_core_base_machine_neutral_config_is_valid(&unsupported) ||
        x86_core_base_machine_neutral_create(&unsupported, &machine) != LIB_STATUS_UNSUPPORTED ||
        machine != LIB_NULL) return 1;
    machine = &sentinel;
    unsupported.required_capabilities = 1u << 31;
    if (x86_core_base_machine_neutral_create(&unsupported, &machine) != LIB_STATUS_UNSUPPORTED ||
        machine != LIB_NULL) return 1;
    const x86_core_base_machine_executor_config invalid[] = {
        {.memory_bytes = 65536u, .cpu_profile = (x86_core_base_cpu_profile)-1},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_DEFAULT},
        {.memory_bytes = 65536u, .cpu_profile = (x86_core_base_cpu_profile)0xffu},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
            .fpu_profile = X86_CORE_BASE_FPU_PROFILE_8087},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
            .fpu_profile = X86_CORE_BASE_FPU_PROFILE_80287},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
            .fpu_profile = X86_CORE_BASE_FPU_PROFILE_80387},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX,
            .cpu_80386_cr_mov_ignores_mod = LIB_TRUE},
        {.cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
            .provider_clock = {1u, 0u}},
        {.memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
            .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_VERIFIED_PHYSICAL, 0u}}
    };

    if (x86_core_base_machine_neutral_create(LIB_NULL, LIB_NULL) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_neutral_create(LIB_NULL, &machine) !=
            LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL) return 1;
    for (lib_size index = 0u; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
        machine = &sentinel;
        if (x86_core_base_machine_neutral_config_is_valid(&invalid[index]) ||
            x86_core_base_machine_neutral_create(&invalid[index], &machine) !=
                LIB_STATUS_INVALID_ARGUMENT || machine != LIB_NULL) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_neutral_explicit_small_memory(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_size bytes = 0u;
    lib_u8 value = 0xa5u, observed = 0u;
    lib_i32 failed = 1;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK ||
        x86_core_base_machine_get_memory_bytes(machine, &bytes) != LIB_STATUS_OK ||
        bytes != config.memory_bytes ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 65535u, &value, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 65535u, &observed, 1u) != LIB_STATUS_OK ||
        observed != value ||
        x86_core_base_machine_reconfigure_memory(machine, 0u) != LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_get_memory_bytes(machine, &bytes) != LIB_STATUS_OK ||
        bytes != config.memory_bytes ||
        x86_core_base_machine_reconfigure_memory(machine, 16384u) != LIB_STATUS_OK ||
        x86_core_base_machine_get_memory_bytes(machine, &bytes) != LIB_STATUS_OK ||
        bytes != 16384u) goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    return failed;
}

lib_i32 main(void)
{
    const x86_core_base_machine_executor_config config = {
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_INSTRUCTION_BUDGET |
            X86_CORE_BASE_MACHINE_CAP_RETIREMENT_OBSERVATION,
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .ticks_per_instruction = 1u
    };
    const lib_u8 code[16] = {0xb8u, 0x34u, 0x12u, 0x90u, 0xf4u};
    const x86_core_base_machine_port_provider port = {x86_core_soft_test_machine_neutral_port_read, x86_core_soft_test_machine_neutral_port_write};
    x86_core_soft_test_machine_neutral_probe probe = {0};
    const x86_core_base_machine_trace_provider trace = {x86_core_soft_test_machine_neutral_trace, &probe};
    const x86_core_base_machine_run_budget budget = {1u, 0u};
    const x86_core_base_machine_firmware_provider firmware = {
        x86_core_soft_test_machine_neutral_firmware_configure, x86_core_soft_test_machine_neutral_firmware_reset, LIB_NULL
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_run_result result;
    x86_core_base_machine_time_observation time;
    x86_core_base_machine_observation observation;
    lib_u32 value = 0u;
    lib_u8 byte = 0u;
    lib_i32 failed = 1;

    if (x86_core_soft_test_machine_neutral_construction_rejects_invalid_input() || x86_core_soft_test_machine_neutral_explicit_small_memory() || x86_core_soft_test_machine_neutral_firmware_alias_contract() || x86_core_soft_test_machine_neutral_time_publication() || x86_core_soft_test_machine_neutral_port_bank() || x86_core_soft_test_machine_neutral_port_routes() || x86_core_soft_test_machine_neutral_memory_aliases() || x86_core_soft_test_machine_neutral_rom_windows() || x86_core_soft_test_machine_neutral_ready_levels()) goto done;
    if (x86_core_base_machine_neutral_create(&config, &machine) !=
            LIB_STATUS_OK) goto done;
    if (machine->attachment.context != LIB_NULL ||
        x86_core_base_machine_install_port_provider(machine, 0x1234u, 0x1234u,
            &port, &probe) != LIB_STATUS_OK ||
        x86_core_base_machine_bind_firmware_provider(machine, &firmware, LIB_NULL) !=
            LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != 1u ||
        x86_core_base_machine_set_trace_provider(machine, &trace) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK) goto done;
    if (x86_core_base_machine_debug_write_port(machine, 0x1234u, 0x5au) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_port(machine, 0x1234u, &value) != LIB_STATUS_OK ||
        value != 0x5au ||
        x86_core_base_machine_memory_write(machine, 0x100u, code, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_memory(machine, 0x100u, &byte, 1u) != LIB_STATUS_OK ||
        byte != code[0]) goto done;
    byte = 0xccu;
    if (x86_core_base_machine_memory_write(machine, 0xffff0u, &byte, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0xffff0u, &byte, 1u) != LIB_STATUS_OK ||
        byte != code[0]) goto done;
    if (x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        result.executed != 1u ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            &value) != LIB_STATUS_OK || value != 0x1234u ||
        x86_core_base_machine_debug_write_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            0x4321u) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX,
            &value) != LIB_STATUS_OK || value != 0x4321u ||
        x86_core_base_machine_debug_continue(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT ||
        x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
        time.elapsed_ticks == 0u ||
        x86_core_base_machine_capture_observation(machine, &observation) != LIB_STATUS_OK ||
        observation.elapsed_ticks != time.elapsed_ticks ||
        (probe.trace_events != 0u) != (X86_CORE_BASE_MACHINE_RUNTIME_TRACE_ENABLED != 0)) goto done;
    x86_core_base_machine_signal_processor_reset(LIB_NULL);
    if (x86_core_base_machine_signal_nmi(LIB_NULL) ||
        x86_core_base_machine_set_nmi_mask(machine, LIB_TRUE) != LIB_STATUS_OK ||
        x86_core_base_machine_signal_nmi(machine) ||
        x86_core_base_machine_set_nmi_mask(machine, LIB_FALSE) != LIB_STATUS_OK ||
        !x86_core_base_machine_signal_nmi(machine)) goto done;
    x86_core_base_machine_signal_processor_reset(machine);
    if (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_RESET_REQUESTED ||
        result.executed != 0u || result.linear_pc != 0xffff0u ||
        x86_core_base_machine_capture_time_observation(machine, &time) != LIB_STATUS_OK ||
        time.elapsed_ticks != observation.elapsed_ticks ||
        x86_core_base_machine_debug_read_memory(machine, 0x100u, &byte, 1u) != LIB_STATUS_OK ||
        byte != code[0] ||
        x86_core_base_machine_debug_read_port(machine, 0x1234u, &value) != LIB_STATUS_OK ||
        value != 0x5au || probe.read_tick != time.elapsed_ticks ||
        x86_core_base_machine_bus_read(machine, 0x1234u, &value) != LIB_STATUS_OK ||
        value != 0x5au || probe.read_tick != time.elapsed_ticks ||
        x86_core_base_machine_request_stop(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
        result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED) goto done;
    failed = 0;
done:
    if (x86_core_base_machine_destroy(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_destroy(LIB_NULL) != LIB_STATUS_OK) return 1;
    if (failed == 0) lib_c_printf("NEUTRAL-LINK:OK\n");
    return failed;
}
