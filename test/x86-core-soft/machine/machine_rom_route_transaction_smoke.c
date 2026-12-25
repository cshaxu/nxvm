#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-core-soft/machine/machine.h"

typedef struct x86_core_soft_test_machine_rom_probe {
    lib_u32 mode;
    lib_u32 finalized;
    x86_core_base_machine_context *machine;
} x86_core_soft_test_machine_rom_probe;

static lib_status x86_core_soft_test_machine_complete_rom_window(void *owner)
{
    x86_core_soft_test_machine_rom_probe *probe = owner;
    return x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        probe->machine, 0x000ffff0u, 0xfffffff0u, 16u);
}

static void x86_core_soft_test_machine_finalize_rom_probe(void *owner)
{
    ++((x86_core_soft_test_machine_rom_probe *)owner)->finalized;
}

static lib_status x86_core_soft_test_machine_filler_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_soft_test_machine_filler_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    (void)owner;
    (void)physical;
    (void)source;
    (void)bytes;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_soft_test_machine_filler_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)physical;
    (void)bytes;
    (void)access;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_soft_test_machine_configure_rom(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    static const lib_u8 reset_image[16] = { 0xeau };
    static const lib_u8 ordinary_image[2] = { 0x5au, 0xa5u };
    const x86_core_soft_test_machine_rom_probe *probe = (const x86_core_soft_test_machine_rom_probe *)owner;
    lib_status status;

    if (probe->mode == 0u || probe->mode == 3u || probe->mode == 4u)
        return x86_core_base_machine_firmware_register_immutable_rom(firmware,
            0x000ffff0u, reset_image, sizeof(reset_image));
    status = x86_core_base_machine_firmware_register_immutable_rom(firmware,
        0x000e0000u, ordinary_image, sizeof(ordinary_image));
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_firmware_register_immutable_rom_alias(firmware,
        probe->mode == 1u ? 0x000b0000u : 0x000e0000u,
        0x000c0000u, sizeof(ordinary_image));
}

static lib_status x86_core_soft_test_machine_reset_rom(void *owner,
    x86_core_base_machine_firmware_context *firmware)
{
    (void)owner;
    (void)firmware;
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_firmware_provider x86_core_soft_test_machine_rom_provider = {
    x86_core_soft_test_machine_configure_rom, x86_core_soft_test_machine_reset_rom, LIB_NULL
};

static lib_i32 x86_core_soft_test_machine_run_case(lib_u32 mode)
{
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const lib_u8 prior_image = 0x96u;
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_soft_test_machine_rom_probe probe = {.mode = mode};
    const x86_core_base_machine_attachment attachment = {
        .firmware = x86_core_soft_test_machine_complete_rom_window,
        .finalize_devices = x86_core_soft_test_machine_finalize_rom_probe,
        .context = &probe
    };
    lib_size mapping_count;
    lib_u8 observed = 0u;
    lib_i32 filler = 0;
    lib_i32 failed = 0;
    lib_status expected = mode == 1u ? LIB_STATUS_INVALID_ARGUMENT :
        LIB_STATUS_NO_MEMORY;

    if (x86_core_base_machine_neutral_create(&config, &machine) != LIB_STATUS_OK) return 1;
    probe.machine = machine;
    failed |= x86_core_base_machine_bind_attachment(machine, &attachment) != LIB_STATUS_OK;
    failed |= x86_core_base_machine_register_immutable_rom_mapping(machine,
        0x000d0000u, &prior_image, 1u) != LIB_STATUS_OK;
    if (mode != 1u) {
        const lib_size target = X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT -
            (mode == 3u ? 0u : 1u);
        const lib_size remaining = target - 1u;
        x86_core_base_machine_memory_device_route routes[X86_CORE_BASE_MACHINE_MEMORY_DEVICE_PROVIDER_LIMIT];

        for (lib_size index = 0u; index < remaining; ++index)
            routes[index] = (x86_core_base_machine_memory_device_route){
                0x1000u + (lib_u32)(index * 16u), 1u,
                {x86_core_soft_test_machine_filler_read, x86_core_soft_test_machine_filler_write, x86_core_soft_test_machine_filler_query},
                X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL};
        failed |= x86_core_base_machine_install_memory_device_routes(machine, routes,
            remaining, LIB_NULL, LIB_NULL, &filler) != LIB_STATUS_OK;
    }
    mapping_count = x86_core_base_machine_memory_map_rom_count(machine->executor_memory);
    failed |= x86_core_base_machine_bind_firmware_provider(machine, &x86_core_soft_test_machine_rom_provider,
        &probe) != expected ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != mapping_count ||
        x86_core_base_machine_firmware_state(machine->firmware_binding) != X86_CORE_BASE_MACHINE_FIRMWARE_UNBOUND;
    failed |= x86_core_base_machine_memory_read_physical(machine->executor_memory,
        0x000d0000u, (lib_uptr)&observed, 1u, LIB_TRUE) != LIB_STATUS_OK ||
        observed != prior_image;

    x86_core_base_machine_memory_unregister_owner(machine->executor_memory, &filler);
    probe.mode = 4u;
    failed |= x86_core_base_machine_bind_firmware_provider(machine, &x86_core_soft_test_machine_rom_provider,
        &probe) != LIB_STATUS_OK ||
        x86_core_base_machine_memory_map_rom_count(machine->executor_memory) != mapping_count + 2u;
    observed = 0u;
    failed |= x86_core_base_machine_memory_read_reset_physical(machine->executor_memory,
        0xfffffff0u, (lib_uptr)&observed, 1u, LIB_FALSE) != LIB_STATUS_OK ||
        observed != 0xeau;
    x86_core_base_machine_destroy(machine);
    return failed || probe.finalized != 1u;
}

lib_i32 main(void)
{
    lib_i32 failed = 0;

    for (lib_u32 mode = 0u; mode < 4u; ++mode) failed |= x86_core_soft_test_machine_run_case(mode);
    if (!failed) lib_c_printf("%s\n", "ROM-ROUTE-TRANSACTION:OK");
    return failed ? 1 : 0;
}
