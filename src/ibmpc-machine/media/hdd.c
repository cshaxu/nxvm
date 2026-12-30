/* Copyright 2012-2014 Neko. */

/* Fixed-disk media capacity and CHS geometry are construction inputs. */
#include "lib/types/memory_interface.h"




#include "ibmpc-machine/media/hdd.h"

lib_status ibmpc_machine_media_hdd_allocate(ibmpc_machine_media_hdd **out_hdd)
{
    ibmpc_machine_media_hdd *candidate;

    if (out_hdd == LIB_NULL || *out_hdd != LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    candidate = lib_allocate_zero(1u, sizeof(*candidate));
    if (candidate == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    ibmpc_machine_media_hdd_initialize(candidate);
    *out_hdd = candidate;
    return LIB_STATUS_OK;
}

static void ibmpc_machine_media_hdd_clear_records(ibmpc_machine_media_hdd *hdd)
{
    while (hdd->connect.tracks != LIB_NULL) {
        ibmpc_machine_media_hdd_track *track = hdd->connect.tracks;
        hdd->connect.tracks = track->next;
        lib_release(track);
    }
    while (hdd->connect.records != LIB_NULL) {
        ibmpc_machine_media_hdd_ecc_record *record = hdd->connect.records;
        hdd->connect.records = record->next;
        lib_release(record);
    }
}

static void ibmpc_machine_media_hdd_invalidate_records(ibmpc_machine_media_hdd *hdd,
    lib_u64 offset, lib_u64 byte_count)
{
    ibmpc_machine_media_hdd_ecc_record **slot = &hdd->connect.records;
    lib_u64 first = offset / 512u;
    lib_u64 last = (offset + byte_count - 1u) / 512u;

    while (*slot != LIB_NULL) {
        ibmpc_machine_media_hdd_ecc_record *record = *slot;
        if (record->sector >= first && record->sector <= last) {
            *slot = record->next;
            lib_release(record);
        } else slot = &record->next;
    }
}

void ibmpc_machine_media_hdd_destroy(ibmpc_machine_media_hdd **hdd)
{
    if (hdd == LIB_NULL || *hdd == LIB_NULL) return;
    ibmpc_machine_media_hdd_finalize(*hdd);
    lib_release(*hdd);
    *hdd = LIB_NULL;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_query(void *context,
    ibmpc_hardware_board_base_media_info *out_info)
{
    const ibmpc_machine_media_hdd *hdd = (const ibmpc_machine_media_hdd *)context;

    if (hdd == LIB_NULL || out_info == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    out_info->generation = hdd->connect.media_generation;
    out_info->capabilities = IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE;
    if (hdd->connect.flagReadOnly)
        out_info->capabilities |= IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY;
    out_info->present = hdd->connect.flagDiskExist;
    out_info->geometry.logical_sector_count = hdd->connect.virtual_byte_count /
        hdd->data.nbyte;
    out_info->geometry.bytes_per_sector = hdd->data.nbyte;
    out_info->geometry.cylinders = hdd->data.ncyl;
    out_info->geometry.heads = hdd->data.nhead;
    out_info->geometry.sectors_per_track = hdd->data.nsector;
    return out_info->present ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK :
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    const ibmpc_machine_media_hdd *hdd = (const ibmpc_machine_media_hdd *)context;
    lib_size image_size;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    image_size = hdd->connect.virtual_byte_count;
    if (offset > image_size || byte_count > image_size - offset)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (byte_count == 0u) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    if (buffer == LIB_NULL || hdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    return lib_storage_medium_read_at(hdd->connect.medium, (lib_size)offset,
        byte_count, buffer) == LIB_STATUS_OK ? IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK :
        IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_write(void *context,
    lib_u64 offset, const void *buffer, lib_u32 byte_count)
{
    ibmpc_machine_media_hdd *hdd = (ibmpc_machine_media_hdd *)context;
    lib_size image_size;
    lib_status status;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (hdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    image_size = hdd->connect.virtual_byte_count;
    if (offset > image_size || byte_count > image_size - offset)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (byte_count == 0u) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    if (buffer == LIB_NULL || hdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    status = lib_storage_medium_write_at(hdd->connect.medium, (lib_size)offset,
        buffer, byte_count);
    if (status != LIB_STATUS_OK) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    ibmpc_machine_media_hdd_invalidate_records(hdd, offset, byte_count);
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static lib_bool ibmpc_machine_media_hdd_sector_is_bad(const ibmpc_machine_media_hdd *hdd, lib_u64 sector)
{
    for (const ibmpc_machine_media_hdd_track *track = hdd->connect.tracks;
        track != LIB_NULL; track = track->next) {
        if (sector < track->format.first_sector ||
            sector - track->format.first_sector >= track->format.sector_count) continue;
        for (lib_u32 index = 0u; index < track->format.sector_count; ++index)
            if (track->format.ids[index] == sector - track->format.first_sector)
                return track->format.bad[index];
        break;
    }
    return LIB_FALSE;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_read_record(void *context,
    lib_u64 sector, ibmpc_hardware_board_base_media_record *out_record)
{
    ibmpc_machine_media_hdd *hdd = context;
    ibmpc_hardware_board_base_media_record candidate = {0};
    ibmpc_hardware_board_base_media_result result;
    const ibmpc_machine_media_hdd_ecc_record *record;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (sector >= hdd->connect.virtual_byte_count / 512u)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (out_record == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    if (ibmpc_machine_media_hdd_sector_is_bad(hdd, sector)) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK;
    result = ibmpc_machine_media_hdd_media_read(hdd, sector * 512u, candidate.data, 512u);
    if (result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return result;
    for (record = hdd->connect.records; record != LIB_NULL; record = record->next) {
        if (record->sector != sector) continue;
        lib_memory_copy(candidate.ecc, record->ecc, sizeof(candidate.ecc));
        candidate.ecc_present = LIB_TRUE;
        break;
    }
    *out_record = candidate;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_write_record(void *context,
    lib_u64 sector, const ibmpc_hardware_board_base_media_record *record)
{
    ibmpc_machine_media_hdd *hdd = context;
    ibmpc_machine_media_hdd_ecc_record *candidate = LIB_NULL;
    ibmpc_hardware_board_base_media_result result;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (hdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (sector >= hdd->connect.virtual_byte_count / 512u)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (record == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    if (ibmpc_machine_media_hdd_sector_is_bad(hdd, sector)) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK;
    if (record->ecc_present) {
        candidate = lib_allocate_zero(1u, sizeof(*candidate));
        if (candidate == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT;
        candidate->sector = sector;
        lib_memory_copy(candidate->ecc, record->ecc, sizeof(candidate->ecc));
    }
    result = ibmpc_machine_media_hdd_media_write(hdd, sector * 512u, record->data, 512u);
    if (result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_release(candidate);
        return result;
    }
    if (candidate != LIB_NULL) {
        candidate->next = hdd->connect.records;
        hdd->connect.records = candidate;
    }
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_format(void *context,
    lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill)
{
    ibmpc_machine_media_hdd *hdd = (ibmpc_machine_media_hdd *)context;
    lib_u64 sector_total;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (hdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (hdd->connect.medium == LIB_NULL)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    sector_total = hdd->connect.virtual_byte_count / hdd->data.nbyte;
    if (logical_sector >= sector_total || sector_count > sector_total - logical_sector)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    if (lib_storage_medium_fill_at(hdd->connect.medium,
        (lib_size)(logical_sector * hdd->data.nbyte),
        (lib_size)sector_count * hdd->data.nbyte, fill) != LIB_STATUS_OK)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    if (sector_count != 0u)
        ibmpc_machine_media_hdd_invalidate_records(hdd, logical_sector * hdd->data.nbyte,
            (lib_u64)sector_count * hdd->data.nbyte);
    ++hdd->connect.media_generation;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_machine_media_hdd_media_format_track(void *context,
    const ibmpc_hardware_board_base_media_track *format)
{
    ibmpc_machine_media_hdd *hdd = context;
    ibmpc_machine_media_hdd_track *candidate;
    ibmpc_machine_media_hdd_track **slot;
    ibmpc_hardware_board_base_media_result result;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (hdd->connect.flagReadOnly) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (format == LIB_NULL || format->sector_count == 0u ||
        format->sector_count > sizeof(format->ids) ||
        format->first_sector >= hdd->connect.virtual_byte_count / 512u ||
        format->sector_count > hdd->connect.virtual_byte_count / 512u - format->first_sector)
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    candidate = lib_allocate_zero(1u, sizeof(*candidate));
    if (candidate == LIB_NULL) return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT;
    candidate->format = *format;
    if (format->fill_payload) {
        result = ibmpc_machine_media_hdd_media_format(hdd, format->first_sector,
            format->sector_count, format->fill);
        if (result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
            lib_release(candidate);
            return result;
        }
    } else {
        ibmpc_machine_media_hdd_invalidate_records(hdd, format->first_sector * 512u,
            (lib_u64)format->sector_count * 512u);
        ++hdd->connect.media_generation;
    }
    slot = &hdd->connect.tracks;
    while (*slot != LIB_NULL) {
        ibmpc_machine_media_hdd_track *track = *slot;
        if (track->format.first_sector < format->first_sector + format->sector_count &&
            format->first_sector < track->format.first_sector + track->format.sector_count) {
            *slot = track->next;
            lib_release(track);
        } else slot = &track->next;
    }
    candidate->next = hdd->connect.tracks;
    hdd->connect.tracks = candidate;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

const ibmpc_hardware_board_base_media_provider *ibmpc_machine_media_hdd_media_provider(void)
{
    static const ibmpc_hardware_board_base_media_provider provider = {
        .query = ibmpc_machine_media_hdd_media_query,
        .read_bytes = ibmpc_machine_media_hdd_media_read,
        .write_bytes = ibmpc_machine_media_hdd_media_write,
        .format_sectors = ibmpc_machine_media_hdd_media_format,
        .read_record = ibmpc_machine_media_hdd_media_read_record,
        .write_record = ibmpc_machine_media_hdd_media_write_record,
        .format_track = ibmpc_machine_media_hdd_media_format_track,
    };
    return &provider;
}

lib_size ibmpc_machine_media_hdd_image_size(const ibmpc_machine_media_hdd *hdd) {
    return hdd == LIB_NULL ? 0u : hdd->connect.virtual_byte_count;
}

lib_size ibmpc_machine_media_hdd_raw_byte_count(const ibmpc_machine_media_hdd *hdd) {
    return hdd == LIB_NULL ? 0u : hdd->connect.raw_byte_count;
}

lib_u32 ibmpc_machine_media_hdd_cylinders(const ibmpc_machine_media_hdd *hdd) {
    return hdd == LIB_NULL ? 0u : hdd->data.ncyl;
}

lib_bool ibmpc_machine_media_hdd_has_media(const ibmpc_machine_media_hdd *hdd) {
    return hdd != LIB_NULL && hdd->connect.flagDiskExist;
}

static lib_status ibmpc_machine_media_hdd_capacity_from_raw(lib_size raw_byte_count,
    lib_size *out_virtual_byte_count, lib_u32 *out_cylinders)
{
    const lib_size sector_size = 512u;
    const lib_size sectors_per_cylinder = 16u * 63u;
    const lib_size lba28_sector_limit = 0x10000000u;
    lib_size virtual_byte_count;
    lib_size sectors;
    lib_size cylinders;

    if (out_virtual_byte_count == LIB_NULL || out_cylinders == LIB_NULL ||
        raw_byte_count > (LIB_SIZE_MAX) - (sector_size - 1u)) {
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    virtual_byte_count = raw_byte_count == 0u ? 0u :
        ((raw_byte_count + sector_size - 1u) / sector_size) * sector_size;
    sectors = virtual_byte_count / sector_size;
    cylinders = sectors == 0u ? 0u :
        (sectors + sectors_per_cylinder - 1u) / sectors_per_cylinder;
    if (sectors > lba28_sector_limit || cylinders > LIB_UINT32_MAX) {
        return LIB_STATUS_LIMIT_EXCEEDED;
    }
    *out_virtual_byte_count = virtual_byte_count;
    *out_cylinders = (lib_u32)cylinders;
    return LIB_STATUS_OK;
}

static lib_status ibmpc_machine_media_hdd_allocate_candidate(
    lib_size byte_count, lib_storage_medium **out_medium)
{
    *out_medium = LIB_NULL;
    return byte_count == 0u ? LIB_STATUS_OK :
        lib_storage_medium_create_zero_overlay(byte_count, out_medium);
}

static lib_status ibmpc_machine_media_hdd_install_medium(ibmpc_machine_media_hdd *hdd,
    lib_storage_medium *candidate, lib_size raw_byte_count,
    lib_size virtual_byte_count, lib_u32 cylinders, lib_bool readonly)
{
    lib_storage_medium *old_medium = LIB_NULL;
    lib_status status = lib_storage_medium_replace(&hdd->connect.medium,
        candidate, &old_medium);

    if (status != LIB_STATUS_OK) {
        lib_storage_medium_destroy(&candidate);
        return status;
    }
    ibmpc_machine_media_hdd_clear_records(hdd);
    hdd->connect.raw_byte_count = raw_byte_count;
    hdd->connect.virtual_byte_count = virtual_byte_count;
    hdd->connect.geometry_cylinders = 0u;
    hdd->connect.geometry_heads = 16u;
    hdd->connect.geometry_sectors_per_track = 63u;
    hdd->data.ncyl = cylinders;
    hdd->data.nhead = hdd->connect.geometry_heads;
    hdd->data.nsector = hdd->connect.geometry_sectors_per_track;
    hdd->data.nbyte = 512u;
    hdd->connect.flagReadOnly = readonly;
    hdd->connect.flagDiskExist = LIB_TRUE;
    ++hdd->connect.media_generation;
    return lib_storage_medium_destroy(&old_medium);
}

void ibmpc_machine_media_hdd_initialize(ibmpc_machine_media_hdd *hdd) {
    if (hdd == LIB_NULL) return;
    lib_memory_set((void *)hdd, 0u, sizeof(*hdd));
    hdd->connect.geometry_heads = 16u;
    hdd->connect.geometry_sectors_per_track = 63u;
    hdd->data.nhead = hdd->connect.geometry_heads;
    hdd->data.nsector = hdd->connect.geometry_sectors_per_track;
    hdd->data.nbyte = 512u;
}
void ibmpc_machine_media_hdd_reset(ibmpc_machine_media_hdd *hdd) {
    if (hdd == LIB_NULL) return;
    lib_memory_set((void *)&hdd->data, 0u, sizeof(hdd->data));
    hdd->data.nhead = hdd->connect.geometry_heads;
    hdd->data.nsector = hdd->connect.geometry_sectors_per_track;
    hdd->data.nbyte = 512u;
    hdd->data.ncyl = hdd->connect.geometry_cylinders;
    if (hdd->data.ncyl == 0u && hdd->connect.virtual_byte_count != 0u) {
        hdd->data.ncyl = (lib_u32)((hdd->connect.virtual_byte_count / 512u +
            (16u * 63u) - 1u) / (16u * 63u));
    }
}
void ibmpc_machine_media_hdd_finalize(ibmpc_machine_media_hdd *hdd) {
    if (hdd != LIB_NULL) lib_storage_medium_destroy(&hdd->connect.medium);
    if (hdd != LIB_NULL) {
        ibmpc_machine_media_hdd_clear_records(hdd);
        hdd->connect.raw_byte_count = 0u;
        hdd->connect.virtual_byte_count = 0u;
    }
}

lib_status ibmpc_machine_media_hdd_create(ibmpc_machine_media_hdd *hdd, lib_u16 cylinders)
{
    const lib_size bytes_per_cylinder = 16u * 63u * 512u;
    lib_size byte_count;
    lib_storage_medium *candidate = LIB_NULL;
    lib_status status;

    if (hdd == LIB_NULL || cylinders == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    if (cylinders > LIB_SIZE_MAX / bytes_per_cylinder)
        return LIB_STATUS_LIMIT_EXCEEDED;
    byte_count = (lib_size)cylinders * bytes_per_cylinder;
    status = ibmpc_machine_media_hdd_allocate_candidate(byte_count, &candidate);
    if (status != LIB_STATUS_OK) return status;
    return ibmpc_machine_media_hdd_install_medium(hdd, candidate, byte_count,
        byte_count, cylinders, LIB_FALSE);
}
lib_status ibmpc_machine_media_hdd_replace_bytes(ibmpc_machine_media_hdd *hdd, const void *bytes,
    lib_size raw_byte_count)
{
    lib_size virtual_byte_count;
    lib_u32 cylinders;
    lib_storage_medium *candidate = LIB_NULL;
    lib_status status;

    if (hdd == LIB_NULL || (raw_byte_count != 0u && bytes == LIB_NULL))
        return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_media_hdd_capacity_from_raw(raw_byte_count, &virtual_byte_count,
        &cylinders);
    if (status != LIB_STATUS_OK) return status;
    status = ibmpc_machine_media_hdd_allocate_candidate(virtual_byte_count, &candidate);
    if (status != LIB_STATUS_OK) return status;
    if (raw_byte_count != 0u) {
        status = lib_storage_medium_write_at(candidate, 0u, bytes, raw_byte_count);
        if (status != LIB_STATUS_OK) {
            lib_storage_medium_destroy(&candidate);
            return status;
        }
    }
    return ibmpc_machine_media_hdd_install_medium(hdd, candidate, raw_byte_count,
        virtual_byte_count, cylinders, LIB_FALSE);
}
lib_status ibmpc_machine_media_hdd_insert(ibmpc_machine_media_hdd *hdd, const char *file_name,
    lib_storage_medium_mode mode)
{
    lib_size raw_byte_count;
    lib_size virtual_byte_count;
    lib_u32 cylinders;
    lib_storage_medium *candidate = LIB_NULL;
    lib_status status;

    if (hdd == LIB_NULL || file_name == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_open(file_name, mode, &candidate);
    if (status != LIB_STATUS_OK) return status;
    raw_byte_count = lib_storage_medium_byte_count(candidate);
    status = ibmpc_machine_media_hdd_capacity_from_raw(raw_byte_count, &virtual_byte_count,
        &cylinders);
    if (status == LIB_STATUS_OK &&
        (raw_byte_count == 0u || raw_byte_count != virtual_byte_count))
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status != LIB_STATUS_OK) {
        lib_storage_medium_destroy(&candidate);
        return status;
    }
    return ibmpc_machine_media_hdd_install_medium(hdd, candidate, raw_byte_count,
        virtual_byte_count, cylinders, mode == LIB_STORAGE_MEDIUM_READONLY);
}
lib_status ibmpc_machine_media_hdd_remove(ibmpc_machine_media_hdd *hdd) {
    lib_status status;

    if (hdd == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = lib_storage_medium_destroy(&hdd->connect.medium);
    ibmpc_machine_media_hdd_clear_records(hdd);
    hdd->connect.flagDiskExist = LIB_FALSE;
    hdd->connect.flagReadOnly = LIB_FALSE;
    hdd->connect.raw_byte_count = 0u;
    hdd->connect.virtual_byte_count = 0u;
    hdd->connect.geometry_cylinders = 0u;
    ++hdd->connect.media_generation;
    return status;
}

lib_status ibmpc_machine_media_hdd_set_geometry(ibmpc_machine_media_hdd *hdd, lib_u32 cylinders,
    lib_u16 heads, lib_u16 sectors_per_track)
{
    lib_u64 expected_bytes;

    if (hdd == LIB_NULL || !hdd->connect.flagDiskExist || cylinders == 0u || heads == 0u ||
        sectors_per_track == 0u) return LIB_STATUS_INVALID_ARGUMENT;
    expected_bytes = (lib_u64)heads * sectors_per_track * 512u;
    if (cylinders > hdd->connect.virtual_byte_count / expected_bytes)
        return LIB_STATUS_INVALID_ARGUMENT;
    expected_bytes *= cylinders;
    if (expected_bytes != hdd->connect.virtual_byte_count) return LIB_STATUS_INVALID_ARGUMENT;
    hdd->connect.geometry_cylinders = cylinders;
    hdd->connect.geometry_heads = heads;
    hdd->connect.geometry_sectors_per_track = sectors_per_track;
    hdd->data.ncyl = cylinders;
    hdd->data.nhead = heads;
    hdd->data.nsector = sectors_per_track;
    hdd->data.nbyte = 512u;
    return LIB_STATUS_OK;
}
