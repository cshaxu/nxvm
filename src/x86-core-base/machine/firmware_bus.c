#include "lib/types/memory_interface.h"
#include "lib/types/atomic_interface.h"
#include "x86-core-base/machine/firmware_bus_interface.h"

struct x86_core_base_machine_firmware_context {
    x86_core_base_machine_firmware_bus bus;
    lib_atomic_i32 phase;
    lib_status operation_status;
};

struct x86_core_base_machine_firmware_binding {
    const x86_core_base_machine_firmware_provider *provider;
    void *owner;
    x86_core_base_machine_firmware_context callback;
};

/* The owner publishes callback admission for concurrent stop requests.
 * Configuration and destruction remain serialized with the run owner. */
static x86_core_base_machine_firmware_phase x86_core_base_machine_callback_phase(const x86_core_base_machine_firmware_context *context)
{
    return (x86_core_base_machine_firmware_phase)lib_atomic_i32_load_explicit(&context->phase,
        LIB_MEMORY_ORDER_ACQUIRE);
}

x86_core_base_machine_firmware_phase x86_core_base_machine_firmware_state(const x86_core_base_machine_firmware_binding *firmware)
{
    return firmware == LIB_NULL ? X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND : x86_core_base_machine_callback_phase(&firmware->callback);
}

static lib_status x86_core_base_machine_firmware_invoke(x86_core_base_machine_firmware_binding *firmware,
    x86_core_base_machine_firmware_phase phase,
    lib_status (*callback)(void *, x86_core_base_machine_firmware_context *))
{
    if (x86_core_base_machine_callback_phase(&firmware->callback) != X86_CORE_BASE_MACHINE_FIRMWARE_IDLE) return LIB_STATUS_INVALID_STATE;
    lib_atomic_i32_store_explicit(&firmware->callback.phase, phase, LIB_MEMORY_ORDER_RELEASE);
    firmware->callback.operation_status = LIB_STATUS_OK;
    lib_status status = callback(firmware->owner, &firmware->callback);
    lib_atomic_i32_store_explicit(&firmware->callback.phase, X86_CORE_BASE_MACHINE_FIRMWARE_IDLE,
        LIB_MEMORY_ORDER_RELEASE);
    return status == LIB_STATUS_OK ? firmware->callback.operation_status : status;
}

