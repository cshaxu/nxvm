#include "lib/types/memory_interface.h"
#include "vhd_interface.h"

/* Fixed VHD and the App sector index remain bounded independently of ATA48. */
#define VHD_MAX_SECTORS LIB_UINT32_MAX
#define CHECKSUM_OFFSET 64u

static lib_u32 read_be32(const lib_u8 *p)
{
    return ((lib_u32)p[0] << 24) | ((lib_u32)p[1] << 16) |
        ((lib_u32)p[2] << 8) | p[3];
}

static lib_u64 read_be64(const lib_u8 *p)
{
    return ((lib_u64)read_be32(p) << 32) | read_be32(p + 4);
}

static lib_status validate_footer(lib_u8 *footer, lib_size payload)
{
    const lib_u32 checksum = read_be32(footer + CHECKSUM_OFFSET);
    lib_u32 sum = 0u;
    lib_memory_set(footer + CHECKSUM_OFFSET, 0u, 4u);
    for (lib_size i = 0u; i < RUNOS_VHD_SECTOR_BYTES; ++i)
        sum += footer[i];
    if (checksum != ~sum || lib_memory_compare(footer, "conectix", 8u) != 0)
        return LIB_STATUS_INVALID_ARGUMENT;

    /* Standard features, format 1.0, fixed disk and no saved VM state. */
    if (read_be32(footer + 8) != 2u || read_be32(footer + 12) != 0x00010000u ||
        read_be32(footer + 60) != 2u || footer[84] != 0u)
        return LIB_STATUS_UNSUPPORTED;
    /* A fixed image has no dynamic header. Only current size describes
     * the payload after a resize, irrespective of original size or CHS. */
    if (read_be64(footer + 16) != LIB_UINT64_MAX || read_be64(footer + 48) != payload)
        return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}

static lib_status inspect_disk(runos_vhd *disk)
{
    lib_u8 footer[RUNOS_VHD_SECTOR_BYTES];
    const lib_size bytes = lib_storage_medium_byte_count(disk->medium);
    if (bytes <= sizeof(footer) || bytes % RUNOS_VHD_SECTOR_BYTES != 0u)
        return LIB_STATUS_INVALID_ARGUMENT;
    const lib_size payload = bytes - sizeof(footer);
    const lib_size sectors = payload / RUNOS_VHD_SECTOR_BYTES;
    if (sectors > VHD_MAX_SECTORS) return LIB_STATUS_LIMIT_EXCEEDED;

    lib_status status = lib_storage_medium_read_at(disk->medium, payload, sizeof(footer), footer);
    if (status != LIB_STATUS_OK) return status;
    status = validate_footer(footer, payload);
    if (status == LIB_STATUS_OK) disk->sectors = (lib_u32)sectors;
    return status;
}

lib_status runos_vhd_probe(const char *path, lib_u32 *sectors, lib_bool *signed_sector)
{
    runos_vhd disk = {0};
    lib_status status = lib_storage_medium_open(path, LIB_STORAGE_MEDIUM_READONLY, &disk.medium);
    if (status != LIB_STATUS_OK) return status;
    status = inspect_disk(&disk);
    lib_u8 signature[2];
    if (status == LIB_STATUS_OK)
        status = lib_storage_medium_read_at(disk.medium, RUNOS_VHD_SECTOR_BYTES - 2u,
            sizeof(signature), signature);
    if (status == LIB_STATUS_OK) {
        *sectors = disk.sectors;
        *signed_sector = signature[0] == 0x55 && signature[1] == 0xaa;
    }
    const lib_status closed = runos_vhd_close(&disk);
    return status == LIB_STATUS_OK ? closed : status;
}

lib_status runos_vhd_open(const char *path, lib_storage_medium_mode mode, runos_vhd *disk)
{
    lib_status status = lib_storage_medium_open(path, mode, &disk->medium);
    if (status != LIB_STATUS_OK) return status;
    status = inspect_disk(disk);
    if (status != LIB_STATUS_OK) (void)runos_vhd_close(disk);
    return status;
}

lib_status runos_vhd_close(runos_vhd *disk)
{
    disk->count = 0u;
    disk->sectors = 0u;
    return lib_storage_medium_destroy(&disk->medium);
}

lib_status runos_vhd_read(runos_vhd *disk, lib_u32 lba, void *sector)
{
    if (lba >= disk->sectors) return LIB_STATUS_INVALID_ARGUMENT;
    if (lba - disk->first >= disk->count) {
        const lib_u32 capacity = sizeof(disk->window) / RUNOS_VHD_SECTOR_BYTES;
        const lib_u32 left = disk->sectors - lba;
        const lib_u32 count = left < capacity ? left : capacity;
        const lib_size offset = (lib_size)lba * RUNOS_VHD_SECTOR_BYTES;
        disk->count = 0u;
        lib_status status = lib_storage_medium_read_at(disk->medium, offset,
            count * RUNOS_VHD_SECTOR_BYTES, disk->window);
        /* An error on speculative sectors cannot fail the requested sector. */
        if (status != LIB_STATUS_OK)
            return lib_storage_medium_read_at(disk->medium, offset, RUNOS_VHD_SECTOR_BYTES, sector);
        disk->first = lba;
        disk->count = count;
    }
    lib_memory_copy(sector, disk->window[lba - disk->first], RUNOS_VHD_SECTOR_BYTES);
    return LIB_STATUS_OK;
}

lib_status runos_vhd_write(runos_vhd *disk, lib_u32 lba, const void *sector)
{
    if (lba >= disk->sectors) return LIB_STATUS_INVALID_ARGUMENT;
    if (lba - disk->first < disk->count) disk->count = 0u;
    return lib_storage_medium_write_at(disk->medium,
        (lib_size)lba * RUNOS_VHD_SECTOR_BYTES, sector, RUNOS_VHD_SECTOR_BYTES);
}
