#include "lib/types/memory_interface.h"
#include "ata.h"
#include "media_interface.h"
#include "nxvm-hardware/board-base/floppy_interface.h"

static nxvm_hardware_board_base_media_result query(void *context, nxvm_hardware_board_base_media_info *info)
{
    const runos_vhd *disk = context;
    *info = (nxvm_hardware_board_base_media_info){
        .id = RUNOS_ATA_MEDIA_ID, .generation = 1u, .present = 1u,
        .capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN,
        .geometry = runos_ata_geometry(disk->sectors)
    };
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result result(lib_status status)
{
    if (status == LIB_STATUS_OK) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    if (status == LIB_STATUS_INVALID_ARGUMENT) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
}

/* ATA uses whole records. Never truncate a byte offset to fit the LBA. */
static lib_bool record(lib_u64 offset, lib_u32 bytes)
{
    return bytes == 512u && offset % 512u == 0u && offset / 512u <= LIB_UINT32_MAX;
}

static nxvm_hardware_board_base_media_result read_disk(void *context, lib_u64 offset,
    void *data, lib_u32 bytes)
{
    if (!record(offset, bytes)) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return result(runos_vhd_read(context, (lib_u32)(offset / 512u), data));
}

static nxvm_hardware_board_base_media_result write_disk(void *context, lib_u64 offset,
    const void *data, lib_u32 bytes)
{
    if (!record(offset, bytes)) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return result(runos_vhd_write(context, (lib_u32)(offset / 512u), data));
}

static nxvm_hardware_board_base_media_result kit_info(void *context, nxvm_hardware_board_base_media_info *info)
{
    (void)context;
    *info = (nxvm_hardware_board_base_media_info){
        .id = RUNOS_KIT_ID, .generation = 1u, .present = 1u,
        .capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY | NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE,
        .geometry = *nxvm_hardware_board_base_floppy_geometry_get(NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K)
    };
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result read_kit(void *context, lib_u64 offset, void *data, lib_u32 bytes)
{
    if (offset > RUNOS_KIT_BYTES || bytes > RUNOS_KIT_BYTES - offset)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(data, (const lib_u8 *)context + offset, bytes);
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

lib_status runos_media_create(runos_vhd *disk, lib_u8 *kit, nxvm_hardware_board_base_media_registry **out)
{
    static const nxvm_hardware_board_base_media_provider floppy = {.query = kit_info, .read_bytes = read_kit};
    static const nxvm_hardware_board_base_media_provider provider = {
        .query = query, .read_bytes = read_disk, .write_bytes = write_disk
    };
    lib_status status = nxvm_hardware_board_base_media_registry_create(out);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_board_base_media_registry_bind(*out, RUNOS_ATA_MEDIA_ID, disk, &provider);
    if (status == LIB_STATUS_OK && kit)
        status = nxvm_hardware_board_base_media_registry_bind(*out, RUNOS_KIT_ID, kit, &floppy);
    if (status == LIB_STATUS_OK) status = nxvm_hardware_board_base_media_registry_freeze(*out);
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_board_base_media_registry_destroy(*out);
        *out = LIB_NULL;
    }
    return status;
}
