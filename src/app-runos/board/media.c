#include "lib/types/memory_interface.h"
#include "ata.h"
#include "media_interface.h"
#include "x86-nxvm/board-base/floppy_interface.h"

static x86_nxvm_board_media_result query(void *context, x86_nxvm_board_media_info *info)
{
    const runos_vhd *disk = context;
    *info = (x86_nxvm_board_media_info){
        .id = RUNOS_ATA_MEDIA_ID, .generation = 1u, .present = 1u,
        .capabilities = X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN,
        .geometry = runos_ata_geometry(disk->sectors)
    };
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static x86_nxvm_board_media_result result(lib_status status)
{
    if (status == LIB_STATUS_OK) return X86_NXVM_BOARD_MEDIA_RESULT_OK;
    if (status == LIB_STATUS_INVALID_ARGUMENT) return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    return X86_NXVM_BOARD_MEDIA_RESULT_PERMANENT;
}

/* ATA uses whole records. Never truncate a byte offset to fit the LBA. */
static lib_bool record(lib_u64 offset, lib_u32 bytes)
{
    return bytes == 512u && offset % 512u == 0u && offset / 512u <= LIB_UINT32_MAX;
}

static x86_nxvm_board_media_result read_disk(void *context, lib_u64 offset,
    void *data, lib_u32 bytes)
{
    if (!record(offset, bytes)) return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    return result(runos_vhd_read(context, (lib_u32)(offset / 512u), data));
}

static x86_nxvm_board_media_result write_disk(void *context, lib_u64 offset,
    const void *data, lib_u32 bytes)
{
    if (!record(offset, bytes)) return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    return result(runos_vhd_write(context, (lib_u32)(offset / 512u), data));
}

static x86_nxvm_board_media_result kit_info(void *context, x86_nxvm_board_media_info *info)
{
    (void)context;
    *info = (x86_nxvm_board_media_info){
        .id = RUNOS_KIT_ID, .generation = 1u, .present = 1u,
        .capabilities = X86_NXVM_BOARD_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            X86_NXVM_BOARD_MEDIA_CAPABILITY_READ_ONLY | X86_NXVM_BOARD_MEDIA_CAPABILITY_REMOVABLE,
        .geometry = *x86_nxvm_board_floppy_geometry_get(X86_NXVM_BOARD_FLOPPY_35_1440K)
    };
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

static x86_nxvm_board_media_result read_kit(void *context, lib_u64 offset, void *data, lib_u32 bytes)
{
    if (offset > RUNOS_KIT_BYTES || bytes > RUNOS_KIT_BYTES - offset)
        return X86_NXVM_BOARD_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(data, (const lib_u8 *)context + offset, bytes);
    return X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

lib_status runos_media_create(runos_vhd *disk, lib_u8 *kit, x86_nxvm_board_media_registry **out)
{
    static const x86_nxvm_board_media_provider floppy = {.query = kit_info, .read_bytes = read_kit};
    static const x86_nxvm_board_media_provider provider = {
        .query = query, .read_bytes = read_disk, .write_bytes = write_disk
    };
    lib_status status = x86_nxvm_board_media_registry_create(out);
    if (status != LIB_STATUS_OK) return status;
    status = x86_nxvm_board_media_registry_bind(*out, RUNOS_ATA_MEDIA_ID, disk, &provider);
    if (status == LIB_STATUS_OK && kit)
        status = x86_nxvm_board_media_registry_bind(*out, RUNOS_KIT_ID, kit, &floppy);
    if (status == LIB_STATUS_OK) status = x86_nxvm_board_media_registry_freeze(*out);
    if (status != LIB_STATUS_OK) {
        x86_nxvm_board_media_registry_destroy(*out);
        *out = LIB_NULL;
    }
    return status;
}
