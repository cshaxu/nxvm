#include "lib/types/memory_interface.h"
#include "ata.h"
#include "media_interface.h"
#include "ibmpc-hardware/board-base/floppy_interface.h"

static ibmpc_hardware_board_base_media_result app_runos_board_query(void *context, ibmpc_hardware_board_base_media_info *info)
{
    const app_runos_storage_vhd *disk = context;
    *info = (ibmpc_hardware_board_base_media_info){
        .id = APP_RUNOS_BOARD_ATA_MEDIA_ID, .generation = 1u, .present = 1u,
        .capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_NON_ROTATING,
        .geometry = app_runos_board_ata_geometry(disk->sectors)
    };
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result app_runos_board_result(lib_status status)
{
    if (status == LIB_STATUS_OK) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    if (status == LIB_STATUS_INVALID_ARGUMENT) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
}

/* ATA uses whole records. Never truncate a byte offset to fit the LBA. */
static lib_bool app_runos_board_record(lib_u64 offset, lib_u32 bytes)
{
    return bytes == 512u && offset % 512u == 0u && offset / 512u <= LIB_UINT32_MAX;
}

static ibmpc_hardware_board_base_media_result app_runos_board_read_disk(void *context, lib_u64 offset,
    void *data, lib_u32 bytes)
{
    if (!app_runos_board_record(offset, bytes)) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return app_runos_board_result(app_runos_storage_vhd_read(context, (lib_u32)(offset / 512u), data));
}

static ibmpc_hardware_board_base_media_result app_runos_board_write_disk(void *context, lib_u64 offset,
    const void *data, lib_u32 bytes)
{
    if (!app_runos_board_record(offset, bytes)) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return app_runos_board_result(app_runos_storage_vhd_write(context, (lib_u32)(offset / 512u), data));
}

static ibmpc_hardware_board_base_media_result app_runos_board_kit_info(void *context, ibmpc_hardware_board_base_media_info *info)
{
    (void)context;
    *info = (ibmpc_hardware_board_base_media_info){
        .id = APP_RUNOS_BOARD_KIT_ID, .generation = 1u, .present = 1u,
        .capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY | IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE,
        .geometry = *ibmpc_hardware_board_base_floppy_geometry_get(IBMPC_HARDWARE_BOARD_BASE_FLOPPY_35_1440K)
    };
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result app_runos_board_read_kit(void *context, lib_u64 offset, void *data, lib_u32 bytes)
{
    if (offset > APP_RUNOS_BOARD_KIT_BYTES || bytes > APP_RUNOS_BOARD_KIT_BYTES - offset)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(data, (const lib_u8 *)context + offset, bytes);
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

lib_status app_runos_board_media_create(app_runos_storage_vhd *disk, lib_u8 *kit, ibmpc_hardware_board_base_media_registry **out)
{
    static const ibmpc_hardware_board_base_media_provider floppy = {.query = app_runos_board_kit_info, .read_bytes = app_runos_board_read_kit};
    static const ibmpc_hardware_board_base_media_provider provider = {
        .query = app_runos_board_query, .read_bytes = app_runos_board_read_disk, .write_bytes = app_runos_board_write_disk,
        .transfer_records = app_runos_storage_vhd_transfer
    };
    lib_status status = ibmpc_hardware_board_base_media_registry_create(out);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_hardware_board_base_media_registry_bind(*out, APP_RUNOS_BOARD_ATA_MEDIA_ID, disk, &provider);
    if (status == LIB_STATUS_OK && kit)
        status = ibmpc_hardware_board_base_media_registry_bind(*out, APP_RUNOS_BOARD_KIT_ID, kit, &floppy);
    if (status == LIB_STATUS_OK) status = ibmpc_hardware_board_base_media_registry_freeze(*out);
    if (status != LIB_STATUS_OK) {
        ibmpc_hardware_board_base_media_registry_destroy(*out);
        *out = LIB_NULL;
    }
    return status;
}
