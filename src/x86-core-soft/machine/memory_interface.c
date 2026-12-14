#include "lib/types/types_interface.h"

#include "x86-core-soft/machine/machine.h"

lib_status x86_core_machine_install_memory_aliases(x86_core_machine *machine,
    const x86_core_machine_memory_alias_config *aliases, lib_size count,
    lib_bool selected)
{
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_memory_map_install_aliases(machine->executor_memory,
        aliases, count, selected);
}

lib_status x86_core_machine_set_memory_alias_decode(x86_core_machine *machine,
    lib_u32 physical_start, lib_size bytes, lib_bool selected,
    lib_bool writable)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_memory_map_set_alias(machine->executor_memory,
        physical_start, bytes, selected, writable);
}

lib_status x86_core_machine_install_memory_device_routes(x86_core_machine *machine,
    const x86_core_machine_memory_device_route *routes, lib_size count,
    x86_core_machine_memory_write_observer observer,
    const x86_core_machine_memory_parity_config *parity, void *owner)
{
    if (!x86_core_machine_configuration_is_open(machine) &&
        (machine == LIB_NULL || machine->lifecycle != X86_CORE_MACHINE_INITIALIZED ||
        machine->execution_provider_frozen || !machine->firmware_operation_active ||
        !machine->firmware_context.active ||
        !machine->firmware_context.configuring ||
        machine->firmware_context.machine != machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_memory_map_install(machine->executor_memory, routes, count,
        observer, parity, owner);
}

lib_status x86_core_machine_set_memory_device_range(x86_core_machine *machine,
    const void *owner, lib_u32 physical_start, lib_size bytes)
{
    lib_u32 old_start;
    lib_size old_bytes;
    lib_status status;

    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_memory_map_move(machine->executor_memory, owner,
        physical_start, bytes, &old_start, &old_bytes);
    if (status != LIB_STATUS_OK || (old_bytes == bytes && old_start == physical_start))
        return status;
    if (old_bytes != 0u)
        x86_core_cpu_execution_invalidate_memory_view(machine->executor_cpu_execution,
            old_start, old_bytes);
    if (bytes != 0u)
        x86_core_cpu_execution_invalidate_memory_view(machine->executor_cpu_execution,
            physical_start, bytes);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_reindex_memory_device_range(x86_core_machine *machine,
    const void *owner, lib_u32 physical_start, lib_size bytes)
{
    lib_u32 old_start;
    lib_size old_bytes;

    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_memory_map_move(machine->executor_memory, owner,
        physical_start, bytes, &old_start, &old_bytes);
}

lib_status x86_core_machine_set_memory_instruction_read(x86_core_machine *machine,
    const void *owner, x86_core_machine_memory_device_instruction_read read)
{
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_memory_map_bind(machine->executor_memory, owner,
        read, LIB_NULL, LIB_NULL);
}

lib_status x86_core_machine_set_memory_cache_probe(x86_core_machine *machine,
    const void *owner, x86_core_machine_memory_device_cache_probe probe)
{
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_memory_map_bind(machine->executor_memory, owner,
        LIB_NULL, probe, LIB_NULL);
}

lib_status x86_core_machine_set_memory_prefetch_read(x86_core_machine *machine,
    const void *owner, x86_core_machine_memory_device_prefetch_read read)
{
    if (!x86_core_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_memory_map_bind(machine->executor_memory, owner,
        LIB_NULL, LIB_NULL, read);
}

lib_status x86_core_machine_remove_memory_device_routes(x86_core_machine *machine,
    const void *owner)
{
    if (machine == LIB_NULL || owner == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->lifecycle == X86_CORE_MACHINE_RUNNING) return LIB_STATUS_INVALID_STATE;
    x86_core_machine_memory_unregister_owner(machine->executor_memory, owner);

    return LIB_STATUS_OK;
}

lib_status x86_core_machine_memory_inspect(const x86_core_machine *machine,
    lib_u32 physical, void *out_data, lib_size size)
{
    if (machine == LIB_NULL || out_data == LIB_NULL || size == 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->lifecycle == X86_CORE_MACHINE_RUNNING ||
        machine->executor_memory == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    return x86_core_machine_memory_inspect_physical(
        machine->executor_memory, physical, (lib_uptr)out_data,
        size, LIB_FALSE);
}

lib_status x86_core_machine_memory_read(
    const x86_core_machine *machine,
    lib_u32 physical,
    void *out_data,
    lib_size size)
{
    if (machine == LIB_NULL || out_data == LIB_NULL || size == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (machine->executor_memory == LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    {
        lib_status status = x86_core_machine_memory_read_physical(
            machine->executor_memory, physical,
            (lib_uptr)out_data, size, LIB_TRUE);

        x86_core_machine_trace_record((x86_core_machine *)machine,
            X86_CORE_MACHINE_TRACE_MEMORY_READ, physical, (lib_u32)size,
            (lib_u32)status);
        return status;
    }
}

lib_status x86_core_machine_memory_write(
    x86_core_machine *machine,
    lib_u32 physical,
    const void *data,
    lib_size size)
{
    if (!x86_core_machine_mutable_operation_is_allowed(machine) ||
        data == LIB_NULL || size == 0u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (machine->executor_memory == LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    {
        lib_status status = x86_core_machine_memory_write_physical(
            machine->executor_memory, physical, (lib_uptr)data, size, LIB_TRUE);

        if (status == LIB_STATUS_OK) {
            x86_core_cpu_execution_invalidate_prefetch(
                machine->executor_cpu_execution);
        }
        x86_core_machine_trace_record(machine, X86_CORE_MACHINE_TRACE_MEMORY_WRITE,
            physical, (lib_u32)size, (lib_u32)status);
        return status;
    }
}

lib_status x86_core_machine_memory_query(
    const x86_core_machine *machine,
    lib_u32 physical,
    lib_size size,
    x86_core_machine_memory_access access,
    x86_core_machine_memory_route *out_route)
{
    if (machine == LIB_NULL || out_route == LIB_NULL || size == 0u ||
        (access != X86_CORE_MACHINE_MEMORY_ACCESS_READ &&
         access != X86_CORE_MACHINE_MEMORY_ACCESS_WRITE)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) {
        return LIB_STATUS_INVALID_STATE;
    }
    if (machine->executor_memory == LIB_NULL) {
        return LIB_STATUS_INVALID_STATE;
    }
    return x86_core_machine_memory_query_physical(machine->executor_memory, physical,
        size, access, out_route, LIB_TRUE);
}

lib_status x86_core_machine_set_address_clear_mask(
    x86_core_machine *machine,
    lib_u32 clear_mask)
{
    if (!x86_core_machine_mutable_operation_is_allowed(machine)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }

    if (machine->lifecycle != X86_CORE_MACHINE_STOPPED &&
        machine->lifecycle != X86_CORE_MACHINE_PAUSED) {
        return LIB_STATUS_INVALID_STATE;
    }

    return x86_core_machine_signal_address_clear_mask(machine, clear_mask);
}

lib_status x86_core_machine_signal_address_clear_mask(x86_core_machine *machine,
    lib_u32 clear_mask)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->executor_memory == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    x86_core_memory_map_set_mask(machine->executor_memory, clear_mask);
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_observe_address_clear_mask(const x86_core_machine *machine,
    lib_u32 *out_clear_mask)
{
    if (machine == LIB_NULL || out_clear_mask == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->executor_memory == LIB_NULL)
        return LIB_STATUS_INVALID_STATE;
    *out_clear_mask = x86_core_memory_map_mask(machine->executor_memory);
    return LIB_STATUS_OK;
}

void x86_core_machine_signal_memory_decode_change(x86_core_machine *machine,
    lib_u32 physical, lib_size bytes)
{
    if (machine == LIB_NULL) return;
    x86_core_memory_map_invalidate(machine->executor_memory);
    x86_core_cpu_execution_invalidate_memory_view(machine->executor_cpu_execution,
        physical, bytes);
}

lib_status x86_core_machine_dma_memory_cycle(x86_core_machine *machine,
    lib_u32 physical, lib_u8 bytes, lib_u8 channel,
    x86_core_machine_memory_access access, lib_u16 *value,
    x86_core_machine_dma_device_effect before_memory,
    x86_core_machine_dma_device_effect after_memory, void *device_owner)
{
    x86_core_machine_memory_route route;
    lib_status status;

    if (machine == LIB_NULL || value == LIB_NULL || (bytes != 1u && bytes != 2u) ||
        (access != X86_CORE_MACHINE_MEMORY_ACCESS_READ &&
         access != X86_CORE_MACHINE_MEMORY_ACCESS_WRITE))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = x86_core_machine_memory_query_physical(machine->executor_memory,
        physical, bytes, access, &route, LIB_FALSE);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_machine_transaction_begin(&machine->transaction,
        X86_CORE_MACHINE_TRANSACTION_OWNER_DMA,
        access == X86_CORE_MACHINE_MEMORY_ACCESS_WRITE ?
            X86_CORE_MACHINE_TRANSACTION_DMA_MEMORY_WRITE :
            X86_CORE_MACHINE_TRANSACTION_DMA_MEMORY_READ,
        physical, bytes, channel);
    if (status != LIB_STATUS_OK) return status;
    if (before_memory != LIB_NULL)
        before_memory(device_owner, channel, value);
    status = access == X86_CORE_MACHINE_MEMORY_ACCESS_WRITE ?
        x86_core_machine_memory_write_physical(machine->executor_memory,
            physical, (lib_uptr)value, bytes, LIB_FALSE) :
        x86_core_machine_memory_read_physical(machine->executor_memory,
            physical, (lib_uptr)value, bytes, LIB_FALSE);
    if (status != LIB_STATUS_OK) {
        x86_core_machine_transaction_cancel(&machine->transaction);
        return status;
    }
    if (after_memory != LIB_NULL)
        after_memory(device_owner, channel, value);
    x86_core_machine_transaction_commit(&machine->transaction);
    return LIB_STATUS_OK;
}
