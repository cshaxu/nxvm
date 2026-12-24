#include "x86-core-base/machine/port_map_words_interface.h"
#include "x86-core-base/machine/runtime_interface.h"

lib_status x86_core_base_machine_install_port_routes(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    if (!x86_core_base_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_base_machine_port_map_install(machine->executor_port, routes, count);
}

lib_status x86_core_base_machine_bind_port_words(x86_core_base_machine_context *machine, lib_u16 port,
    void *owner, x86_core_base_machine_read_words read)
{
    if (!x86_core_base_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_base_machine_port_map_bind_words(machine->executor_port, port, owner, read);
}

lib_status x86_core_base_machine_remove_port_routes(x86_core_base_machine_context *machine,
    const void *owner)
{
    if (machine == LIB_NULL || owner == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->lifecycle == X86_CORE_BASE_MACHINE_RUNNING) return LIB_STATUS_INVALID_STATE;
    x86_core_base_machine_port_map_remove(machine->executor_port, owner);
    return LIB_STATUS_OK;
}

lib_status x86_core_base_machine_install_port_provider(
    x86_core_base_machine_context *machine,
    lib_u16 first,
    lib_u16 last,
    const x86_core_base_machine_port_provider *provider,
    void *owner)
{
    if (!x86_core_base_machine_configuration_is_open(machine)) return LIB_STATUS_INVALID_STATE;
    return x86_core_base_machine_port_map_register_range(machine->executor_port, first, last, provider, owner);
}

lib_status x86_core_base_machine_port_read_byte(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 *value)
{
    lib_status status = x86_core_base_machine_port_map_read(machine->executor_port, port, 1u,
        machine->elapsed_ticks, &machine->port_value);

    if (status == LIB_STATUS_OK) *value = machine->port_value;
    return status;
}

lib_status x86_core_base_machine_port_write_byte(x86_core_base_machine_context *machine,
    lib_u16 port, lib_u32 value)
{
    lib_u32 prior = machine->port_value;
    lib_status status;

    machine->port_value = value;
    status = x86_core_base_machine_port_map_write(machine->executor_port, port, 1u, value);
    if (status != LIB_STATUS_OK) machine->port_value = prior;
    return status;
}

lib_status x86_core_base_machine_bus_read(
    x86_core_base_machine_context *machine,
    lib_u16 port,
    lib_u32 *out_value)
{
    if (machine == LIB_NULL || out_value == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_base_machine_is_stopped_or_paused(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (!x86_core_base_machine_port_map_has_read(machine->executor_port, port)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    lib_status status = x86_core_base_machine_port_read_byte(machine, port, out_value);
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_PORT_READ, port,
        status == LIB_STATUS_OK ? *out_value : 0u, (lib_u32)status);
    return status;
}

lib_status x86_core_base_machine_bus_write(
    x86_core_base_machine_context *machine,
    lib_u16 port,
    lib_u32 value)
{
    if (machine == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (!x86_core_base_machine_is_stopped_or_paused(machine)) {
        return LIB_STATUS_INVALID_STATE;
    }

    if (!x86_core_base_machine_port_map_has_write(machine->executor_port, port)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    lib_status status = x86_core_base_machine_port_write_byte(machine, port, value);
    x86_core_base_machine_trace_record(machine, X86_CORE_BASE_MACHINE_TRACE_PORT_WRITE, port,
        value, (lib_u32)status);
    return status;
}
