#include "lib/types/memory_interface.h"

#include "app-5160/machine_config.h"
#include "ibmpc-hardware/board-base/rom_validation_interface.h"
#include "ibmpc-hardware/board-base/rom_mapping_interface.h"

typedef struct app_5160_firmware {
    const lib_u8 *system_bytes;
    const lib_u8 *xebec_bytes;
    const lib_u8 *video_bytes;
    lib_size video_byte_count;
} app_5160_firmware;

static lib_status app_5160_firmware_configure(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    const app_5160_firmware *rom = opaque;
    ibmpc_hardware_board_base_rom_region regions[3u];
    lib_size count = 1u;

    regions[0] = (ibmpc_hardware_board_base_rom_region) {
        APP_5160_SYSTEM_ROM_PHYSICAL_START, rom->system_bytes,
        APP_5160_SYSTEM_ROM_BYTES };
    if (rom->video_bytes != LIB_NULL)
        regions[count++] = (ibmpc_hardware_board_base_rom_region) {0x000c0000u,
            rom->video_bytes, rom->video_byte_count};
    if (rom->xebec_bytes != LIB_NULL)
        regions[count++] = (ibmpc_hardware_board_base_rom_region) {
            APP_5160_XEBEC_ROM_PHYSICAL_START, rom->xebec_bytes,
            APP_5160_XEBEC_ROM_BYTES };
    return ibmpc_hardware_board_base_rom_register(firmware, regions, count, LIB_NULL, 0u);
}

static lib_status app_5160_firmware_reset(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    /* The Core retains the immutable mappings across resets. */
    (void)opaque;
    (void)firmware;
    return LIB_STATUS_OK;
}

lib_status app_5160_firmware_prepare(const ibmpc_machine_runtime_assets *assets,
    lib_size bios_count, ibmpc_machine_runtime_construction *candidate)
{
    static const x86_core_base_machine_firmware_provider provider = {
        app_5160_firmware_configure,
        app_5160_firmware_reset,
        LIB_NULL
    };
    const ibmpc_machine_runtime_asset_bytes system = assets->bios[0];
    const ibmpc_machine_runtime_asset_bytes xebec = bios_count == 2u ?
        assets->bios[1] : (ibmpc_machine_runtime_asset_bytes){0};
    const ibmpc_machine_runtime_asset_bytes video = assets->video;

    if (system.data == LIB_NULL || system.bytes != APP_5160_SYSTEM_ROM_BYTES ||
        (xebec.data == LIB_NULL ? xebec.bytes != 0u :
            xebec.bytes != APP_5160_XEBEC_ROM_BYTES) ||
        (video.data == LIB_NULL ? video.bytes != 0u :
            !ibmpc_hardware_board_base_byob_option_rom_is_valid(video.data, video.bytes,
                IBMPC_HARDWARE_BOARD_BASE_BYOB_OPTION_ROM_MAX_BYTES)))
        return LIB_STATUS_INVALID_ARGUMENT;

    /* Fixed system and Xebec sizes plus at most 32 KiB of option ROM. */
    app_5160_firmware *rom = lib_allocate(sizeof(*rom) + system.bytes + xebec.bytes + video.bytes);
    if (rom == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_u8 *image = (lib_u8 *)(rom + 1);
    rom->system_bytes = lib_memory_copy(image, system.data, system.bytes);
    image += system.bytes;
    rom->xebec_bytes = xebec.data == LIB_NULL ? LIB_NULL :
        lib_memory_copy(image, xebec.data, xebec.bytes);
    image += xebec.bytes;
    rom->video_bytes = video.data == LIB_NULL ? LIB_NULL :
        lib_memory_copy(image, video.data, video.bytes);
    rom->video_byte_count = video.bytes;
    candidate->firmware_provider = &provider;
    candidate->firmware_context = rom;
    candidate->profile = (ibmpc_machine_runtime_profile_binding){.context = rom, .release = lib_release};
    return LIB_STATUS_OK;
}
