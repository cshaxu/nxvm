#ifndef X86_CORE_BASE_MACHINE_FIRMWARE_BUS_INTERFACE_H
#define X86_CORE_BASE_MACHINE_FIRMWARE_BUS_INTERFACE_H

#include "x86-core-base/machine/firmware_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"

/* The selected Machine owns port latch semantics and the map lifetime.
 * Firmware can only perform byte I/O through these synchronous operations. */
typedef struct x86_core_base_machine_firmware_bus {
    x86_core_base_machine_context *machine;
    x86_core_base_machine_memory_map *memory;
    lib_status (*read)(x86_core_base_machine_context *, lib_u16, lib_u32 *);
    lib_status (*write)(x86_core_base_machine_context *, lib_u16, lib_u32);
} x86_core_base_machine_firmware_bus;

typedef enum x86_core_base_machine_firmware_phase {
    X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND,
    X86_CORE_BASE_MACHINE_FIRMWARE_IDLE,
    X86_CORE_BASE_MACHINE_FIRMWARE_CONFIGURE,
    X86_CORE_BASE_MACHINE_FIRMWARE_RESET,
    X86_CORE_BASE_MACHINE_FIRMWARE_AFTER_RUN
} x86_core_base_machine_firmware_phase;

/* The owning binding is never passed to firmware callbacks. */
typedef struct x86_core_base_machine_firmware_binding x86_core_base_machine_firmware_binding;

/* One owner thread. Keep the slot live across failed binds so expired
 * callbacks remain rejectable until destruction. Release it before the map.
 * Provider and owner are borrowed only while bound. */
lib_status x86_core_base_machine_firmware_bind(x86_core_base_machine_firmware_binding **slot,
    const x86_core_base_machine_firmware_bus *bus, const x86_core_base_machine_firmware_provider *provider,
    void *owner, lib_status (*complete)(void *), void *completion_owner);
x86_core_base_machine_firmware_phase x86_core_base_machine_firmware_state(const x86_core_base_machine_firmware_binding *firmware);
lib_status x86_core_base_machine_firmware_reset(x86_core_base_machine_firmware_binding *firmware);
lib_status x86_core_base_machine_firmware_after_run(x86_core_base_machine_firmware_binding *firmware);
void x86_core_base_machine_firmware_destroy(x86_core_base_machine_firmware_binding *firmware);

#endif
