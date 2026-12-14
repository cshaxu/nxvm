#include "lib/types/types_interface.h"

#include "x86-core-soft/machine/machine.h"

lib_status x86_core_machine_bind_firmware_provider(x86_core_machine *machine,
    const x86_core_machine_firmware_provider *provider, void *provider_context)
{
    lib_status status;
    lib_size boundary;

    if (!x86_core_machine_configuration_is_open(machine) ||
        machine->firmware_provider != LIB_NULL || provider == LIB_NULL ||
        provider->configure == LIB_NULL || provider->reset == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    boundary = machine->immutable_rom_mapping_count;
    machine->firmware_provider = provider;
    machine->firmware_provider_context = provider_context;
    status = x86_core_machine_firmware_invoke(machine, 1, 0, provider->configure);
    if (status == LIB_STATUS_OK && machine->attachment.firmware != LIB_NULL) {
        status = machine->attachment.firmware(machine->attachment.context);
    }
    if (status != LIB_STATUS_OK) {
        x86_core_machine_rollback_immutable_rom_mappings(machine, boundary);
        machine->firmware_provider = LIB_NULL;
        machine->firmware_provider_context = LIB_NULL;
        lib_memory_set(&machine->firmware_context, 0, sizeof(machine->firmware_context));
    }
    return status;
}

lib_status x86_core_machine_firmware_invoke(x86_core_machine *machine,
    lib_i32 configuring, lib_i32 track_operation_failures,
    lib_status (*callback)(void *,
    x86_core_machine_firmware_context *))
{
    lib_status status;

    if (machine == LIB_NULL || callback == LIB_NULL ||
        machine->firmware_operation_active) return LIB_STATUS_INVALID_STATE;
    machine->firmware_operation_active = 1;
    machine->firmware_context.machine = machine;
    machine->firmware_context.operation_status = LIB_STATUS_OK;
    machine->firmware_context.track_operation_failures = track_operation_failures;
    machine->firmware_context.configuring = configuring;
    machine->firmware_context.active = 1;
    status = callback(machine->firmware_provider_context,
        &machine->firmware_context);
    if (status == LIB_STATUS_OK &&
        machine->firmware_context.operation_status != LIB_STATUS_OK) {
        status = machine->firmware_context.operation_status;
    }
    machine->firmware_context.active = 0;
    machine->firmware_context.track_operation_failures = 0;
    machine->firmware_context.configuring = 0;
    machine->firmware_operation_active = 0;
    return status;
}
static lib_status x86_core_machine_firmware_operation_result(
    x86_core_machine_firmware_context *firmware, lib_status status)
{
    if (firmware != LIB_NULL && firmware->active &&
        firmware->track_operation_failures &&
        status != LIB_STATUS_OK &&
        firmware->operation_status == LIB_STATUS_OK) {
        firmware->operation_status = status;
    }
    return status;
}

static lib_i32 x86_core_machine_firmware_context_is_active(
    const x86_core_machine_firmware_context *firmware, lib_i32 configuring)
{
    return firmware != LIB_NULL && firmware->active &&
        firmware->machine != LIB_NULL &&
        firmware->configuring == configuring &&
        firmware->machine->firmware_operation_active;
}

lib_status x86_core_machine_firmware_register_immutable_rom(
    x86_core_machine_firmware_context *firmware, lib_u32 physical_start,
    const lib_u8 *image, lib_size bytes)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 1)) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_machine_firmware_operation_result(firmware,
        x86_core_machine_register_immutable_rom_mapping_from_firmware(firmware->machine,
            physical_start, image, bytes));
}

lib_status x86_core_machine_firmware_register_immutable_rom_alias(
    x86_core_machine_firmware_context *firmware, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 1)) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_machine_firmware_operation_result(firmware,
        x86_core_machine_register_immutable_rom_mapping_alias_from_firmware(
            firmware->machine, source_start, physical_start, bytes));
}

lib_status x86_core_machine_firmware_memory_read(
    x86_core_machine_firmware_context *firmware, lib_u32 physical,
    void *out_data, lib_size size)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 0) ||
        out_data == LIB_NULL || size == 0u) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_machine_firmware_operation_result(firmware,
        x86_core_machine_memory_read_physical(&firmware->machine->executor_memory,
            physical, (lib_uptr)out_data, size, LIB_TRUE));
}

lib_status x86_core_machine_firmware_memory_write(
    x86_core_machine_firmware_context *firmware, lib_u32 physical,
    const void *data, lib_size size)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 0) ||
        data == LIB_NULL || size == 0u) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_machine_firmware_operation_result(firmware,
        x86_core_machine_memory_write_physical(&firmware->machine->executor_memory,
            physical, (lib_uptr)data, size, LIB_TRUE));
}

lib_status x86_core_machine_firmware_port_read(
    x86_core_machine_firmware_context *firmware, lib_u16 port, lib_u32 *out_value)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 0) ||
        out_value == LIB_NULL) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    {
        lib_status status = x86_core_machine_port_execute_read_width(
            &firmware->machine->executor_port, port, 1u, firmware->machine->elapsed_ticks);

        if (status != LIB_STATUS_OK) {
            return x86_core_machine_firmware_operation_result(firmware, status);
        }
    }
    *out_value = firmware->machine->executor_port.data.ioDWord;
    return LIB_STATUS_OK;
}

lib_status x86_core_machine_firmware_port_write(
    x86_core_machine_firmware_context *firmware, lib_u16 port, lib_u32 value)
{
    if (!x86_core_machine_firmware_context_is_active(firmware, 0)) {
        return x86_core_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    {
        lib_u32 prior_value = firmware->machine->executor_port.data.ioDWord;
        lib_status status;

        firmware->machine->executor_port.data.ioDWord = value;
        status = x86_core_machine_port_execute_write_width(&firmware->machine->executor_port,
            port, 1u);
        if (status != LIB_STATUS_OK) {
            firmware->machine->executor_port.data.ioDWord = prior_value;
        }
        return x86_core_machine_firmware_operation_result(firmware, status);
    }
}
