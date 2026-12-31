/* Copyright 2012-2014 Neko. */

/* VFDD implements profile-configured floppy media. */
#include "lib/types/memory_interface.h"
#include "ibmpc-machine/media/fdd.h"

lib_status ibmpc_machine_media_fdd_allocate(const ibmpc_hardware_board_base_media_geometry *geometry,
    ibmpc_machine_media_fdd **out_fdd)
{
    ibmpc_machine_media_fdd *candidate;

    if (out_fdd == LIB_NULL || *out_fdd != LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    candidate = lib_allocate(sizeof(*candidate));
    if (candidate == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_status status = ibmpc_machine_media_fdd_initialize_with_geometry(candidate, geometry);
    if (status != LIB_STATUS_OK) {
        lib_release(candidate);
        return status;
    }
    *out_fdd = candidate;
    return LIB_STATUS_OK;
}

void ibmpc_machine_media_fdd_destroy(ibmpc_machine_media_fdd **fdd)
{
    if (fdd == LIB_NULL || *fdd == LIB_NULL) return;
    ibmpc_machine_media_fdd_finalize(*fdd);
    lib_release(*fdd);
    *fdd = LIB_NULL;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_query(void *context,
    ibmpc_hardware_board_base_media_info *out_info)
{
    const ibmpc_machine_media_fdd *fdd = (const ibmpc_machine_media_fdd *)context;

    if (fdd == LIB_NULL || out_info == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    out_info->generation = fdd->connect.media_generation;
    out_info->capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_ADDRESS_MARKS;
    if (fdd->connect.flagReadOnly)
        out_info->capabilities |= IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY;
    out_info->present = fdd->connect.flagDiskExist;
    out_info->geometry = fdd->geometry;
    return out_info->present ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK :
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    const ibmpc_machine_media_fdd *fdd = (const ibmpc_machine_media_fdd *)context;
    lib_size image_size;

    if (fdd == LIB_NULL || !fdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (buffer == LIB_NULL || fdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    image_size = ibmpc_machine_media_fdd_image_size(fdd);
    if (offset > image_size || byte_count > image_size - offset)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return lib_storage_medium_read_at(fdd->connect.medium, (lib_size)offset,
        byte_count, buffer) == LIB_STATUS_OK ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK :
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_write(void *context,
    lib_u64 offset, const void *buffer, lib_u32 byte_count)
{
    ibmpc_machine_media_fdd *fdd = (ibmpc_machine_media_fdd *)context;
    lib_size image_size;

    if (fdd == LIB_NULL || !fdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (buffer == LIB_NULL || fdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    image_size = ibmpc_machine_media_fdd_image_size(fdd);
    if (offset > image_size || byte_count > image_size - offset)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    return lib_storage_medium_write_at(fdd->connect.medium, (lib_size)offset,
        buffer, byte_count) == LIB_STATUS_OK ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK :
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_format(void *context,
    lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill)
{
    ibmpc_machine_media_fdd *fdd = (ibmpc_machine_media_fdd *)context;
    lib_u64 sector_total;

    if (fdd == LIB_NULL || !fdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (fdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    sector_total = fdd->geometry.logical_sector_count;
    if (logical_sector >= sector_total || sector_count > sector_total - logical_sector)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (lib_storage_medium_fill_at(fdd->connect.medium,
        (lib_size)(logical_sector * fdd->geometry.bytes_per_sector),
        (lib_size)sector_count * fdd->geometry.bytes_per_sector, fill) != LIB_STATUS_OK)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    ++fdd->connect.media_generation;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_get_address_mark(
    void *context, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark *out_mark)
{
    const ibmpc_machine_media_fdd *fdd = (const ibmpc_machine_media_fdd *)context;
    lib_u64 sector_total;

    if (fdd == LIB_NULL || !fdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (out_mark == LIB_NULL || fdd->connect.address_marks == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    sector_total = fdd->geometry.logical_sector_count;
    if (logical_sector >= sector_total) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    *out_mark = fdd->connect.address_marks[logical_sector] ?
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA : IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_fdd_media_set_address_mark(
    void *context, lib_u64 logical_sector,
    ibmpc_hardware_board_base_media_address_mark mark)
{
    ibmpc_machine_media_fdd *fdd = (ibmpc_machine_media_fdd *)context;
    lib_u64 sector_total;

    if (fdd == LIB_NULL || !fdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (fdd->connect.address_marks == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    sector_total = fdd->geometry.logical_sector_count;
    if (logical_sector >= sector_total || (mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA &&
        mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA))
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    fdd->connect.address_marks[logical_sector] =
        mark == IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

const ibmpc_hardware_board_base_media_provider *ibmpc_machine_media_fdd_media_provider(void)
{
    static const ibmpc_hardware_board_base_media_provider provider = {
        .query = ibmpc_machine_media_fdd_media_query,
        .read_bytes = ibmpc_machine_media_fdd_media_read,
        .write_bytes = ibmpc_machine_media_fdd_media_write,
        .format_sectors = ibmpc_machine_media_fdd_media_format,
        .get_address_mark = ibmpc_machine_media_fdd_media_get_address_mark,
        .set_address_mark = ibmpc_machine_media_fdd_media_set_address_mark,
    };
    return &provider;
}

static lib_bool ibmpc_machine_media_fdd_geometry_is_valid(
    const ibmpc_hardware_board_base_media_geometry *geometry)
{
    lib_size sector_count;

    if (geometry == LIB_NULL || geometry->cylinders == 0u ||
        geometry->heads == 0u || geometry->sectors_per_track == 0u ||
        geometry->bytes_per_sector == 0u) return LIB_FALSE;
    if (geometry->cylinders > LIB_SIZE_MAX / geometry->heads) {
        return LIB_FALSE;
    }
    sector_count = (lib_size)geometry->cylinders * geometry->heads;
    if (geometry->sectors_per_track > LIB_SIZE_MAX / sector_count) {
        return LIB_FALSE;
    }
    sector_count *= geometry->sectors_per_track;
    return geometry->logical_sector_count == sector_count &&
        geometry->bytes_per_sector <= LIB_SIZE_MAX / sector_count;
}

lib_size ibmpc_machine_media_fdd_image_size(const ibmpc_machine_media_fdd *fdd)
{
    return (lib_size)fdd->geometry.logical_sector_count * fdd->geometry.bytes_per_sector;
}

lib_bool ibmpc_machine_media_fdd_has_media(const ibmpc_machine_media_fdd *fdd)
{
    return fdd != LIB_NULL && fdd->connect.flagDiskExist;
}

static lib_status ibmpc_machine_media_fdd_install_medium(ibmpc_machine_media_fdd *fdd,
    lib_storage_medium *candidate, lib_bool readonly)
{
    lib_storage_medium *old_medium = LIB_NULL;
    lib_status status = lib_storage_medium_replace(&fdd->connect.medium,
        candidate, &old_medium);

    if (status != LIB_STATUS_OK) {
        lib_storage_medium_destroy(&candidate);
        return status;
    }
    lib_memory_set(fdd->connect.address_marks, 0, (lib_size)fdd->geometry.logical_sector_count);
    fdd->connect.flagReadOnly = readonly;
    fdd->connect.flagDiskExist = LIB_TRUE;
    ++fdd->connect.media_generation;
    return lib_storage_medium_destroy(&old_medium);
}

lib_status ibmpc_machine_media_fdd_replace_bytes(ibmpc_machine_media_fdd *fdd, const void *bytes,
    lib_size byte_count)
{
    lib_storage_medium *candidate = LIB_NULL;
    lib_status status;

    if (fdd == LIB_NULL || bytes == LIB_NULL ||
        byte_count != ibmpc_machine_media_fdd_image_size(fdd))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_create_overlay(bytes, byte_count, &candidate);
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_machine_media_fdd_install_medium(fdd, candidate, LIB_FALSE);
}

lib_status ibmpc_machine_media_fdd_initialize_with_geometry(ibmpc_machine_media_fdd *fdd,
    const ibmpc_hardware_board_base_media_geometry *geometry)
{
    lib_status status;

    if (fdd == LIB_NULL || !ibmpc_machine_media_fdd_geometry_is_valid(geometry)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_set((void *)fdd, 0u, sizeof(*fdd));
    fdd->geometry = *geometry;
    status = lib_storage_medium_create_zero_overlay(ibmpc_machine_media_fdd_image_size(fdd),
        &fdd->connect.medium);
    if (status != LIB_STATUS_OK) return status;
    fdd->connect.address_marks = lib_allocate_zero((lib_size)geometry->logical_sector_count, sizeof(lib_u8));
    if (fdd->connect.address_marks == LIB_NULL) {
        ibmpc_machine_media_fdd_finalize(fdd);
        return LIB_STATUS_NO_MEMORY;
    }
    return LIB_STATUS_OK;
}

void ibmpc_machine_media_fdd_finalize(ibmpc_machine_media_fdd *fdd)
{
    if (fdd == LIB_NULL) return;
    lib_storage_medium_destroy(&fdd->connect.medium);
    lib_release(fdd->connect.address_marks);
    fdd->connect.address_marks = LIB_NULL;
}

void ibmpc_machine_media_fdd_create_for(ibmpc_machine_media_fdd *fdd)
{
    if (fdd != LIB_NULL && fdd->connect.medium != LIB_NULL &&
        fdd->connect.address_marks != LIB_NULL) {
        fdd->connect.flagDiskExist = LIB_TRUE;
        fdd->connect.media_generation++;
    }
}

lib_status ibmpc_machine_media_fdd_insert_for(ibmpc_machine_media_fdd *fdd, const char *file_name,
    lib_storage_medium_mode mode)
{
    lib_storage_medium *candidate = LIB_NULL;
    lib_status status;

    if (fdd == LIB_NULL || file_name == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_open(file_name, mode, &candidate);
    if (status != LIB_STATUS_OK) return status;
    if (lib_storage_medium_byte_count(candidate) != ibmpc_machine_media_fdd_image_size(fdd)) {
        lib_storage_medium_destroy(&candidate);
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return ibmpc_machine_media_fdd_install_medium(fdd, candidate,
        mode == LIB_STORAGE_MEDIUM_READONLY);
}

lib_status ibmpc_machine_media_fdd_remove_for(ibmpc_machine_media_fdd *fdd)
{
    lib_status status;

    if (fdd == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_destroy(&fdd->connect.medium);
    fdd->connect.flagDiskExist = LIB_FALSE;
    fdd->connect.flagReadOnly = LIB_FALSE;
    fdd->connect.media_generation++;
    return status;
}