lib_status x86_core_base_machine_firmware_bind(x86_core_base_machine_firmware_binding **slot,
    const x86_core_base_machine_firmware_bus *bus, const x86_core_base_machine_firmware_provider *provider,
    void *owner, lib_status (*complete)(void *), void *completion_owner)
{
    if (slot == LIB_NULL || x86_core_base_machine_firmware_state(*slot) != X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND ||
        bus == LIB_NULL || bus->memory == LIB_NULL || bus->machine == LIB_NULL ||
        bus->read == LIB_NULL || bus->write == LIB_NULL || provider == LIB_NULL ||
        provider->configure == LIB_NULL || provider->reset == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (*slot == LIB_NULL) {
        *slot = lib_allocate_zero(1u, sizeof(**slot));
        if (*slot == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    }
    x86_core_base_machine_firmware_binding *firmware = *slot;
    const lib_size boundary = x86_core_base_machine_memory_map_rom_count(bus->memory);
    firmware->callback.bus = *bus;
    firmware->provider = provider;
    firmware->owner = owner;
    lib_atomic_i32_initialize(&firmware->callback.phase, X86_CORE_BASE_MACHINE_FIRMWARE_IDLE);
    lib_status status = x86_core_base_machine_firmware_invoke(firmware, X86_CORE_BASE_MACHINE_FIRMWARE_CONFIGURE,
        provider->configure);
    if (status == LIB_STATUS_OK && complete != LIB_NULL)
        status = complete(completion_owner);
    if (status != LIB_STATUS_OK) {
        x86_core_base_machine_memory_map_rollback_rom(bus->memory, boundary);
        lib_memory_set(firmware, 0, sizeof(*firmware));
        lib_atomic_i32_initialize(&firmware->callback.phase, X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND);
    }
    return status;
}

lib_status x86_core_base_machine_firmware_reset(x86_core_base_machine_firmware_binding *firmware)
{
    if (x86_core_base_machine_firmware_state(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND) return LIB_STATUS_OK;
    return x86_core_base_machine_firmware_invoke(firmware, X86_CORE_BASE_MACHINE_FIRMWARE_RESET, firmware->provider->reset);
}

lib_status x86_core_base_machine_firmware_after_run(x86_core_base_machine_firmware_binding *firmware)
{
    if (x86_core_base_machine_firmware_state(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND ||
        firmware->provider->after_run == LIB_NULL) return LIB_STATUS_OK;
    return x86_core_base_machine_firmware_invoke(firmware, X86_CORE_BASE_MACHINE_FIRMWARE_AFTER_RUN, firmware->provider->after_run);
}

void x86_core_base_machine_firmware_destroy(x86_core_base_machine_firmware_binding *firmware)
{
    lib_release(firmware);
}

static lib_status x86_core_base_machine_firmware_operation_result(
    x86_core_base_machine_firmware_context *firmware, lib_status status)
{
    if (firmware != LIB_NULL && x86_core_base_machine_callback_phase(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_RESET &&
        status != LIB_STATUS_OK &&
        firmware->operation_status == LIB_STATUS_OK) {
        firmware->operation_status = status;
    }
    return status;
}

static lib_i32 x86_core_base_machine_firmware_context_is_active(
    const x86_core_base_machine_firmware_context *firmware, lib_i32 configuring)
{
    if (firmware == LIB_NULL) return LIB_FALSE;
    if (configuring) return x86_core_base_machine_callback_phase(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_CONFIGURE;
    return x86_core_base_machine_callback_phase(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_RESET ||
        x86_core_base_machine_callback_phase(firmware) == X86_CORE_BASE_MACHINE_FIRMWARE_AFTER_RUN;
}

lib_status x86_core_base_machine_firmware_register_immutable_rom(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical_start,
    const lib_u8 *image, lib_size bytes)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 1)) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        x86_core_base_machine_memory_map_install_rom(firmware->bus.memory, physical_start, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, image, 0u));
}

lib_status x86_core_base_machine_firmware_register_immutable_rom_alias(
    x86_core_base_machine_firmware_context *firmware, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 1)) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        x86_core_base_machine_memory_map_install_rom(firmware->bus.memory, physical_start, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL, source_start));
}

lib_status x86_core_base_machine_firmware_memory_read(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical,
    void *out_data, lib_size size)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 0) ||
        out_data == LIB_NULL || size == 0u) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        x86_core_base_machine_memory_read_physical(firmware->bus.memory,
            physical, (lib_uptr)out_data, size, LIB_TRUE));
}

lib_status x86_core_base_machine_firmware_memory_write(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical,
    const void *data, lib_size size)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 0) ||
        data == LIB_NULL || size == 0u) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        x86_core_base_machine_memory_write_physical(firmware->bus.memory,
            physical, (lib_uptr)data, size, LIB_TRUE));
}

lib_status x86_core_base_machine_firmware_port_read(
    x86_core_base_machine_firmware_context *firmware, lib_u16 port, lib_u32 *out_value)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 0) ||
        out_value == LIB_NULL) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        firmware->bus.read(firmware->bus.machine, port, out_value));
}

lib_status x86_core_base_machine_firmware_port_write(
    x86_core_base_machine_firmware_context *firmware, lib_u16 port, lib_u32 value)
{
    if (!x86_core_base_machine_firmware_context_is_active(firmware, 0)) {
        return x86_core_base_machine_firmware_operation_result(firmware,
            LIB_STATUS_INVALID_STATE);
    }
    return x86_core_base_machine_firmware_operation_result(firmware,
        firmware->bus.write(firmware->bus.machine, port, value));
}
