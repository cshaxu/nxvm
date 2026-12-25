#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-soft/machine/machine.h"

static lib_status x86_core_soft_test_machine_overlay_read(void *opaque, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    lib_u8 *value = (lib_u8 *)opaque;

    (void)physical;
    (void)observe_only;
    if (value == LIB_NULL || destination == 0u || bytes != 1u || *value == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (*value == 0xffu) return LIB_STATUS_IO_ERROR;
    *(lib_u8 *)destination = *value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_overlay_write(void *opaque, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    lib_u8 *value = (lib_u8 *)opaque;

    (void)physical;
    if (value == LIB_NULL || source == 0u || bytes != 1u || *value == 0u) {
        return LIB_STATUS_UNSUPPORTED;
    }
    *value = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_overlay_query(void *opaque, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    const lib_u8 *value = (const lib_u8 *)opaque;

    (void)physical;
    (void)access;
    return value != LIB_NULL && bytes == 1u && *value != 0u ? LIB_STATUS_OK :
        LIB_STATUS_UNSUPPORTED;
}

typedef struct x86_core_soft_test_machine_instruction_read_provider {
    lib_u8 data;
    lib_u8 instruction;
    lib_bool decline_instruction;
} x86_core_soft_test_machine_instruction_read_provider;

static lib_status x86_core_soft_test_machine_instruction_read_data(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    x86_core_soft_test_machine_instruction_read_provider *provider = owner;

    (void)observe_only;
    if (provider == LIB_NULL || physical != 0x000c0000u || destination == 0u ||
        bytes != 1u) return LIB_STATUS_UNSUPPORTED;
    *(lib_u8 *)destination = provider->data;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_instruction_read_executable(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    x86_core_soft_test_machine_instruction_read_provider *provider = owner;

    (void)observe_only;
    if (provider == LIB_NULL || physical != 0x000c0000u || destination == 0u ||
        bytes != 1u || provider->decline_instruction) return LIB_STATUS_UNSUPPORTED;
    *(lib_u8 *)destination = provider->instruction;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_instruction_read_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)access;
    return owner != LIB_NULL && physical == 0x000c0000u && bytes == 1u ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_i32 x86_core_soft_test_machine_instruction_read_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    x86_core_soft_test_machine_instruction_read_provider provider = {0x11u, 0x22u, LIB_FALSE};
    const x86_core_base_machine_memory_device_route route = {0x000c0000u, 1u,
        {x86_core_soft_test_machine_instruction_read_data, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_instruction_read_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 value = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_set_memory_instruction_read(machine,
        &provider, x86_core_soft_test_machine_instruction_read_executable) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_install_memory_device_routes(machine, &route, 1u,
            LIB_NULL, LIB_NULL, &provider) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_instruction_read(machine, &provider,
            x86_core_soft_test_machine_instruction_read_executable) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_soft_machine_cpu_bus.read_memory(machine, 0x000c0000u,
        &value, 1u, X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA, LIB_FALSE, LIB_FALSE, 0u) !=
            LIB_STATUS_OK || value != provider.data;
    value = 0u;
    if (!failed) failed |= x86_core_soft_machine_cpu_bus.read_memory(machine, 0x000c0000u,
        &value, 1u, X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_FETCH, LIB_FALSE,
        LIB_FALSE, 0u) != LIB_STATUS_OK || value != provider.instruction;
    provider.decline_instruction = LIB_TRUE;
    value = 0u;
    if (!failed) failed |= x86_core_soft_machine_cpu_bus.read_memory(machine, 0x000c0000u,
        &value, 1u, X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_FALSE,
        LIB_FALSE, 0u) != LIB_STATUS_OK || value != provider.data;
    x86_core_base_machine_destroy(machine);
    return failed;
}

typedef struct x86_core_soft_test_machine_registration_failure_provider {
    lib_status query_status;
    lib_status read_status;
    lib_status write_status;
    lib_u32 query_count;
    lib_u32 write_count;
    x86_core_base_machine_memory_access query_access;
    lib_u32 failure_count;
    lib_u32 failure_address;
    lib_uptr failure_bytes;
    x86_core_base_machine_memory_access failure_access;
    lib_status failure_status;
} x86_core_soft_test_machine_registration_failure_provider;

static lib_status x86_core_soft_test_machine_registration_failure_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    x86_core_soft_test_machine_registration_failure_provider *provider = owner;

    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return provider == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT : provider->read_status;
}

static lib_status x86_core_soft_test_machine_registration_failure_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    x86_core_soft_test_machine_registration_failure_provider *provider = owner;

    (void)physical;
    (void)source;
    (void)bytes;
    if (provider == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++provider->write_count;
    return provider->write_status;
}

static lib_status x86_core_soft_test_machine_registration_failure_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    x86_core_soft_test_machine_registration_failure_provider *provider = owner;

    (void)physical;
    (void)bytes;
    if (provider == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    ++provider->query_count;
    provider->query_access = access;
    return provider->query_status;
}

static void x86_core_soft_test_machine_registration_failure_note(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access, lib_status status)
{
    x86_core_soft_test_machine_registration_failure_provider *provider = owner;

    ++provider->failure_count;
    provider->failure_address = physical;
    provider->failure_bytes = bytes;
    provider->failure_access = access;
    provider->failure_status = status;
}

static lib_i32 x86_core_soft_test_machine_registration_failure_observer_contract(lib_size route_bytes)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    x86_core_soft_test_machine_registration_failure_provider provider = {
        .query_status = LIB_STATUS_IO_ERROR,
        .read_status = LIB_STATUS_IO_ERROR,
        .write_status = LIB_STATUS_IO_ERROR
    };
    const x86_core_base_machine_memory_device_route route = {
        0x8000u, route_bytes,
        {x86_core_soft_test_machine_registration_failure_read, x86_core_soft_test_machine_registration_failure_write,
            x86_core_soft_test_machine_registration_failure_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, x86_core_soft_test_machine_registration_failure_note
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 value = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_install_memory_device_routes(machine, &route,
        1u, LIB_NULL, LIB_NULL, &provider) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x8000u, &value, 1u) !=
            LIB_STATUS_IO_ERROR || provider.failure_count != 1u ||
        provider.failure_address != 0x8000u || provider.failure_bytes != 1u ||
        provider.failure_access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
        provider.failure_status != LIB_STATUS_IO_ERROR;
    provider.failure_count = 0u;
    provider.query_status = LIB_STATUS_UNSUPPORTED;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_OK || provider.failure_count != 0u;
    provider.query_status = LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_IO_ERROR || provider.failure_count != 1u ||
        provider.failure_access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ;
    provider.failure_count = 0u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_IO_ERROR || provider.failure_count != 1u ||
        provider.failure_access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
    const lib_u32 queries = provider.query_count;
    provider.failure_count = 0u;
    provider.write_status = LIB_STATUS_OK;
    provider.query_status = LIB_STATUS_IO_ERROR;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_IO_ERROR || provider.failure_count != 1u || provider.write_count != 1u ||
        provider.query_count != queries + 1u ||
        provider.query_access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE;
    provider.failure_count = 0u;
    provider.query_status = LIB_STATUS_UNSUPPORTED;
    value = 0x44u;
    if (!failed) failed |= x86_core_base_machine_memory_write(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_OK || provider.write_count != 1u || provider.failure_count != 0u ||
        provider.query_count != queries + 2u;
    value = 0u;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x8000u, &value, 1u) !=
        LIB_STATUS_OK || value != 0x44u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

typedef struct x86_core_soft_test_machine_dma_probe { lib_u32 before, after; lib_u16 observed; } x86_core_soft_test_machine_dma_probe;
static void x86_core_soft_test_machine_dma_before(void *owner, lib_u8 channel, lib_u16 *value)
{
    x86_core_soft_test_machine_dma_probe *probe = owner;
    if (channel == 2u) ++probe->before;
    *value = 0x1234u;
}
static void x86_core_soft_test_machine_dma_after(void *owner, lib_u8 channel, lib_u16 *value)
{
    x86_core_soft_test_machine_dma_probe *probe = owner;
    if (channel == 2u) ++probe->after;
    probe->observed = *value;
}

static lib_i32 x86_core_soft_test_machine_dma_memory_contract(x86_core_base_machine_context *machine, lib_u8 *overlay)
{
    x86_core_soft_test_machine_dma_probe probe = {0};
    lib_u16 value = 0u;
    for (lib_u8 bytes = 1u; bytes <= 2u; ++bytes) {
        if (x86_core_base_machine_dma_memory_cycle(machine, 0x200u, bytes, 2u,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &value, x86_core_soft_test_machine_dma_before, x86_core_soft_test_machine_dma_after, &probe) != LIB_STATUS_OK ||
            x86_core_base_machine_dma_memory_cycle(machine, 0x200u, bytes, 2u,
                X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, x86_core_soft_test_machine_dma_before, x86_core_soft_test_machine_dma_after, &probe) != LIB_STATUS_OK ||
            (value & (bytes == 1u ? 0xffu : 0xffffu)) != (bytes == 1u ? 0x34u : 0x1234u) ||
            probe.before != bytes * 2u || probe.after != bytes * 2u) return 1;
    }
    if (x86_core_base_machine_dma_memory_cycle(machine, 0x200u, 3u, 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, x86_core_soft_test_machine_dma_before, x86_core_soft_test_machine_dma_after, &probe) != LIB_STATUS_INVALID_ARGUMENT ||
        probe.before != 4u || probe.after != 4u) return 1;
    *overlay = 0xffu;
    if (x86_core_base_machine_dma_memory_cycle(machine, 0x000f0000u, 1u, 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, x86_core_soft_test_machine_dma_before, x86_core_soft_test_machine_dma_after, &probe) != LIB_STATUS_IO_ERROR ||
        probe.before != 5u || probe.after != 4u) return 1;
    *overlay = 0x3cu;
    /* A failed memory stage must release the transaction for the next cycle. */
    if (x86_core_base_machine_dma_memory_cycle(machine, 0x000f0000u, 1u, 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, x86_core_soft_test_machine_dma_before, x86_core_soft_test_machine_dma_after, &probe) != LIB_STATUS_OK ||
        (probe.observed & 0xffu) != 0x3cu || probe.before != 6u || probe.after != 5u) return 1;
    return 0;
}

typedef struct x86_core_soft_test_machine_parity_delivery {
    lib_u32 faults;
    lib_u32 physical;
    lib_u32 writes;
} x86_core_soft_test_machine_parity_delivery;

static void x86_core_soft_test_machine_parity_delivery_fault(void *owner, lib_u32 physical)
{
    x86_core_soft_test_machine_parity_delivery *delivery = owner;
    ++delivery->faults;
    delivery->physical = physical;
}

static void x86_core_soft_test_machine_parity_delivery_write(void *owner, lib_u32 physical, lib_uptr bytes)
{
    x86_core_soft_test_machine_parity_delivery *delivery = owner;
    if (physical == 0x12346u && bytes == 1u) ++delivery->writes;
}

static const x86_core_base_machine_memory_watch x86_core_soft_test_machine_all_writes = {
    0u, LIB_UINT32_MAX, x86_core_soft_test_machine_parity_delivery_write};

static lib_i32 x86_core_soft_test_machine_parity_delivery_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386
    };
    const x86_core_base_machine_memory_parity_config parity = {
        1024u * 1024u, x86_core_soft_test_machine_parity_delivery_fault
    };
    x86_core_soft_test_machine_parity_delivery delivery = {0};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 value = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_install_memory_device_routes(machine,
        LIB_NULL, 0u, &x86_core_soft_test_machine_all_writes, &parity, &delivery) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x12345u, &(lib_u8){0x5bu}, 1u) !=
            LIB_STATUS_OK;
    if (!failed) {
        lib_u8 *storage = (lib_u8 *)x86_core_base_machine_memory_map_storage(machine->executor_memory).backing;
        storage[0x12345u] ^= 1u;
        failed |= x86_core_base_machine_memory_read(machine, 0x12345u, &value, 1u) !=
            LIB_STATUS_OK || value != 0x5au || delivery.faults != 1u ||
            delivery.physical != 0x12345u || delivery.writes != 0u ||
            x86_core_base_machine_memory_write(machine, 0x12346u,
                &(lib_u8){0xa5u}, 1u) != LIB_STATUS_OK || delivery.writes != 1u ||
            x86_core_base_machine_memory_read(machine, 0x12346u, &value, 1u) != LIB_STATUS_OK ||
            value != 0xa5u || delivery.faults != 1u;
        /* The preceding read warms the page proof. Invalid writes must still
         * fail without changing RAM, parity or the observer count. */
        for (lib_bool invalid = 2u; invalid < 4u; ++invalid) {
            failed |= x86_core_base_machine_memory_write_physical(machine->executor_memory,
                0x12346u, (lib_uptr)&(lib_u8){0xffu}, 1u, invalid) !=
                    LIB_STATUS_INVALID_ARGUMENT;
        }
        failed |= x86_core_base_machine_memory_read(machine, 0x12346u, &value, 1u) !=
            LIB_STATUS_OK || value != 0xa5u || delivery.writes != 1u ||
            delivery.faults != 1u;
        lib_u8 span[6];
        lib_memory_set(span, 0xff, sizeof(span));
        const lib_u64 committed = machine->transaction.committed_count;
        failed |= x86_core_soft_machine_cpu_bus.read_prefetch_span(machine, 0x12345u,
            span, sizeof(span), LIB_FALSE) || span[0] != 0xffu ||
            machine->transaction.committed_count != committed;
        failed |= !x86_core_soft_machine_cpu_bus.read_prefetch_span(machine, 0x12345u,
            span, sizeof(span), LIB_TRUE) || span[0] != 0x5au || delivery.faults != 1u;
        for (lib_u32 n = 0u; n < 256u; ++n) {
            const lib_u8 input = (lib_u8)n;
            lib_u8 expected = 0u;
            for (lib_u32 bit = 0u; bit < 8u; ++bit) expected ^= (n >> bit) & 1u;
            failed |= x86_core_base_machine_memory_write(machine, 0x12346u, &input, 1u) !=
                LIB_STATUS_OK ||
                x86_core_base_machine_memory_read(machine, 0x12346u, &value, 1u) != LIB_STATUS_OK ||
                value != input || delivery.faults != 1u;
            /* Change data without changing parity. A byte containing only the
             * reference parity bit must still read without a fault. */
            storage[0x12346u] = expected;
            failed |= x86_core_base_machine_memory_read(machine, 0x12346u, &value, 1u) !=
                LIB_STATUS_OK || value != expected || delivery.faults != 1u;
        }
        failed |= delivery.writes != 257u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_cpu_overlay_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386};
    const x86_core_base_machine_memory_alias_config alias = {0x200u, 0x300u, 16u};
    const x86_core_base_machine_memory_device_route route = {
        0x200u, 1u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_OVERLAY, LIB_NULL};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 overlay = 0u;
    lib_u8 read = 0u;
    lib_u16 dma = 0u;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;

    if (!failed) failed |= x86_core_base_machine_install_memory_aliases(machine,
            &alias, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_device_routes(machine, &route, 1u,
            LIB_NULL, LIB_NULL, &overlay) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x200u, &(lib_u8){0x11u}, 1u) != LIB_STATUS_OK;
    overlay = 0x33u;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x200u, &read, 1u) !=
            LIB_STATUS_OK || read != 0x33u ||
        x86_core_base_machine_memory_read_instruction_physical(machine->executor_memory,
            0x200u, (lib_uptr)&read, 1u) != LIB_STATUS_OK || read != 0x33u ||
        x86_core_base_machine_dma_memory_cycle(machine, 0x200u, 1u, 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &dma, LIB_NULL, LIB_NULL, LIB_NULL) !=
            LIB_STATUS_OK || dma != 0x11u;
    dma = 0x66u;
    if (!failed) failed |= x86_core_base_machine_dma_memory_cycle(machine, 0x200u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &dma, LIB_NULL, LIB_NULL, LIB_NULL) !=
            LIB_STATUS_OK || overlay != 0x33u;
    overlay = 0xffu;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x200u, &read, 1u) !=
            LIB_STATUS_IO_ERROR ||
        x86_core_base_machine_dma_memory_cycle(machine, 0x200u, 1u, 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &dma, LIB_NULL, LIB_NULL, LIB_NULL) !=
            LIB_STATUS_OK || dma != 0x66u;
    overlay = 0u;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x200u, &read, 1u) !=
        LIB_STATUS_OK || read != 0x66u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_registration_cache_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    if (owner == LIB_NULL || destination == 0u || physical < 0x8000u ||
        physical >= 0x8010u || bytes == 0u || bytes > 0x8010u - physical) return LIB_STATUS_UNSUPPORTED;
    lib_memory_set((void *)destination, *(const lib_u8 *)owner, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_registration_cache_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)access;
    if (owner == LIB_NULL || physical < 0x8000u || physical >= 0x8010u ||
        bytes == 0u || bytes > 0x8010u - physical ||
        (*(const lib_u8 *)owner == 3u && bytes != 1u)) return LIB_STATUS_UNSUPPORTED;
    if (*(const lib_u8 *)owner == 4u && bytes != 1u) return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_soft_test_machine_registration_cache_probe(void *owner, lib_u32 physical, lib_size bytes)
{
    return owner != LIB_NULL && (*(const lib_u8 *)owner == 1u ||
        *(const lib_u8 *)owner == 3u || *(const lib_u8 *)owner == 4u) &&
        physical == 0x8000u && bytes == 16u;
}

