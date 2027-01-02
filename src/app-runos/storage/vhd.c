#include "lib/types/memory_interface.h"
#include "vhd_interface.h"

/* Fixed VHD and the App sector index remain bounded independently of ATA48. */
#define APP_RUNOS_STORAGE_VHD_MAX_SECTORS LIB_UINT32_MAX
#define APP_RUNOS_STORAGE_CHECKSUM_OFFSET 64u

static lib_u32 app_runos_storage_read_be32(const lib_u8 *p)
{
    return ((lib_u32)p[0] << 24) | ((lib_u32)p[1] << 16) |
        ((lib_u32)p[2] << 8) | p[3];
}

static lib_u64 app_runos_storage_read_be64(const lib_u8 *p)
{
    return ((lib_u64)app_runos_storage_read_be32(p) << 32) | app_runos_storage_read_be32(p + 4);
}

static lib_status app_runos_storage_validate_footer(lib_u8 *footer, lib_size payload)
{
    const lib_u32 checksum = app_runos_storage_read_be32(footer + APP_RUNOS_STORAGE_CHECKSUM_OFFSET);
    lib_u32 sum = 0u;
    lib_memory_set(footer + APP_RUNOS_STORAGE_CHECKSUM_OFFSET, 0u, 4u);
    for (lib_size i = 0u; i < APP_RUNOS_STORAGE_VHD_SECTOR_BYTES; ++i)
        sum += footer[i];
    if (checksum != ~sum || lib_memory_compare(footer, "conectix", 8u) != 0)
        return LIB_STATUS_INVALID_ARGUMENT;

    /* Standard features, format 1.0, fixed disk and no saved VM state. */
    if (app_runos_storage_read_be32(footer + 8) != 2u || app_runos_storage_read_be32(footer + 12) != 0x00010000u ||
        app_runos_storage_read_be32(footer + 60) != 2u || footer[84] != 0u)
        return LIB_STATUS_UNSUPPORTED;
    /* A fixed image has no dynamic header. Only current size describes
     * the payload after a resize, irrespective of original size or CHS. */
    if (app_runos_storage_read_be64(footer + 16) != LIB_UINT64_MAX || app_runos_storage_read_be64(footer + 48) != payload)
        return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

static lib_status app_runos_storage_inspect_disk(app_runos_storage_vhd *disk)
{
    lib_u8 footer[APP_RUNOS_STORAGE_VHD_SECTOR_BYTES];
    const lib_size bytes = lib_storage_medium_byte_count(disk->medium);
    if (bytes <= sizeof(footer) || bytes % APP_RUNOS_STORAGE_VHD_SECTOR_BYTES != 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    const lib_size payload = bytes - sizeof(footer);
    const lib_size sectors = payload / APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
    if (sectors > APP_RUNOS_STORAGE_VHD_MAX_SECTORS) return LIB_STATUS_LIMIT_EXCEEDED;

    lib_status status = lib_storage_medium_read_at(disk->medium, payload, sizeof(footer), footer);
    if (status != LIB_STATUS_OK) return status;
    status = app_runos_storage_validate_footer(footer, payload);
    if (status == LIB_STATUS_OK) disk->sectors = (lib_u32)sectors;
    return status;
}

lib_status app_runos_storage_vhd_probe(const char *path, lib_u32 *sectors)
{
    app_runos_storage_vhd disk = {0};
    lib_status status = lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_READONLY, &disk.medium);
    if (status != LIB_STATUS_OK) return status;
    status = app_runos_storage_inspect_disk(&disk);
    if (status == LIB_STATUS_OK) *sectors = disk.sectors;
    const lib_status closed = app_runos_storage_vhd_close(&disk);
    return status == LIB_STATUS_OK ? closed : status;
}

lib_status app_runos_storage_vhd_open(const char *path, lib_storage_medium_mode mode, app_runos_storage_vhd *disk)
{
    lib_status status = lib_storage_medium_open(path, mode, &disk->medium);
    if (status != LIB_STATUS_OK) return status;
    disk->overlay = mode == LIB_STORAGE_MEDIUM_OVERLAY;
    status = app_runos_storage_inspect_disk(disk);
    if (status != LIB_STATUS_OK) (void)app_runos_storage_vhd_close(disk);
    return status;
}

lib_status app_runos_storage_vhd_close(app_runos_storage_vhd *disk)
{
    disk->count = 0u;
    disk->sectors = 0u;
    return lib_storage_medium_destroy(&disk->medium);
}

lib_status app_runos_storage_vhd_read(app_runos_storage_vhd *disk, lib_u32 lba, void *sector)
{
    if (lba >= disk->sectors) return LIB_STATUS_INVALID_ARGUMENT;
    if (lba - disk->first >= disk->count) {
        const lib_u32 capacity = sizeof(disk->window) / APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
        const lib_u32 left = disk->sectors - lba;
        const lib_u32 count = left < capacity ? left : capacity;
        const lib_size offset = (lib_size)lba * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
        disk->count = 0u;
        lib_status status = lib_storage_medium_read_at(disk->medium, offset,
            count * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES, disk->window);
        /* An error on speculative sectors cannot fail the requested sector. */
        if (status != LIB_STATUS_OK)
            return lib_storage_medium_read_at(disk->medium, offset, APP_RUNOS_STORAGE_VHD_SECTOR_BYTES, sector);
        disk->first = lba;
        disk->count = count;
    }
    lib_memory_copy(sector, disk->window[lba - disk->first], APP_RUNOS_STORAGE_VHD_SECTOR_BYTES);
    return LIB_STATUS_OK;
}

lib_u32 app_runos_storage_vhd_transfer(void *context, lib_u64 lba, lib_u32 count, lib_u8 *data, lib_bool read)
{
    app_runos_storage_vhd *disk = context;
    if (lba >= disk->sectors || count > disk->sectors - lba) return 0u;
    const lib_size offset = (lib_size)lba * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
    if (read) {
        const lib_size bytes = (lib_size)count * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
        return lib_storage_medium_read_at(disk->medium, offset, bytes, data) == LIB_STATUS_OK ? count : 0u;
    }
    /* Direct flush errors can follow a committed write. Never replay it.
     * An Overlay page is acquired before its bytes are modified. Keep each
     * write inside one page so a failure leaves the next sector untouched. */
    if (!disk->overlay) return 0u;
    const lib_size page = 4096u;
    lib_u32 done = 0u;
    disk->count = 0u;
    while (done < count) {
        const lib_size pos = (lib_size)done * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES;
        const lib_u32 room = (lib_u32)((page - (offset + pos) % page) / APP_RUNOS_STORAGE_VHD_SECTOR_BYTES);
        const lib_u32 sectors = count - done < room ? count - done : room;
        if (lib_storage_medium_write_at(disk->medium, offset + pos, data + pos,
                sectors * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES) != LIB_STATUS_OK) break;
        done += sectors;
    }
    return done;
}

lib_status app_runos_storage_vhd_write(app_runos_storage_vhd *disk, lib_u32 lba, const void *sector)
{
    if (lba >= disk->sectors) return LIB_STATUS_INVALID_ARGUMENT;
    if (lba - disk->first < disk->count) disk->count = 0u;
    return lib_storage_medium_write_at(disk->medium,
        (lib_size)lba * APP_RUNOS_STORAGE_VHD_SECTOR_BYTES, sector, APP_RUNOS_STORAGE_VHD_SECTOR_BYTES);
}
