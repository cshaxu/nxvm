#ifndef X86_CORE_BASE_MACHINE_FIRMWARE_INTERFACE_H
#define X86_CORE_BASE_MACHINE_FIRMWARE_INTERFACE_H
#include "lib/types/scalar_interface.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef struct x86_core_base_machine_context x86_core_base_machine_context;
typedef struct x86_core_base_machine_firmware_context x86_core_base_machine_firmware_context;

/* Firmware receives this context only while core synchronously invokes one of
 * its callbacks. It never exposes machine storage or an execution handle. */
typedef struct x86_core_base_machine_firmware_provider {
    lib_status (*configure)(void *provider_context,
        x86_core_base_machine_firmware_context *firmware);
    lib_status (*reset)(void *provider_context,
        x86_core_base_machine_firmware_context *firmware);
    lib_status (*after_run)(void *provider_context,
        x86_core_base_machine_firmware_context *firmware);
} x86_core_base_machine_firmware_provider;

lib_status x86_core_base_machine_bind_firmware_provider(x86_core_base_machine_context *machine,
    const x86_core_base_machine_firmware_provider *provider, void *provider_context);

/* Configuration-only capability. The provider supplies copied ROM bytes;
 * core validates and owns the resulting immutable mapping. */
lib_status x86_core_base_machine_firmware_register_immutable_rom(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical_start,
    const lib_u8 *image, lib_size bytes);

/* Configuration-only alias of a prior immutable ROM mapping. `source_start`
 * and `bytes` select a backing subrange. Core validates that subrange and
 * retains the backing-image lifetime. Earlier providers retain route priority
 * where an alias target overlaps them. */
lib_status x86_core_base_machine_firmware_register_immutable_rom_alias(
    x86_core_base_machine_firmware_context *firmware, lib_u32 source_start,
    lib_u32 physical_start, lib_size bytes);

/* Runtime whitelist. Every memory and port access remains core-checked and
 * is valid only while its originating callback is active. */
lib_status x86_core_base_machine_firmware_memory_read(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical,
    void *out_data, lib_size byte_count);
lib_status x86_core_base_machine_firmware_memory_write(
    x86_core_base_machine_firmware_context *firmware, lib_u32 physical,
    const void *data, lib_size size);
lib_status x86_core_base_machine_firmware_port_read(
    x86_core_base_machine_firmware_context *firmware, lib_u16 port,
    lib_u32 *out_value);
lib_status x86_core_base_machine_firmware_port_write(
    x86_core_base_machine_firmware_context *firmware, lib_u16 port, lib_u32 value);

#ifdef __cplusplus
}
#endif

#endif
