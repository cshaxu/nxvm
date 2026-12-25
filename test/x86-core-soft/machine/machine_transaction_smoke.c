#include "support/exception_fixture.h"
#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "support/memory_alias_fixture.h"
#include "x86-core-soft/machine/machine.h"

typedef struct x86_core_soft_test_machine_transaction_probe {
    x86_core_base_machine_trace_event events[256];
    lib_u32 count;
    lib_u32 port_value;
} x86_core_soft_test_machine_transaction_probe;

typedef struct x86_core_soft_test_machine_transaction_state_probe {
    const x86_core_base_machine_transaction_state *state;
    lib_bool stale_at_begin;
    lib_u32 begin_count;
    lib_u32 commit_count;
    lib_u32 cancel_count;
    x86_core_base_machine_transaction_owner owner;
    x86_core_base_machine_transaction_kind kind;
} x86_core_soft_test_machine_transaction_state_probe;

typedef struct x86_core_soft_test_machine_dma_cycle_probe {
    x86_core_base_machine_context *machine;
    lib_u32 before_count;
    lib_u32 after_count;
    lib_u32 failed_write_count;
    lib_bool begin_seen_before_device;
    lib_bool memory_seen_before_device;
} x86_core_soft_test_machine_dma_cycle_probe;

static void x86_core_soft_test_machine_dma_cycle_before(void *owner, lib_u8 channel, lib_u16 *value)
{
    x86_core_soft_test_machine_dma_cycle_probe *probe = owner;
    (void)channel;
    ++probe->before_count;
    probe->begin_seen_before_device =
        probe->machine->transaction.owner == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA;
    *value = 0x66u;
}

static void x86_core_soft_test_machine_dma_cycle_after(void *owner, lib_u8 channel, lib_u16 *value)
{
    x86_core_soft_test_machine_dma_cycle_probe *probe = owner;
    lib_u8 observed = 0u;
    (void)channel;
    ++probe->after_count;
    probe->memory_seen_before_device =
        x86_core_base_machine_memory_inspect(probe->machine,
            0x11235u, (void *)&observed, 1u) == LIB_STATUS_OK &&
        observed == (lib_u8)*value;
}

static lib_status x86_core_soft_test_machine_dma_cycle_failing_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    x86_core_soft_test_machine_dma_cycle_probe *probe = owner;
    (void)physical; (void)source; (void)bytes;
    ++probe->failed_write_count;
    return LIB_STATUS_IO_ERROR;
}

static lib_status x86_core_soft_test_machine_dma_cycle_failing_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)owner; (void)physical; (void)bytes; (void)access;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_machine_transaction_trace(void *opaque,
    const x86_core_base_machine_trace_event *event)
{
    x86_core_soft_test_machine_transaction_probe *probe = (x86_core_soft_test_machine_transaction_probe *)opaque;

    if (probe != LIB_NULL && probe->count < 256u) {
        probe->events[probe->count++] = *event;
    }
}

