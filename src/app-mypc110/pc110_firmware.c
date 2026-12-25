#include "lib/types/memory_interface.h"
#include "app-mypc110/pc110_firmware_interface.h"
#include "app-mypc110/pc110_config_interface.h"

#include "x86-core-base/machine/memory_interface.h"

#define APP_MYPC110_FLASH_PHYSICAL_START 0x000e0000u
#define APP_MYPC110_RESET_PHYSICAL_START 0xffff0000u
#define APP_MYPC110_SHADOW_BLOCK_BYTES (16u * 1024u)
#define APP_MYPC110_POST_SUSPEND_BRANCH 0x33ffau

/* L2 PC110 decode: external Flash banks 2/3 occupy E/F, not C/D.
 * Segment fields select internal shadow independently for reads and writes.
 * ROMSET selects the external E Flash view; it is not a shadow-write lock. */
static lib_status app_mypc110_firmware_decode(const app_mypc110_firmware *firmware,
    lib_u32 physical, x86_core_base_machine_memory_access access,
    lib_size *out_offset, lib_bool *out_internal, lib_bool *out_flash)
{
    lib_u8 field;
    lib_u8 romset;
    lib_status status;

    if (firmware == LIB_NULL || firmware->bios == LIB_NULL ||
        firmware->shadow == LIB_NULL || out_offset == LIB_NULL ||
        out_internal == LIB_NULL || out_flash == LIB_NULL ||
        (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
         access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (physical >= APP_MYPC110_RESET_PHYSICAL_START) {
        *out_offset = 3u * APP_MYPC110_FIRMWARE_BANK_BYTES +
            (physical - APP_MYPC110_RESET_PHYSICAL_START);
        *out_internal = LIB_FALSE;
        *out_flash = LIB_TRUE;
        return LIB_STATUS_OK;
    }
    if (physical >= APP_MYPC110_SMRAM_PHYSICAL_START &&
        physical - APP_MYPC110_SMRAM_PHYSICAL_START < APP_MYPC110_SMRAM_BYTES) {
        if ((firmware->memory_control & 8u) == 0u && !firmware->smram_active)
            return LIB_STATUS_UNSUPPORTED;
        *out_offset = APP_MYPC110_FIRMWARE_BYTES + physical - APP_MYPC110_SMRAM_PHYSICAL_START;
        *out_internal = LIB_TRUE;
        *out_flash = LIB_FALSE;
        return LIB_STATUS_OK;
    }
    if (physical < APP_MYPC110_VIDEO_PHYSICAL_START || physical >= 0x00100000u)
        return LIB_STATUS_UNSUPPORTED;
    if (firmware->configuration_chip == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    *out_offset = physical - APP_MYPC110_VIDEO_PHYSICAL_START;
    status = nxvm_hardware_chips_vl82c420_read_register(firmware->configuration_chip,
        NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, (lib_u8)(0x0fu + (*out_offset >> 16u)), &field);
    if (status != LIB_STATUS_OK) return status;
    field = (field >> (2u * ((physical >> 14u) & 3u))) & 3u;
    *out_internal = (field & (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ?
        1u : 2u)) != 0u;
    *out_flash = LIB_FALSE;
    if (*out_internal) return LIB_STATUS_OK;
    if (physical >= 0x000f0000u) *out_flash = LIB_TRUE;
    else if (physical >= 0x000e0000u) {
        status = nxvm_hardware_chips_vl82c420_read_register(firmware->configuration_chip,
            NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x0cu, &romset);
        if (status != LIB_STATUS_OK) return status;
        *out_flash = (romset & 0x30u) == 0u;
    } else if (physical >= 0x000d0000u) {
        /* Leave external D accesses to the font window or open-bus fallback. */
        return LIB_STATUS_UNSUPPORTED;
    }
    /* The BIOS RAM trampoline toggles planar bit 2 to copy lower Flash,
     * then restores it. Internal shadow and the high reset alias are separate. */
    if (*out_flash && (firmware->planar_control & 4u) != 0u)
        *out_offset ^= 2u * APP_MYPC110_FIRMWARE_BANK_BYTES;
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_firmware_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    lib_size offset;
    lib_bool internal;
    lib_bool flash;

    if (physical >= APP_MYPC110_SMRAM_PHYSICAL_START &&
        physical - APP_MYPC110_SMRAM_PHYSICAL_START < APP_MYPC110_SMRAM_BYTES) {
        if (bytes == 0u || bytes > APP_MYPC110_SMRAM_BYTES -
                (physical - APP_MYPC110_SMRAM_PHYSICAL_START)) return LIB_STATUS_UNSUPPORTED;
        return app_mypc110_firmware_decode(owner, physical, access, &offset, &internal, &flash);
    }
    if (physical < APP_MYPC110_VIDEO_PHYSICAL_START ||
        (physical >= 0x00100000u && physical < APP_MYPC110_RESET_PHYSICAL_START) ||
        bytes == 0u || bytes > (physical >= APP_MYPC110_RESET_PHYSICAL_START ?
            (lib_u64)LIB_UINT32_MAX + 1u - physical : 0x00100000ull - physical))
        return LIB_STATUS_UNSUPPORTED;
    while (bytes != 0u) {
        lib_uptr chunk = APP_MYPC110_SHADOW_BLOCK_BYTES -
            (physical & (APP_MYPC110_SHADOW_BLOCK_BYTES - 1u));
        lib_status status = app_mypc110_firmware_decode(owner, physical, access,
            &offset, &internal, &flash);

        if (status != LIB_STATUS_OK) return status;
        if (chunk > bytes) chunk = bytes;
        physical += (lib_u32)chunk;
        bytes -= chunk;
    }
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_firmware_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const app_mypc110_firmware *firmware = owner;
    lib_status status;

    (void)observe_only;
    if (destination == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    while (bytes != 0u) {
        lib_size offset;
        lib_bool internal;
        lib_bool flash;
        lib_uptr chunk = APP_MYPC110_SHADOW_BLOCK_BYTES -
            (physical & (APP_MYPC110_SHADOW_BLOCK_BYTES - 1u));

        status = app_mypc110_firmware_decode(firmware, physical,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &offset, &internal, &flash);
        if (status != LIB_STATUS_OK) return status;
        if (chunk > bytes) chunk = bytes;
        if (internal || flash)
            lib_memory_copy((void *)destination,
                (internal ? firmware->shadow : firmware->bios) + offset, chunk);
        else lib_memory_set((void *)destination, 0xffu, chunk);
        physical += (lib_u32)chunk;
        destination += chunk;
        bytes -= chunk;
    }
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_firmware_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    app_mypc110_firmware *firmware = owner;
    lib_status status;

    if (source == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    while (bytes != 0u) {
        lib_size offset;
        lib_bool internal;
        lib_bool flash;
        lib_uptr chunk = APP_MYPC110_SHADOW_BLOCK_BYTES -
            (physical & (APP_MYPC110_SHADOW_BLOCK_BYTES - 1u));

        status = app_mypc110_firmware_decode(firmware, physical,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &offset, &internal, &flash);
        if (status != LIB_STATUS_OK) return status;
        if (chunk > bytes) chunk = bytes;
        if (internal)
            lib_memory_copy(firmware->shadow + offset, (const void *)source, chunk);
        physical += (lib_u32)chunk;
        source += chunk;
        bytes -= chunk;
    }
    return LIB_STATUS_OK;
}

/* L1: CBL fields follow the observed per-16-KiB shadow layout. The board
 * admits only internal shadow, with chipset cache enable and read permission. */
static lib_bool app_mypc110_firmware_cache_probe(void *owner, lib_u32 physical,
    lib_size bytes)
{
    const app_mypc110_firmware *firmware = owner;
    lib_size offset;
    lib_bool internal, flash;
    lib_u8 misc, cacheable;
    lib_u32 shift;

    if (firmware == LIB_NULL || firmware->configuration_chip == LIB_NULL ||
        physical < APP_MYPC110_VIDEO_PHYSICAL_START || physical >= 0x00100000u ||
        bytes != 16u || (physical & 15u) != 0u ||
        app_mypc110_firmware_decode(firmware, physical,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &offset, &internal, &flash) != LIB_STATUS_OK || !internal)
        return LIB_FALSE;
    if (nxvm_hardware_chips_vl82c420_read_register(firmware->configuration_chip,
            NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x07u, &misc) != LIB_STATUS_OK || (misc & 0x08u) == 0u ||
        nxvm_hardware_chips_vl82c420_read_register(firmware->configuration_chip,
            NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, (lib_u8)(0x15u + ((physical - APP_MYPC110_VIDEO_PHYSICAL_START) >> 16u)),
            &cacheable) != LIB_STATUS_OK) return LIB_FALSE;
    shift = 2u * ((physical >> 14u) & 3u);
    return (cacheable & (2u << shift)) != 0u;
}

static const x86_core_base_machine_memory_device_callbacks app_mypc110_firmware_callbacks = {
    app_mypc110_firmware_read, app_mypc110_firmware_write, app_mypc110_firmware_query
};

static lib_status app_mypc110_firmware_configure(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    const app_mypc110_firmware *binding = opaque;

    if (binding == LIB_NULL || binding->bios == LIB_NULL || binding->shadow == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        APP_MYPC110_FLASH_PHYSICAL_START,
        binding->bios + 2u * APP_MYPC110_FIRMWARE_BANK_BYTES,
        2u * APP_MYPC110_FIRMWARE_BANK_BYTES);
}

static lib_status app_mypc110_firmware_reset(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    app_mypc110_firmware *binding = opaque;
    lib_status status;

    (void)firmware;
    if (binding == LIB_NULL || binding->bios == LIB_NULL || binding->shadow == LIB_NULL ||
        binding->configuration_chip == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    /* Full machine reset uses the same cold register image as construction.
     * Processor-only resume never enters this firmware-reset operation. */
    status = app_mypc110_config_initialize_cold_image(binding->configuration_chip);
    if (status != LIB_STATUS_OK) return status;
    lib_memory_set(binding->shadow, 0u, APP_MYPC110_FIRMWARE_BYTES + APP_MYPC110_SMRAM_BYTES);
    binding->memory_control = 0u;
    binding->smram_active = LIB_FALSE;
    binding->cpu_unlock_step = 0u;
    binding->planar_control = 0u;
    binding->cpu_power_mode = 0u;
    nxvm_hardware_chips_vl82c420_reset_protocol(binding->configuration_chip);
    return LIB_STATUS_OK;
}

static const x86_core_base_machine_firmware_provider app_mypc110_provider = {
    app_mypc110_firmware_configure, app_mypc110_firmware_reset, LIB_NULL
};

static lib_status app_mypc110_firmware_copy_bios(const lib_u8 *bios, lib_size bytes,
    lib_u8 **out_bios, void **allocation)
{
    lib_u8 *copy;

    if (bios == LIB_NULL || bytes != APP_MYPC110_FIRMWARE_BYTES || out_bios == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_bios = LIB_NULL;
    copy = x86_core_base_machine_memory_allocate_pages(bytes, allocation);
    if (copy == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_memory_copy(copy, bios, bytes);
    /* L1 boot compatibility for the selected PC110 BIOS: skip the observed
     * POST suspend branch while its power-on status is not modeled.  The
     * input ROM remains immutable; the chipset suspend path is unchanged. */
    if (bios[APP_MYPC110_POST_SUSPEND_BRANCH - 2u] == 0xa8u &&
        bios[APP_MYPC110_POST_SUSPEND_BRANCH - 1u] == 0x08u &&
        bios[APP_MYPC110_POST_SUSPEND_BRANCH] == 0x74u &&
        bios[APP_MYPC110_POST_SUSPEND_BRANCH + 1u] == 0x24u) {
        copy[APP_MYPC110_POST_SUSPEND_BRANCH] = 0x90u;
        copy[APP_MYPC110_POST_SUSPEND_BRANCH + 1u] = 0x90u;
    }
    *out_bios = copy;
    return LIB_STATUS_OK;
}

lib_status app_mypc110_firmware_create(const lib_u8 *bios, lib_size bytes,
    app_mypc110_firmware *out_firmware)
{
    lib_status status;

    if (out_firmware == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_firmware = (app_mypc110_firmware) {0};
    status = app_mypc110_firmware_copy_bios(bios, bytes, &out_firmware->bios,
        &out_firmware->bios_allocation);
    if (status != LIB_STATUS_OK) return status;
    out_firmware->shadow = x86_core_base_machine_memory_allocate_pages(
        APP_MYPC110_FIRMWARE_BYTES + APP_MYPC110_SMRAM_BYTES, &out_firmware->shadow_allocation);
    if (out_firmware->shadow == LIB_NULL) {
        app_mypc110_firmware_destroy(out_firmware);
        return LIB_STATUS_NO_MEMORY;
    }
    return LIB_STATUS_OK;
}

void app_mypc110_firmware_destroy(app_mypc110_firmware *firmware)
{
    if (firmware == LIB_NULL) return;
    lib_release(firmware->bios_allocation);
    lib_release(firmware->shadow_allocation);
    *firmware = (app_mypc110_firmware) {0};
}

const x86_core_base_machine_firmware_provider *app_mypc110_firmware_provider(void)
{
    return &app_mypc110_provider;
}

/* Only SMRAM has identical private RAM for reads and writes throughout
 * a decode epoch. Keep split shadow and Flash writes on the chipset. */
static const lib_u8 *app_mypc110_firmware_span(void *owner, lib_u32 physical, lib_size bytes)
{
    const app_mypc110_firmware *firmware = owner;
    lib_size offset;
    lib_bool internal;
    lib_bool flash;
    if (bytes == 0u ||
        bytes > APP_MYPC110_SHADOW_BLOCK_BYTES - (physical % APP_MYPC110_SHADOW_BLOCK_BYTES) ||
        app_mypc110_firmware_decode(firmware, physical, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ,
            &offset, &internal, &flash) != LIB_STATUS_OK) return LIB_NULL;
    if (internal) return firmware->shadow + offset;
    return flash ? firmware->bios + offset : LIB_NULL;
}

lib_status app_mypc110_firmware_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_firmware *firmware)
{
    const x86_core_base_machine_memory_device_route routes[] = {
        {APP_MYPC110_SMRAM_PHYSICAL_START, APP_MYPC110_SMRAM_BYTES,
            app_mypc110_firmware_callbacks,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_CPU_RAM_OVERLAY, LIB_NULL},
        {APP_MYPC110_VIDEO_PHYSICAL_START, APP_MYPC110_FIRMWARE_BYTES,
            app_mypc110_firmware_callbacks,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT, LIB_NULL},
        {APP_MYPC110_RESET_PHYSICAL_START, APP_MYPC110_FIRMWARE_BANK_BYTES,
            app_mypc110_firmware_callbacks,
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_RESET_OVERLAY, LIB_NULL}
    };

    if (firmware == LIB_NULL || firmware->bios == LIB_NULL || firmware->shadow == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = x86_core_base_machine_install_memory_device_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]), LIB_NULL, LIB_NULL, firmware);
    if (status == LIB_STATUS_OK) {
        status = x86_core_base_machine_set_memory_cache_probe(machine, firmware,
            app_mypc110_firmware_cache_probe);
        if (status == LIB_STATUS_OK)
            status = x86_core_base_machine_set_memory_read_span(machine, firmware, app_mypc110_firmware_span);
        if (status != LIB_STATUS_OK)
            (void)x86_core_base_machine_remove_memory_device_routes(machine, firmware);
    }
    if (status == LIB_STATUS_OK) firmware->machine = machine;
    return status;
}

void app_mypc110_firmware_system_management_active(void *context, lib_bool active)
{
    app_mypc110_firmware *firmware = context;

    if (firmware->smram_active == active) return;
    firmware->smram_active = active;
    x86_core_base_machine_signal_memory_decode_change(firmware->machine,
        APP_MYPC110_SMRAM_PHYSICAL_START, APP_MYPC110_SMRAM_BYTES);
}

/* Preserve the existing board-owned processor-reset route if architectural
 * shutdown is later observed.  The admitted BIOS's first reset is the normal
 * 8042 FEh command; this binding makes no contrary firmware claim. */
static void app_mypc110_firmware_profile_reset(void *context,
    nxvm_hardware_board_base_reset_phase phase)
{
    (void)context;
    (void)phase;
}

static void app_mypc110_firmware_profile_refresh_nmi(void *context)
{
    (void)context;
}

static lib_bool app_mypc110_firmware_profile_refresh_request(void *context,
    lib_u8 *out_address)
{
    (void)context;
    (void)out_address;
    return LIB_FALSE;
}

static void app_mypc110_firmware_profile_refresh_complete(void *context)
{
    (void)context;
}

static lib_bool app_mypc110_firmware_profile_next_deadline(void *context,
    lib_u64 now, lib_u64 *out_tick)
{
    (void)context;
    (void)now;
    (void)out_tick;
    return LIB_FALSE;
}

static void app_mypc110_firmware_profile_finalize(void *context)
{
    (void)context;
}

lib_status app_mypc110_firmware_profile_create(
    const nxvm_hardware_board_base_profile_services *services, void *context,
    nxvm_hardware_board_base_profile_binding *out_binding)
{
    if (services == LIB_NULL || services->core == LIB_NULL || context == LIB_NULL ||
        out_binding == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_binding = (nxvm_hardware_board_base_profile_binding) {
        .context = context,
        .reset = app_mypc110_firmware_profile_reset,
        .refresh_nmi = app_mypc110_firmware_profile_refresh_nmi,
        .refresh_request = app_mypc110_firmware_profile_refresh_request,
        .refresh_complete = app_mypc110_firmware_profile_refresh_complete,
        .next_deadline = app_mypc110_firmware_profile_next_deadline,
        .finalize = app_mypc110_firmware_profile_finalize,
        .shutdown_resets = LIB_TRUE,
        .system_management_active = app_mypc110_firmware_system_management_active};
    return LIB_STATUS_OK;
}