static lib_i32 x86_core_soft_test_machine_registration_provider_cache_contract(void)
{
    x86_core_base_machine_context machine = {.lifecycle = X86_CORE_BASE_MACHINE_INITIALIZED};
    const x86_core_base_machine_memory_device_route whole = {
        0x8000u, 16u, {x86_core_soft_test_machine_registration_cache_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_registration_cache_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    const x86_core_base_machine_memory_device_route narrow = {
        0x8008u, 1u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL};
    lib_u8 owner = 1u, other = 1u;
    lib_bool enabled = LIB_TRUE;
    lib_u32 address = 0u;
    lib_i32 failed = 0;
    x86_core_base_machine_memory_map *memory = x86_core_base_machine_memory_map_create(0x10000u,
        (x86_core_base_machine_address_decode){0}, LIB_NULL, LIB_NULL);

    if (memory == LIB_NULL) return 1;
    machine.executor_memory = memory;
    failed |= x86_core_base_machine_install_memory_device_routes(&machine, &whole, 1u,
        LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    failed |= x86_core_base_machine_set_memory_cache_probe(&machine, LIB_NULL,
        x86_core_soft_test_machine_registration_cache_probe) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_cache_probe(&machine, &owner, LIB_NULL) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_cache_probe(&machine, &other,
            x86_core_soft_test_machine_registration_cache_probe) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_cache_probe(&machine, &owner,
            x86_core_soft_test_machine_registration_cache_probe) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || !enabled || address != 0x8000u;
    /* Byte routes can agree while the actual full-line route declines. */
    owner = 3u;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    owner = 4u;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    owner = 2u;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    owner = 1u;
    failed |= x86_core_base_machine_install_memory_device_routes(&machine, &narrow, 1u,
        LIB_NULL, LIB_NULL, &other) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    failed |= x86_core_base_machine_remove_memory_device_routes(&machine, &other) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || !enabled;
    failed |= x86_core_base_machine_set_memory_instruction_read(&machine, &owner, x86_core_soft_test_machine_overlay_read) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
        LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    /* Reused provider slots must not inherit either optional callback. */
    failed |= x86_core_base_machine_remove_memory_device_routes(&machine, &owner) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_device_routes(&machine, &whole, 1u,
            LIB_NULL, LIB_NULL, &other) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_query_cpu_cache(memory, 0x8000u, LIB_FALSE,
            LIB_TRUE, &address, &enabled) != LIB_STATUS_OK || enabled;
    x86_core_base_machine_memory_map_destroy(memory);
    return failed;
}

typedef struct x86_core_soft_test_machine_movable_range_fixture {
    lib_u8 value;
    lib_u32 reads;
} x86_core_soft_test_machine_movable_range_fixture;

static lib_status x86_core_soft_test_machine_range_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    x86_core_soft_test_machine_movable_range_fixture *fixture = owner;
    (void)physical;
    if (owner == LIB_NULL || destination == 0u || bytes == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!observe_only) ++fixture->reads;
    lib_memory_set((void *)destination, fixture->value, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_range_write(void *owner, lib_u32 physical, lib_uptr source,
    lib_uptr bytes)
{
    x86_core_soft_test_machine_movable_range_fixture *fixture = owner;
    (void)physical;
    if (fixture == LIB_NULL || source == 0u || bytes != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    fixture->value = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_range_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)physical;
    (void)access;
    return owner != LIB_NULL && bytes != 0u ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT;
}

static lib_bool x86_core_soft_test_machine_range_cache_probe(void *owner, lib_u32 physical, lib_size bytes)
{
    return owner != LIB_NULL && (physical & 15u) == 0u && bytes == 16u;
}

static lib_bool x86_core_soft_test_machine_range_cpu_read(x86_core_base_machine_context *machine, lib_u32 eip,
    lib_u32 steps, lib_u8 expected)
{
    const x86_core_base_cpu_debug_register_patch entry = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CS) |
            X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_EIP),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CS] = 0u, [X86_CORE_BASE_CPU_DEBUG_EIP] = eip}};
    x86_core_base_machine_run_result result = {0};
    lib_u32 eax;
    if (x86_core_base_machine_debug_patch_registers(machine, &entry) != LIB_STATUS_OK)
        return LIB_FALSE;
    for (lib_u32 i = 0u; i < steps; ++i)
        if (x86_core_base_machine_debug_step(machine, &result) != LIB_STATUS_OK ||
            result.executed != 1u) return LIB_FALSE;
    return x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_EAX, &eax) ==
        LIB_STATUS_OK && (eax & 0xffu) == expected;
}