static lib_status x86_core_soft_test_machine_transaction_port_read(void *opaque,
    lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_transaction_probe *probe = (x86_core_soft_test_machine_transaction_probe *)opaque;

    (void)port;
    if (probe == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = probe->port_value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_transaction_port_write(void *opaque,
    lib_u16 port, lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_transaction_probe *probe = (x86_core_soft_test_machine_transaction_probe *)opaque;

    (void)access_bytes;
    (void)port;
    if (probe == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    probe->port_value = value;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_machine_transaction_state_trace(void *opaque,
    x86_core_base_machine_transaction_owner owner, x86_core_base_machine_transaction_kind kind,
    x86_core_base_machine_transaction_phase phase, lib_u32 address,
    lib_u32 value, lib_u32 detail)
{
    x86_core_soft_test_machine_transaction_state_probe *probe = (x86_core_soft_test_machine_transaction_state_probe *)opaque;

    (void)address;
    (void)value;
    (void)detail;
    if (probe == LIB_NULL) return;
    probe->owner = owner;
    probe->kind = kind;
    if (phase == X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_BEGIN) {
        ++probe->begin_count;
        if (probe->state != LIB_NULL)
            probe->stale_at_begin = probe->state->bus_invalidation_seen;
    }
    if (phase == X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_COMMIT) ++probe->commit_count;
    if (phase == X86_CORE_BASE_MACHINE_TRANSACTION_PHASE_CANCEL) ++probe->cancel_count;
}

static lib_i32 x86_core_soft_test_machine_transaction_has_pair(const x86_core_soft_test_machine_transaction_probe *probe,
    lib_u32 begin_type,
    lib_u32 end_type, lib_u8 owner,
    lib_u8 kind)
{
    lib_u32 index;

    for (index = 0u; index + 1u < probe->count; ++index) {
        if (probe->events[index].type == begin_type &&
            probe->events[index + 1u].type == end_type &&
            (probe->events[index].detail & 0xffu) == owner &&
            ((probe->events[index].detail >> 8u) & 0xffu) == kind) {
            return 1;
        }
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_transaction_has_provenance_pair(const x86_core_soft_test_machine_transaction_probe *probe,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    lib_u32 index;

    for (index = 0u; index + 1u < probe->count; ++index) {
        if (probe->events[index].type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN &&
            probe->events[index + 1u].type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT &&
            (probe->events[index].detail & 0xffu) == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU &&
            ((probe->events[index].detail >> 8u) & 0xffu) ==
                X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ &&
            (probe->events[index].detail >> 16u) == provenance) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_transaction_has_port_write_value(const x86_core_soft_test_machine_transaction_probe *probe,
    lib_u16 port, lib_u8 value)
{
    lib_u32 index;

    if (probe == LIB_NULL) return 0;
    for (index = 0u; index < probe->count; ++index) {
        const x86_core_base_machine_trace_event *event = &probe->events[index];

        if (event->type == X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN &&
            (event->detail & 0xffu) == X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU &&
            ((event->detail >> 8u) & 0xffu) ==
                X86_CORE_BASE_MACHINE_TRANSACTION_CPU_PORT_WRITE &&
            event->address == port && event->value == value) return 1;
    }
    return 0;
}

static lib_i32 x86_core_soft_test_machine_transaction_find_external_cycle(const x86_core_soft_test_machine_transaction_probe *probe,
    lib_u32 type,
    x86_core_base_cpu_memory_access_provenance provenance,
    lib_u32 *out_index)
{
    lib_u32 index;

    if (probe == LIB_NULL || out_index == LIB_NULL) return 0;
    for (index = 0u; index < probe->count; ++index) {
        if (probe->events[index].type == type &&
            probe->events[index].detail == provenance) {
            *out_index = index;
            return 1;
        }
    }
    return 0;
}
static lib_u32 x86_core_soft_test_machine_transaction_count_external_cycles(
    const x86_core_soft_test_machine_transaction_probe *probe, lib_u32 type,
    x86_core_base_cpu_memory_access_provenance provenance)
{
    lib_u32 index;
    lib_u32 count = 0u;

    if (probe == LIB_NULL) return 0u;
    for (index = 0u; index < probe->count; ++index) {
        if (probe->events[index].type == type &&
            probe->events[index].detail == provenance) ++count;
    }
    return count;
}

lib_i32 main(void)
{
    static const x86_core_base_machine_port_provider port_provider = {
        x86_core_soft_test_machine_transaction_port_read, x86_core_soft_test_machine_transaction_port_write
    };
    static const lib_u8 code[] = {
        0xebu, 0x01u, 0x90u, 0xb0u, 0x5au, 0xe6u, 0xe0u,
        0xa0u, 0x10u, 0u, 0xf4u
    };
    static const lib_u8 reset_code[] = {
        0xb0u, 0x6cu, 0xe6u, 0xe0u, 0xf4u
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 16u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_base_machine_trace_provider trace;
    x86_core_base_machine_run_budget budget = {5u, 0u};
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_transaction_probe probe = {{{0}}, 0u, 0u};
    lib_u8 data = 0x3cu;
    x86_core_base_machine_context dma_machine = {0};
    x86_core_base_machine_transaction_state transaction = {0};
    x86_core_soft_test_machine_transaction_state_probe state_probe = {0};
    x86_core_soft_test_machine_dma_cycle_probe dma_probe = {0};
    lib_u16 cycle_value = 0u;
    lib_u32 external_begin = 0u;
    lib_u32 external_commit = 0u;
    lib_i32 failed = 0;

    trace.callback = x86_core_soft_test_machine_transaction_trace;
    trace.context = &probe;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    failed |= x86_core_soft_test_machine_support_fixture_register_reset_mapping(machine, 0xfffffff0u,
        0x000ffff0u, 16u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_install_port_provider(machine, 0x00e0u, 0x00e0u,
        &port_provider, &probe) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_write(machine, 0x000ffff0u, code, sizeof(code)) !=
        LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_write(machine, 0x10u, &data, 1u) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_set_trace_provider(machine, &trace) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK;
    if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    failed |= probe.port_value != 0x5au;
    failed |= !x86_core_soft_test_machine_transaction_has_pair(&probe, X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN,
        X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT,
        X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU,
        X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ);
    failed |= !x86_core_soft_test_machine_transaction_has_pair(&probe, X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_BEGIN,
        X86_CORE_BASE_MACHINE_TRACE_TRANSACTION_COMMIT,
        X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU,
        X86_CORE_BASE_MACHINE_TRANSACTION_CPU_PORT_WRITE);
    failed |= !x86_core_soft_test_machine_transaction_has_port_write_value(&probe, 0x00e0u, 0x5au);
    failed |= !x86_core_soft_test_machine_transaction_find_external_cycle(&probe,
        X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_BEGIN,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, &external_begin);
    failed |= !x86_core_soft_test_machine_transaction_find_external_cycle(&probe,
        X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_COMMIT,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, &external_commit);
    failed |= external_begin >= external_commit;
    /* Reset CS ends at FFFF. The branch starts a second window, clamped at
     * that limit; it must not publish a wrapped tail outside the segment. */
    failed |= x86_core_soft_test_machine_transaction_count_external_cycles(&probe,
        X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_BEGIN,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) != 2u;
    failed |= x86_core_soft_test_machine_transaction_count_external_cycles(&probe,
        X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_COMMIT,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) != 2u;
    failed |= !x86_core_soft_test_machine_transaction_has_provenance_pair(&probe,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH);
    failed |= x86_core_soft_test_machine_transaction_has_provenance_pair(&probe,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH);
    failed |= !x86_core_soft_test_machine_transaction_has_provenance_pair(&probe,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA);

    probe.count = 0u;
    failed |= x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_write(machine, 0x000ffff0u, reset_code,
        sizeof(reset_code)) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){3u, 0u},
        &result) != LIB_STATUS_OK;
    if (!failed) failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT;
    failed |= probe.port_value != 0x6cu;
    failed |= x86_core_soft_test_machine_transaction_count_external_cycles(&probe,
        X86_CORE_BASE_MACHINE_TRACE_CPU_EXTERNAL_CYCLE_BEGIN,
        X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH) != 1u;
    x86_core_base_machine_transaction_bind_trace(&transaction, x86_core_soft_test_machine_transaction_state_trace,
        &state_probe);
    failed |= x86_core_base_machine_transaction_begin(&transaction,
        X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA,
        X86_CORE_BASE_MACHINE_TRANSACTION_DMA_MEMORY_WRITE, 0x11234u, 1u, 2u) !=
        LIB_STATUS_OK;
    x86_core_base_machine_transaction_reset(&transaction);
    failed |= transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        transaction.committed_count != 0u || transaction.cancelled_count != 0u;
    failed |= state_probe.begin_count != 1u || state_probe.cancel_count != 1u ||
        state_probe.commit_count != 0u ||
        state_probe.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA ||
        state_probe.kind != X86_CORE_BASE_MACHINE_TRANSACTION_DMA_MEMORY_WRITE;

    dma_machine.lifecycle = X86_CORE_BASE_MACHINE_INITIALIZED;
    dma_machine.executor_memory = x86_core_base_machine_memory_map_create(2u * 1024u * 1024u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);
    if (dma_machine.executor_memory == LIB_NULL) return 1;
    lib_memory_set(&state_probe, 0, sizeof(state_probe));
    state_probe.state = &dma_machine.transaction;
    dma_machine.transaction.bus_invalidation_seen = LIB_TRUE;
    x86_core_base_machine_transaction_bind_trace(&dma_machine.transaction, x86_core_soft_test_machine_transaction_state_trace,
        &state_probe);
    /* Board tests drive the real 8237A. Here the same public memory-cycle
     * operation establishes a completed transaction before failure assays. */
    cycle_value = 0xa5u;
    failed |= x86_core_base_machine_dma_memory_cycle(&dma_machine, 0x11234u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &cycle_value,
        LIB_NULL, LIB_NULL, LIB_NULL) != LIB_STATUS_OK;
    cycle_value = 0u;
    failed |= dma_machine.transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        dma_machine.transaction.committed_count != 1u;
    failed |= state_probe.begin_count != 1u || state_probe.commit_count != 1u ||
        state_probe.stale_at_begin ||
        state_probe.cancel_count != 0u ||
        state_probe.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_DMA ||
        state_probe.kind != X86_CORE_BASE_MACHINE_TRANSACTION_DMA_MEMORY_WRITE;
    failed |= x86_core_base_machine_memory_read_physical(dma_machine.executor_memory, 0x11234u,
        (lib_uptr)&data, 1u, LIB_TRUE) != LIB_STATUS_OK || data != 0xa5u;

    dma_probe.machine = &dma_machine;
    failed |= x86_core_base_machine_dma_memory_cycle(&dma_machine, 0x200000u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &cycle_value,
        x86_core_soft_test_machine_dma_cycle_before, x86_core_soft_test_machine_dma_cycle_after, &dma_probe) == LIB_STATUS_OK;
    failed |= dma_probe.before_count != 0u || dma_probe.after_count != 0u ||
        dma_machine.transaction.committed_count != 1u ||
        dma_machine.transaction.cancelled_count != 0u;
    failed |= x86_core_base_machine_dma_memory_cycle(&dma_machine, 0x11235u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &cycle_value,
        x86_core_soft_test_machine_dma_cycle_before, x86_core_soft_test_machine_dma_cycle_after, &dma_probe) != LIB_STATUS_OK;
    failed |= dma_probe.before_count != 1u || dma_probe.after_count != 1u ||
        !dma_probe.begin_seen_before_device ||
        !dma_probe.memory_seen_before_device ||
        dma_machine.transaction.committed_count != 2u;
    failed |= x86_core_base_machine_install_memory_device_routes(&dma_machine,
            &(const x86_core_base_machine_memory_device_route){0x11240u, 1u,
                {x86_core_soft_test_machine_support_exception_read, x86_core_soft_test_machine_dma_cycle_failing_write, x86_core_soft_test_machine_dma_cycle_failing_query},
                X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL}, 1u, LIB_NULL, LIB_NULL, &dma_probe) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_dma_memory_cycle(&dma_machine, 0x11240u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &cycle_value,
        x86_core_soft_test_machine_dma_cycle_before, x86_core_soft_test_machine_dma_cycle_after, &dma_probe) != LIB_STATUS_IO_ERROR;
    failed |= dma_probe.before_count != 2u || dma_probe.after_count != 1u ||
        dma_probe.failed_write_count != 1u ||
        dma_machine.transaction.owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE ||
        dma_machine.transaction.committed_count != 2u ||
        dma_machine.transaction.cancelled_count != 1u;

    x86_core_base_machine_memory_map_destroy(dma_machine.executor_memory);
    x86_core_base_machine_destroy(machine);
    if (failed != 0) return 1;
    lib_c_printf("TRANSACTION:OK\n");
    lib_c_printf("CPU-MEMORY-PROVENANCE:OK\n");
    lib_c_printf("CPU-EXTERNAL-CYCLE:OK\n");
    lib_c_printf("CPU-PREFETCH-WINDOW:OK\n");
    return 0;
}
