#include "lib/types/memory_interface.h"

#include "app-my5160/machine_config.h"
#include "nxvm-hardware/board-base/rom_validation_interface.h"
#include "nxvm-hardware/board-base/rom_mapping_interface.h"

typedef struct my5160_firmware {
    const lib_u8 *system_bytes;
    const lib_u8 *xebec_bytes;
    const lib_u8 *video_bytes;
    lib_size video_byte_count;
} my5160_firmware;

static lib_status vm_profile_xt_5160_268_firmware_configure(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    const my5160_firmware *rom = opaque;
    nxvm_hardware_board_base_rom_region regions[3u];
    lib_size count = 1u;

    regions[0] = (nxvm_hardware_board_base_rom_region) {
        VM_PROFILE_XT_5160_268_SYSTEM_ROM_PHYSICAL_START, rom->system_bytes,
        VM_PROFILE_XT_5160_268_SYSTEM_ROM_BYTES };
    if (rom->video_bytes != LIB_NULL)
        regions[count++] = (nxvm_hardware_board_base_rom_region) {0x000c0000u,
            rom->video_bytes, rom->video_byte_count};
    if (rom->xebec_bytes != LIB_NULL)
        regions[count++] = (nxvm_hardware_board_base_rom_region) {
            VM_PROFILE_XT_5160_268_XEBEC_ROM_PHYSICAL_START, rom->xebec_bytes,
            VM_PROFILE_XT_5160_268_XEBEC_ROM_BYTES };
    return nxvm_hardware_board_base_rom_register(firmware, regions, count, LIB_NULL, 0u);
}

static lib_status vm_profile_xt_5160_268_firmware_reset(void *opaque,
    x86_core_base_machine_firmware_context *firmware)
{
    /* The Core retains the immutable mappings across resets. */
    (void)opaque;
    (void)firmware;
    return LIB_STATUS_OK;
}

lib_status my5160_firmware_prepare(const nxvm_machine_runtime_assets *assets,
    lib_size bios_count, nxvm_machine_runtime_construction *candidate)
{
    static const x86_core_base_machine_firmware_provider provider = {
        vm_profile_xt_5160_268_firmware_configure,
        vm_profile_xt_5160_268_firmware_reset,
        LIB_NULL
    };
    const nxvm_machine_runtime_asset_bytes system = assets->bios[0];
    const nxvm_machine_runtime_asset_bytes xebec = bios_count == 2u ?
        assets->bios[1] : (nxvm_machine_runtime_asset_bytes){0};
    const nxvm_machine_runtime_asset_bytes video = assets->video;

    if (system.data == LIB_NULL || system.bytes != VM_PROFILE_XT_5160_268_SYSTEM_ROM_BYTES ||
        (xebec.data == LIB_NULL ? xebec.bytes != 0u :
            xebec.bytes != VM_PROFILE_XT_5160_268_XEBEC_ROM_BYTES) ||
        (video.data == LIB_NULL ? video.bytes != 0u :
            !nxvm_hardware_board_base_byob_option_rom_is_valid(video.data, video.bytes,
                NXVM_HARDWARE_BOARD_BASE_BYOB_OPTION_ROM_MAX_BYTES)))
        return LIB_STATUS_INVALID_ARGUMENT;

    /* Fixed system and Xebec sizes plus at most 32 KiB of option ROM. */
    my5160_firmware *rom = lib_allocate(sizeof(*rom) + system.bytes + xebec.bytes + video.bytes);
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
    candidate->profile = (nxvm_machine_runtime_profile_binding){.context = rom, .release = lib_release};
    return LIB_STATUS_OK;
}