static lib_i32 x86_core_soft_test_machine_movable_range_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80486SX};
    const x86_core_base_cpu_debug_register_patch cr0 = {
        .mask = X86_CORE_BASE_CPU_DEBUG_REGISTER_MASK(X86_CORE_BASE_CPU_DEBUG_CR0),
        .values = {[X86_CORE_BASE_CPU_DEBUG_CR0] = 0x10u}};
    const x86_core_base_machine_memory_device_route provider = {
        0x9000u, 16u, {x86_core_soft_test_machine_range_read, x86_core_soft_test_machine_range_write, x86_core_soft_test_machine_range_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL};
    const lib_u8 code[] = {0xb8u, 0u, 0u, 0x8eu, 0xd8u, 0xa0u, 0u, 0x20u};
    const lib_u8 ram = 0x42u;
    const lib_u8 device_write = 0x66u;
    x86_core_soft_test_machine_movable_range_fixture overlay = {.value = 0x3cu};
    lib_u8 value = 0u;
    lib_u32 reads = 0u;
    lib_bool fill = LIB_FALSE;
    lib_u32 decoded = 0u;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_install_memory_device_routes(machine, &provider,
        1u, LIB_NULL, LIB_NULL, &overlay) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_cache_probe(machine, &overlay, x86_core_soft_test_machine_range_cache_probe) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x1000u, code, sizeof(code)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x2000u, &ram, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_device_range(machine, &overlay, 0u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_query_cpu_cache(machine->executor_memory, 0x2000u,
            LIB_FALSE, LIB_TRUE, &decoded, &fill) != LIB_STATUS_OK || !fill ||
        x86_core_base_machine_debug_patch_registers(machine, &cr0) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_range_cpu_read(machine, 0x1000u, 3u, ram) ||
        x86_core_base_machine_memory_read(machine, 0x2000u, &value, 1u) != LIB_STATUS_OK ||
        value != ram ||
        x86_core_base_machine_set_memory_device_range(machine, &overlay, 0x2000u, 16u) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_range_cpu_read(machine, 0x1005u, 1u, overlay.value) || overlay.reads == 0u;
    reads = overlay.reads;
    if (!failed) failed |= !x86_core_soft_test_machine_range_cpu_read(machine, 0x1005u, 1u, overlay.value) ||
        overlay.reads != reads ||
        x86_core_base_machine_memory_write(machine, 0x2000u, &device_write, 1u) != LIB_STATUS_OK ||
        overlay.value != device_write || !x86_core_soft_test_machine_range_cpu_read(machine, 0x1005u, 1u, device_write);
    reads = overlay.reads;
    if (!failed) failed |= !x86_core_soft_test_machine_range_cpu_read(machine, 0x1005u, 1u, device_write) ||
        overlay.reads != reads ||
        x86_core_base_machine_set_memory_device_range(machine, &overlay, 0x3000u, 16u) != LIB_STATUS_OK ||
        !x86_core_soft_test_machine_range_cpu_read(machine, 0x1005u, 1u, ram) ||
        x86_core_base_machine_memory_read(machine, 0x3000u, &value, 1u) != LIB_STATUS_OK ||
        value != overlay.value ||
        x86_core_base_machine_set_memory_device_range(machine, &overlay, LIB_UINT32_MAX, 2u) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_device_range(machine, &ram, 0u, 0u) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_set_memory_device_range(machine, &overlay, 0u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x3000u, &value, 1u) != LIB_STATUS_OK || value != 0u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_ambiguous_range_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386};
    const x86_core_base_machine_memory_device_route routes[] = {
        {0x8000u, 1u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL},
        {0x9000u, 1u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL}};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 owner = 0x3cu;
    lib_i32 failed = x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK;
    if (!failed) failed |= x86_core_base_machine_install_memory_device_routes(machine, routes,
            2u, LIB_NULL, LIB_NULL, &owner) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_device_range(machine, &owner, 0x3000u, 1u) !=
            LIB_STATUS_INVALID_STATE ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK;
    lib_u8 observed = 0u;
    owner = 0x5au;
    for (lib_u32 at = 0x8000u; at <= 0x9000u; at += 0x1000u)
        failed |= x86_core_base_machine_memory_read(machine, at, &observed, 1u) !=
            LIB_STATUS_OK || observed != owner;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_partial_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    lib_memory_copy((void *)destination, (lib_u8 *)owner + (physical - 0x8000u), bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_partial_write(void *owner, lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    lib_memory_copy((lib_u8 *)owner + (physical - 0x8000u), (const void *)source, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_partial_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)access;
    if (bytes == 2u) {
        ++((lib_u8 *)owner)[2];
        if (physical == 0x8000u && ((lib_u8 *)owner)[3] != 0u)
            return LIB_STATUS_OK;
    }
    if (physical == 0x8000u && bytes == 1u && ((lib_u8 *)owner)[1] == 0xeeu)
        return LIB_STATUS_IO_ERROR;
    return physical == 0x8000u && bytes == 1u ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_soft_test_machine_full_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner; (void)physical; (void)bytes; (void)access;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_partial_claim_contract(lib_bool sole_page)
{
    const x86_core_base_machine_memory_alias_config fallback = {0x8000u, 0x5000u, 2u};
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386};
    const x86_core_base_machine_memory_device_route upper = {
        0x8000u, sole_page ? 4096u : 2u, {x86_core_soft_test_machine_partial_read, x86_core_soft_test_machine_partial_write, x86_core_soft_test_machine_partial_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL, LIB_NULL};
    const x86_core_base_machine_memory_device_route lower = {
        0x8000u, 2u, {x86_core_soft_test_machine_partial_read, x86_core_soft_test_machine_partial_write, x86_core_soft_test_machine_full_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL};
    const lib_u8 input[2] = {0x31u, 0x42u};
    lib_u8 top[4] = {0u, 0u, 0u, 0u}, bottom[2] = {0u, 0u}, output[2] = {0u, 0u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    failed = x86_core_base_machine_install_memory_device_routes(machine, &upper, 1u,
            LIB_NULL, LIB_NULL, top) != LIB_STATUS_OK ||
        (sole_page && x86_core_base_machine_install_memory_aliases(machine, &fallback, 1u,
            LIB_FALSE) != LIB_STATUS_OK) ||
        (!sole_page && x86_core_base_machine_install_memory_device_routes(machine, &lower, 1u,
            LIB_NULL, LIB_NULL, bottom) != LIB_STATUS_OK) ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x8000u, input, 2u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x8000u, output, 2u) != LIB_STATUS_OK ||
        top[0] != input[0] || (!sole_page && bottom[1] != input[1]) || top[2] != 2u ||
        lib_memory_compare(input, output, sizeof(input)) != 0;
    top[1] = 0xeeu;
    failed |= x86_core_base_machine_memory_read(machine, 0x8000u, output, 2u) != LIB_STATUS_IO_ERROR ||
        x86_core_base_machine_memory_write(machine, 0x8000u, input, 2u) != LIB_STATUS_IO_ERROR ||
        top[2] != 4u;
    if (sole_page && !failed) {
        if (x86_core_base_machine_memory_read(machine, 0x5001u, output, 1u) != LIB_STATUS_OK ||
            output[0] != input[1]) failed = 1;
        top[1] = 0x68u;
        top[3] = 1u;
        failed |= x86_core_base_machine_memory_read(machine, 0x8000u, output, 2u) != LIB_STATUS_OK ||
            output[0] != input[0] || output[1] != top[1] || top[2] != 5u;
        top[3] = 0u;
        failed |= x86_core_base_machine_memory_read(machine, 0x8000u, output, 2u) != LIB_STATUS_OK ||
            output[0] != input[0] || output[1] != input[1] || top[2] != 6u;
    }
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_masked_span_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 2u * 1024u * 1024u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .address_decode = {0u, LIB_UINT32_MAX, 0u}};
    x86_core_base_machine_context *machine = LIB_NULL;
    const lib_u8 input[2] = {0x31u, 0x42u};
    lib_u8 output[2] = {0u, 0u};
    lib_i32 failed;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    failed = x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x100000u, input, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read_instruction_physical(
            machine->executor_memory, 0x100000u, (lib_uptr)output, 1u) != LIB_STATUS_OK ||
        output[0] != input[0] ||
        x86_core_base_machine_memory_write(machine, 0x101000u, input + 1u, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x101000u, output, 1u) != LIB_STATUS_OK ||
        output[0] != input[1] ||
        x86_core_base_machine_signal_address_clear_mask(machine, 0x100000u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read_instruction_physical(
            machine->executor_memory, 0x100000u, (lib_uptr)output, 1u) != LIB_STATUS_OK ||
        output[0] != 0u ||
        x86_core_base_machine_memory_read(machine, 0x101000u, output, 1u) != LIB_STATUS_OK ||
        output[0] != 0u ||
        x86_core_base_machine_memory_write(machine, 0xfffffu, input, sizeof(input)) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0xfffffu, output, sizeof(output)) != LIB_STATUS_OK ||
        lib_memory_compare(input, output, sizeof(input)) != 0 ||
        x86_core_base_machine_memory_read(machine, 0u, output, 1u) != LIB_STATUS_OK || output[0] != input[1];
    if (failed) lib_c_printf("masked span failure: %u %u\n", output[0], output[1]);
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_status x86_core_soft_test_machine_prefetch_fixture_read(void *opaque, lib_u32 address,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)address;
    (void)observe_only;
    lib_memory_set((void *)destination, *(const lib_u8 *)opaque, bytes);
    return LIB_STATUS_OK;
}

static const lib_u8 *x86_core_soft_test_machine_prefetch_fixture_span(void *opaque, lib_u32 address, lib_size bytes)
{
    (void)address;
    return bytes <= 6u && *(const lib_u8 *)opaque != 0u ? opaque : LIB_NULL;
}

static lib_i32 x86_core_soft_test_machine_live_prefetch_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_AM386SXLV,
        .address_decode = {0u, LIB_UINT32_MAX, 0u}
    };
    const x86_core_base_machine_memory_device_route first = {
        0x8000u, 4096u, {x86_core_soft_test_machine_prefetch_fixture_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_full_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL, LIB_NULL
    };
    x86_core_base_machine_memory_device_route second = first;
    second.physical_start = 0x9000u;
    const x86_core_soft_cpu_bus_provider *bus = &x86_core_soft_machine_cpu_bus;
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_u8 bank[6], unopted = 0xa5u, bytes[6] = {0};
    lib_i32 failed = 1;

    lib_memory_set(bank, 0x5au, sizeof(bank));
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK)
        return 1;
    if (x86_core_base_machine_install_memory_device_routes(machine, &first, 1u,
            LIB_NULL, LIB_NULL, &bank) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_device_routes(machine, &second, 1u,
            LIB_NULL, LIB_NULL, &unopted) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_read_span(machine, &bank,
            x86_core_soft_test_machine_prefetch_fixture_span) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK)
        goto done;

    lib_u8 warm;
    if (bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_memory(machine, 0x8000u, &warm, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        warm != bank[0])
        goto done;
    x86_core_base_machine_transaction_state *state = &machine->transaction;
    const lib_u64 start = state->committed_count;
    if (!bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_FALSE) ||
        state->committed_count != start + 4u || state->address != 0x8006u ||
        state->value != 1u || state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_NONE)
        goto done;
    for (lib_size i = 0u; i < sizeof(bytes); ++i)
        if (bytes[i] != bank[0]) goto done;

    lib_memory_set(bank, 0x3cu, sizeof(bank));
    if (!bus->read_prefetch_span(machine, 0x8002u, bytes, sizeof(bytes), LIB_FALSE) ||
        state->committed_count != start + 7u || state->address != 0x8006u ||
        state->value != 2u)
        goto done;
    for (lib_size i = 0u; i < sizeof(bytes); ++i)
        if (bytes[i] != bank[0]) goto done;

    lib_memory_set(bytes, 0xffu, sizeof(bytes));
    lib_memory_set(bank, 0u, sizeof(bank));
    if (bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_memory(machine, 0x9000u, &warm, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        warm != unopted)
        goto done;
    lib_memory_set(bank, 0x5au, sizeof(bank));
    if (bus->read_prefetch_span(machine, 0x9001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_prefetch_span(machine, 0x8ffdu, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_TRUE) ||
        state->committed_count != start + 8u)
        goto done;
    for (lib_size i = 0u; i < sizeof(bytes); ++i)
        if (bytes[i] != 0xffu) goto done;

    if (x86_core_base_machine_transaction_begin(state, X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU,
            X86_CORE_BASE_MACHINE_TRANSACTION_CPU_MEMORY_READ, 0x8001u, 1u, 0u) != LIB_STATUS_OK)
        goto done;
    if (bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_FALSE) ||
        state->owner != X86_CORE_BASE_MACHINE_TRANSACTION_OWNER_CPU ||
        state->committed_count != start + 8u || bytes[0] != 0xffu)
        goto done;
    x86_core_base_machine_transaction_cancel(state);
    lib_memory_set(bytes, 0xffu, sizeof(bytes));
    if (x86_core_base_machine_reindex_memory_device_range(machine, &bank, 0xa000u, 4096u) != LIB_STATUS_OK ||
        bus->read_prefetch_span(machine, 0x8001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bus->read_prefetch_span(machine, 0xa001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bytes[0] != 0xffu ||
        bus->read_memory(machine, 0xa000u, &warm, 1u,
            X86_CORE_BASE_CPU_MEMORY_ACCESS_INSTRUCTION_PREFETCH, LIB_FALSE, LIB_FALSE, 0u) != LIB_STATUS_OK ||
        warm != bank[0] ||
        !bus->read_prefetch_span(machine, 0xa001u, bytes, sizeof(bytes), LIB_FALSE) ||
        bytes[0] != bank[0] || bytes[5] != bank[0])
        goto done;
    failed = 0;
done:
    x86_core_base_machine_destroy(machine);
    if (failed) lib_c_printf("live span guard failed\n");
    return failed;
}

static lib_i32 x86_core_soft_test_machine_live_page_boundary_contract(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .address_decode = {0u, LIB_UINT32_MAX, 0u}};
    const x86_core_base_machine_memory_device_route routes[] = {
        {0x8000u, 4096u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL},
        {0x9000u, 4096u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL}
    };
    lib_u8 first = 0x5au, second = 0xa5u, output[2] = {0u, 0u};
    const lib_u8 written[2] = {0x31u, 0x32u};
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    failed = x86_core_base_machine_install_memory_device_routes(machine, &routes[0], 1u,
            LIB_NULL, LIB_NULL, &first) != LIB_STATUS_OK ||
        x86_core_base_machine_install_memory_device_routes(machine, &routes[1], 1u,
            LIB_NULL, LIB_NULL, &second) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x8fffu, output, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x9000u, output + 1u, 1u) != LIB_STATUS_OK ||
        output[0] != first || output[1] != second ||
        x86_core_base_machine_memory_write_physical(machine->executor_memory, 0x8fffu,
            (lib_uptr)written, 1u, 2u) != LIB_STATUS_INVALID_ARGUMENT || first != 0x5au ||
        x86_core_base_machine_memory_write(machine, 0x8fffu, written, sizeof(written)) != LIB_STATUS_OK ||
        first != written[0] || second != written[1] ||
        x86_core_base_machine_memory_read_instruction_physical(machine->executor_memory,
            0x8fffu, (lib_uptr)output, sizeof(output)) != LIB_STATUS_OK ||
        output[0] != first || output[1] != second ||
        x86_core_base_machine_signal_address_clear_mask(machine, 0x1000u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_write(machine, 0x9000u, written, 1u) != LIB_STATUS_OK ||
        second != written[1] ||
        x86_core_base_machine_memory_read_instruction_physical(machine->executor_memory,
            0x8fffu, (lib_uptr)output, sizeof(output)) != LIB_STATUS_OK ||
        output[0] != first || output[1] != first ||
        x86_core_base_machine_signal_address_clear_mask(machine, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x9000u, output, 1u) != LIB_STATUS_OK ||
        output[0] != second ||
        x86_core_base_machine_reindex_memory_device_range(machine, &second, 0xb000u, 4096u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x9000u, output, 1u) != LIB_STATUS_OK ||
        output[0] != 0u ||
        x86_core_base_machine_memory_write(machine, 0x9000u, written, 1u) != LIB_STATUS_OK ||
        second != written[1] ||
        x86_core_base_machine_memory_read(machine, 0xb000u, output, 1u) != LIB_STATUS_OK ||
        output[0] != second ||
        x86_core_base_machine_memory_write(machine, 0xb000u, written, 1u) != LIB_STATUS_OK ||
        second != written[0];
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_enclosed_decode_window(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 65536u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .address_decode = {0x800au, 0x800bu, 8u}};
    const x86_core_base_machine_memory_device_route route = {
        0x8000u, 16u, {x86_core_soft_test_machine_partial_read, x86_core_soft_test_machine_partial_write, x86_core_soft_test_machine_full_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
    const lib_u8 expected[4] = {9u, 2u, 3u, 12u};
    const lib_u8 written[4] = {0x51u, 0x52u, 0x53u, 0x54u};
    lib_u8 backing[16], output[4];
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_i32 failed;

    for (lib_u8 index = 0u; index < sizeof(backing); ++index) backing[index] = index;
    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    failed = x86_core_base_machine_install_memory_device_routes(machine, &route, 1u,
            LIB_NULL, LIB_NULL, backing) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x8009u, output, sizeof(output)) != LIB_STATUS_OK ||
        lib_memory_compare(output, expected, sizeof(expected)) != 0 ||
        x86_core_base_machine_memory_write(machine, 0x8009u, written, sizeof(written)) != LIB_STATUS_OK ||
        backing[9] != written[0] || backing[2] != written[1] ||
        backing[3] != written[2] || backing[12] != written[3] ||
        backing[10] != 10u || backing[11] != 11u;
    x86_core_base_machine_destroy(machine);
    return failed;
}

static lib_i32 x86_core_soft_test_machine_route_geometry_instances(void)
{
    const x86_core_base_machine_memory_alias_config alias = {0x2001u, 0x5000u, 1u};
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 131072u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386};
    const x86_core_base_machine_memory_device_route move = {
        0x1000u, 1u, {x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL};
    static const lib_u8 rom[4096u] = {0x5au};
    x86_core_base_machine_context *machines[2] = {LIB_NULL, LIB_NULL};
    lib_u8 data[2] = {0x11u, 0x22u};
    lib_u8 value = 0u;
    lib_i32 failed = 0;
    for (lib_size i = 0u; i < 2u && !failed; ++i) {
        failed = x86_core_base_machine_neutral_create(&config, &machines[i]) != LIB_STATUS_OK ||
            x86_core_base_machine_install_memory_device_routes(machines[i], &move,
                1u, LIB_NULL, LIB_NULL, &data[i]) != LIB_STATUS_OK ||
            x86_core_base_machine_register_immutable_rom_mapping(machines[i], 0x2000u,
                rom, sizeof(rom)) != LIB_STATUS_OK ||
            (i == 0u && x86_core_base_machine_install_memory_aliases(machines[i],
                &alias, 1u, LIB_FALSE) != LIB_STATUS_OK) ||
            x86_core_base_machine_freeze_execution_providers(machines[i]) != LIB_STATUS_OK ||
            x86_core_base_machine_reset(machines[i]) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(machines[i], 0x2000u, &value, 1u) != LIB_STATUS_OK ||
            value != rom[0] ||
            /* A colliding RAM page must not inherit the ROM proof. Reloading
             * the ROM also leaves a nonzero slot for both invalidators below. */
            x86_core_base_machine_memory_read(machines[i], 0x12000u, &value, 1u) != LIB_STATUS_OK ||
            value != 0u ||
            x86_core_base_machine_memory_read(machines[i], 0x2000u, &value, 1u) != LIB_STATUS_OK ||
            value != rom[0] ||
            x86_core_base_machine_memory_read_physical(machines[i]->executor_memory, 0x2000u,
                (lib_uptr)&value, 1u, 2u) != LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Select one byte inside a warm ROM page. Reading its neighbour must
     * not restore a whole-page proof while the alias is selected. */
    if (!failed) failed =
        x86_core_base_machine_memory_write(machines[0], 0x5000u, &data[0], 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_set_memory_alias_decode(machines[0], 0x2001u, 1u,
            LIB_TRUE, LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[0], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != rom[0] ||
        x86_core_base_machine_memory_write(machines[0], 0x2001u, &data[1], 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[0], 0x2001u, &value, 1u) != LIB_STATUS_OK || value != data[0] ||
        x86_core_base_machine_set_memory_alias_decode(machines[0], 0x2001u, 1u,
            LIB_FALSE, LIB_FALSE) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[0], 0x2001u, &value, 1u) != LIB_STATUS_OK || value != rom[1] ||
        x86_core_base_machine_reindex_memory_device_range(machines[1], &data[1], 0x2000u, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[1], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != data[1] ||
        x86_core_base_machine_memory_read(machines[0], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != rom[0] ||
        x86_core_base_machine_set_memory_device_range(machines[0], &data[0], 0x2000u, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[0], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != data[0] ||
        x86_core_base_machine_memory_read(machines[1], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != data[1] ||
        x86_core_base_machine_set_memory_device_range(machines[1], &data[1], 0u, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[1], 0x2000u, &value, 1u) != LIB_STATUS_OK || value != rom[0] ||
        x86_core_base_machine_memory_read(machines[1], 0x4000u, &value, 1u) != LIB_STATUS_OK || value != 0u ||
        x86_core_base_machine_reindex_memory_device_range(machines[1], &data[1], 0x4000u, 1u) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machines[1], 0x4000u, &value, 1u) != LIB_STATUS_OK || value != data[1];
    for (lib_size i = 0u; i < 2u; ++i) x86_core_base_machine_destroy(machines[i]);
    return failed;
}

lib_i32 main(void)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    x86_core_base_machine_memory_device_route provider = {
        0x000f0000u, 1u,
        { x86_core_soft_test_machine_overlay_read, x86_core_soft_test_machine_overlay_write, x86_core_soft_test_machine_overlay_query },
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL
    };
    const lib_u8 rom = 0x5au;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_memory_route route;
    lib_u8 overlay = 0u;
    lib_u8 observed = 0u;
    lib_u8 write = 0xa5u;
    lib_i32 failed = x86_core_soft_test_machine_registration_provider_cache_contract() ||
        x86_core_soft_test_machine_parity_delivery_contract() ||
        x86_core_soft_test_machine_registration_failure_observer_contract(1u) ||
        x86_core_soft_test_machine_registration_failure_observer_contract(4096u) || x86_core_soft_test_machine_instruction_read_contract() ||
        x86_core_soft_test_machine_cpu_overlay_contract() || x86_core_soft_test_machine_movable_range_contract() || x86_core_soft_test_machine_ambiguous_range_contract() ||
        x86_core_soft_test_machine_route_geometry_instances() || x86_core_soft_test_machine_enclosed_decode_window();

    failed |= x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK || machine == LIB_NULL;
    if (!failed) failed |= x86_core_base_machine_install_memory_device_routes(machine,
        &provider, 1u, LIB_NULL, LIB_NULL, &overlay) != LIB_STATUS_OK ||
        x86_core_base_machine_register_immutable_rom_mapping(machine, 0x000f0000u, &rom,
            sizeof(rom)) != LIB_STATUS_OK ||
        x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_reset(machine) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x000f0000u, &observed,
            sizeof(observed)) != LIB_STATUS_OK || observed != rom;
    overlay = 0x3cu;
    if (!failed) failed |= x86_core_base_machine_memory_query(machine, 0x000f0000u, 1u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &route) != LIB_STATUS_OK ||
        route != X86_CORE_BASE_MACHINE_MEMORY_ROUTE_PROVIDER ||
        x86_core_base_machine_memory_read(machine, 0x000f0000u, &observed,
            sizeof(observed)) != LIB_STATUS_OK || observed != overlay ||
        x86_core_base_machine_memory_write(machine, 0x000f0000u, &write,
            sizeof(write)) != LIB_STATUS_OK || overlay != write;
    /* Wide RAM remains direct; a one-byte provider inside the same width
     * must still receive its own byte instead of disappearing into RAM. */
    for (lib_u32 index = 0u; !failed && index < 2u; ++index) {
        const lib_u32 address = index == 0u ? 0x200u : 0xeffffu;
        const lib_u8 pair[] = {0x11u, 0x22u};
        lib_u8 actual[2] = {0};

        failed |= x86_core_base_machine_memory_write(machine, address, pair,
                sizeof(pair)) != LIB_STATUS_OK ||
            x86_core_base_machine_memory_read(machine, address, actual,
                sizeof(actual)) != LIB_STATUS_OK ||
            lib_memory_compare(pair, actual, sizeof(pair)) != 0;
        if (index != 0u) failed |= overlay != pair[1];
    }
    for (lib_u32 index = 0u; !failed && index < 4u; ++index) {
        const lib_u32 addresses[] = {0x200u, 0xefff0u, 0xf0000u, 0x200000u};
        lib_u32 decoded = 0u;
        lib_bool fill = LIB_FALSE;

        failed |= x86_core_base_machine_memory_query_cpu_cache(machine->executor_memory,
            addresses[index], LIB_FALSE, LIB_TRUE, &decoded, &fill) != LIB_STATUS_OK ||
            decoded != addresses[index] || fill != (index < 2u);
    }
    overlay = 0u;
    provider.physical_start = 0x000f1000u;
    if (!failed) failed |= x86_core_base_machine_memory_read(machine, 0x000f0000u, &observed,
        sizeof(observed)) != LIB_STATUS_OK || observed != rom ||
        x86_core_base_machine_install_memory_device_routes(machine, &provider, 1u,
            LIB_NULL, LIB_NULL, &overlay) != LIB_STATUS_INVALID_STATE;
    if (!failed) failed |= x86_core_soft_test_machine_dma_memory_contract(machine, &overlay);
    overlay = 0x3cu;
    if (!failed) failed |= x86_core_base_machine_remove_memory_device_routes(LIB_NULL, &overlay) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_remove_memory_device_routes(machine, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_remove_memory_device_routes(machine, &overlay) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_read(machine, 0x000f0000u, &observed, 1u) != LIB_STATUS_OK || observed != rom;
    lib_u32 clear_mask = 0u;
    if (!failed) failed |= x86_core_base_machine_signal_address_clear_mask(LIB_NULL, 0u) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_observe_address_clear_mask(machine, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        x86_core_base_machine_signal_address_clear_mask(machine, 0x00100000u) != LIB_STATUS_OK ||
        x86_core_base_machine_observe_address_clear_mask(machine, &clear_mask) != LIB_STATUS_OK || clear_mask != 0x00100000u ||
        x86_core_base_machine_signal_address_clear_mask(machine, 0u) != LIB_STATUS_OK ||
        x86_core_base_machine_observe_address_clear_mask(machine, &clear_mask) != LIB_STATUS_OK || clear_mask != 0u;
    if (!failed) failed |= x86_core_soft_test_machine_masked_span_contract() ||
        x86_core_soft_test_machine_partial_claim_contract(LIB_FALSE) || x86_core_soft_test_machine_partial_claim_contract(LIB_TRUE) ||
        x86_core_soft_test_machine_live_page_boundary_contract() || x86_core_soft_test_machine_live_prefetch_contract();
    if (!failed) lib_c_printf("CORE-MEMORY-DEVICE:OK\n");
    x86_core_base_machine_destroy(machine);
    return failed ? 1 : 0;
}
