#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"

#include "nxvm-hardware/board-base/media_interface.h"

typedef struct nxvm_hardware_test_board_base_media_fixture {
    lib_u8 bytes[2048];
    nxvm_hardware_board_base_media_address_mark marks[4];
    lib_u64 generation;
    lib_u32 flush_count;
    lib_u8 present;
    lib_u8 read_only;
    nxvm_hardware_board_base_media_result forced_read_result;
    lib_u32 bytes_per_sector;
    lib_u32 reads;
    lib_u32 writes;
    lib_u32 fail_query_after;
} nxvm_hardware_test_board_base_media_fixture;

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_query(void *context,
    nxvm_hardware_board_base_media_info *out_info)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || out_info == LIB_NULL) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    if (fixture->fail_query_after != 0u && --fixture->fail_query_after == 0u)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    out_info->generation = fixture->generation;
    out_info->capabilities = NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FLUSHABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE |
        NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_ADDRESS_MARKS;
    if (fixture->read_only) out_info->capabilities |= NXVM_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_READ_ONLY;
    out_info->present = fixture->present;
    out_info->geometry.logical_sector_count = 4u;
    out_info->geometry.bytes_per_sector = fixture->bytes_per_sector != 0u ?
        fixture->bytes_per_sector : 4u;
    out_info->geometry.cylinders = 1u;
    out_info->geometry.heads = 1u;
    out_info->geometry.sectors_per_track = 4u;
    return fixture->present ? NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK : NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    ++fixture->reads;
    if (fixture->forced_read_result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        if (buffer != LIB_NULL && byte_count != 0u) ((lib_u8 *)buffer)[0] = 0xedu;
        return fixture->forced_read_result;
    }
    if (offset > sizeof(fixture->bytes) || byte_count > sizeof(fixture->bytes) - offset)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(buffer, fixture->bytes + offset, byte_count);
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_write(void *context,
    lib_u64 offset, const void *buffer, lib_u32 byte_count)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fixture->read_only) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    ++fixture->writes;
    if (offset > sizeof(fixture->bytes) || byte_count > sizeof(fixture->bytes) - offset)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_copy(fixture->bytes + offset, buffer, byte_count);
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_format(void *context,
    lib_u64 logical_sector, lib_u32 sector_count, lib_u8 fill)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;
    lib_u64 offset = logical_sector * 4u;
    lib_u32 bytes = sector_count * 4u;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fixture->read_only) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (logical_sector >= 4u || sector_count > 4u - logical_sector)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    lib_memory_set(fixture->bytes + offset, fill, bytes);
    ++fixture->generation;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_flush(void *context)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    ++fixture->flush_count;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_get_address_mark(
    void *context, lib_u64 logical_sector,
    nxvm_hardware_board_base_media_address_mark *out_mark)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (out_mark == LIB_NULL || logical_sector >= 4u)
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    *out_mark = fixture->marks[logical_sector];
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_set_address_mark(
    void *context, lib_u64 logical_sector,
    nxvm_hardware_board_base_media_address_mark mark)
{
    nxvm_hardware_test_board_base_media_fixture *fixture = (nxvm_hardware_test_board_base_media_fixture *)context;

    if (fixture == LIB_NULL || !fixture->present) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT;
    if (fixture->read_only) return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY;
    if (logical_sector >= 4u || (mark != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA &&
        mark != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA))
        return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    fixture->marks[logical_sector] = mark;
    ++fixture->generation;
    return NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static nxvm_hardware_board_base_media_result nxvm_hardware_test_board_base_media_fixture_get_invalid_address_mark(
    void *context, lib_u64 logical_sector,
    nxvm_hardware_board_base_media_address_mark *out_mark)
{
    nxvm_hardware_board_base_media_result result = nxvm_hardware_test_board_base_media_fixture_get_address_mark(
        context, logical_sector, out_mark);

    if (result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        *out_mark = (nxvm_hardware_board_base_media_address_mark)2;
    }
    return result;
}

static lib_i32 nxvm_hardware_test_board_base_media_record_fallback(void)
{
    static const nxvm_hardware_board_base_media_provider provider = {
        .query = nxvm_hardware_test_board_base_media_fixture_query,
        .read_bytes = nxvm_hardware_test_board_base_media_fixture_read,
        .write_bytes = nxvm_hardware_test_board_base_media_fixture_write,
    };
    nxvm_hardware_test_board_base_media_fixture fixture = {.present = LIB_TRUE, .bytes_per_sector = 512u};
    nxvm_hardware_board_base_media_registry *registry = LIB_NULL;
    nxvm_hardware_board_base_media_record record = {.data = {0xabu}, .ecc = {1u, 2u, 3u, 4u},
        .ecc_present = LIB_TRUE};
    const nxvm_hardware_board_base_media_record saved = record;
    nxvm_hardware_board_base_media_result result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    lib_i32 failed = 0;

    fixture.bytes[512] = 0x5au;
    if (nxvm_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK) return 1;
    if (nxvm_hardware_board_base_media_registry_bind(registry, 1u, &fixture, &provider) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_write_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_UNSUPPORTED ||
        fixture.writes != 0u || fixture.bytes[512] != 0x5au)) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_read_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        fixture.reads != 1u || record.data[0] != 0x5au || record.ecc_present ||
        record.ecc[0] != 0u || record.ecc[3] != 0u)) failed = 1;
    record.data[0] = 0x6bu;
    if (!failed && (nxvm_hardware_board_base_media_write_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        fixture.writes != 1u || fixture.bytes[512] != 0x6bu || fixture.bytes[0] != 0u))
        failed = 1;
    record = saved;
    fixture.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT;
    if (!failed && (nxvm_hardware_board_base_media_read_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT ||
        fixture.reads != 2u || !record.ecc_present ||
        lib_memory_compare(record.data, saved.data, sizeof(record.data)) != 0 ||
        lib_memory_compare(record.ecc, saved.ecc, sizeof(record.ecc)) != 0))
        failed = 1;
    fixture.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
    if (!failed && (nxvm_hardware_board_base_media_read_record(registry, 1u, 4u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE ||
        fixture.reads != 2u || !record.ecc_present ||
        lib_memory_compare(record.data, saved.data, sizeof(record.data)) != 0 ||
        lib_memory_compare(record.ecc, saved.ecc, sizeof(record.ecc)) != 0))
        failed = 1;
    fixture.read_only = LIB_TRUE;
    record.ecc_present = LIB_FALSE;
    if (!failed && (nxvm_hardware_board_base_media_write_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY ||
        fixture.writes != 1u || fixture.bytes[512] != 0x6bu)) failed = 1;
    fixture.present = LIB_FALSE;
    record = saved;
    if (!failed && (nxvm_hardware_board_base_media_read_record(registry, 1u, 1u, &record,
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT ||
        fixture.reads != 2u || !record.ecc_present ||
        lib_memory_compare(record.data, saved.data, sizeof(record.data)) != 0 ||
        lib_memory_compare(record.ecc, saved.ecc, sizeof(record.ecc)) != 0))
        failed = 1;
    nxvm_hardware_board_base_media_registry_destroy(registry);
    return failed;
}

static lib_bool nxvm_hardware_test_board_base_media_marks(const nxvm_hardware_board_base_media_registry *registry,
    nxvm_hardware_test_board_base_media_fixture *first)
{
    nxvm_hardware_board_base_media_address_mark mark = NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA;
    nxvm_hardware_board_base_media_result result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;

    first->fail_query_after = 2u;
    if (nxvm_hardware_board_base_media_set_address_mark(registry, 1u, 1u,
            NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT ||
        first->marks[1] != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA) return LIB_FALSE;
    if (nxvm_hardware_board_base_media_get_address_mark(registry, 1u, 1u,
            &mark, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        mark != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA ||
        nxvm_hardware_board_base_media_set_address_mark(registry, 1u, 1u,
            NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || first->generation != 8u ||
        nxvm_hardware_board_base_media_get_address_mark(registry, 1u, 1u,
            &mark, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        mark != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA ||
        nxvm_hardware_board_base_media_get_address_mark(registry, 3u, 0u,
            &mark, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_UNSUPPORTED ||
        mark != NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA ||
        nxvm_hardware_board_base_media_get_address_mark(registry, 4u, 0u,
            &mark, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT) return LIB_FALSE;
    return mark == NXVM_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA;
}

lib_i32 main(void)
{
    static const nxvm_hardware_board_base_media_provider provider = {
        .query = nxvm_hardware_test_board_base_media_fixture_query,
        .read_bytes = nxvm_hardware_test_board_base_media_fixture_read,
        .write_bytes = nxvm_hardware_test_board_base_media_fixture_write,
        .format_sectors = nxvm_hardware_test_board_base_media_fixture_format,
        .flush = nxvm_hardware_test_board_base_media_fixture_flush,
        .get_address_mark = nxvm_hardware_test_board_base_media_fixture_get_address_mark,
        .set_address_mark = nxvm_hardware_test_board_base_media_fixture_set_address_mark,
    };
    static const nxvm_hardware_board_base_media_provider unsupported_provider = {
        .query = nxvm_hardware_test_board_base_media_fixture_query,
        .read_bytes = nxvm_hardware_test_board_base_media_fixture_read,
        .write_bytes = nxvm_hardware_test_board_base_media_fixture_write,
        .format_sectors = nxvm_hardware_test_board_base_media_fixture_format,
        .flush = nxvm_hardware_test_board_base_media_fixture_flush,
    };
    static const nxvm_hardware_board_base_media_provider invalid_provider = {
        .query = nxvm_hardware_test_board_base_media_fixture_query,
        .read_bytes = nxvm_hardware_test_board_base_media_fixture_read,
        .write_bytes = nxvm_hardware_test_board_base_media_fixture_write,
        .format_sectors = nxvm_hardware_test_board_base_media_fixture_format,
        .flush = nxvm_hardware_test_board_base_media_fixture_flush,
        .get_address_mark = nxvm_hardware_test_board_base_media_fixture_get_invalid_address_mark,
        .set_address_mark = nxvm_hardware_test_board_base_media_fixture_set_address_mark,
    };
    nxvm_hardware_board_base_media_registry *registry = LIB_NULL;
    nxvm_hardware_test_board_base_media_fixture first = {.generation = 7u, .present = LIB_TRUE};
    nxvm_hardware_test_board_base_media_fixture second = {.generation = 3u};
    nxvm_hardware_test_board_base_media_fixture unsupported = {.generation = 4u, .present = LIB_TRUE};
    nxvm_hardware_test_board_base_media_fixture invalid = {.generation = 5u, .present = LIB_TRUE};
    nxvm_hardware_board_base_media_info info;
    nxvm_hardware_board_base_media_result result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    lib_u8 bytes[4] = {1u, 2u, 3u, 4u};
    lib_u8 readback[4] = {0};
    nxvm_hardware_board_base_media_record record = {.data = {0xabu}, .ecc_present = LIB_TRUE};
    lib_i32 failed = 0;

    if (nxvm_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_query(registry, 1u, &info, &result) !=
            LIB_STATUS_INVALID_STATE ||
        nxvm_hardware_board_base_media_registry_bind(registry, 1u, &first, &provider) !=
            LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 2u, &second, &provider) !=
            LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 3u, &unsupported, &unsupported_provider) !=
            LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 4u, &invalid, &invalid_provider) !=
            LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 1u, &first, &provider) !=
            LIB_STATUS_INVALID_ARGUMENT ||
        nxvm_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK ||
        nxvm_hardware_board_base_media_registry_bind(registry, 3u, &first, &provider) !=
            LIB_STATUS_INVALID_STATE) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_query(registry, 1u, &info, &result) !=
            LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        info.generation != 7u || !info.present || info.geometry.bytes_per_sector != 4u ||
        nxvm_hardware_board_base_media_query(registry, 2u, &info, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT)) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_read_record(registry, 1u, 0u,
            &record, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE ||
        record.data[0] != 0xabu || !record.ecc_present ||
        nxvm_hardware_board_base_media_write_record(registry, 1u, 0u,
            &record, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE || first.bytes[0] != 0u))
        failed = 1;
    if (!failed && !nxvm_hardware_test_board_base_media_marks(registry, &first)) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_write_sectors(registry, 1u, 1u, 1u,
            bytes, &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        nxvm_hardware_board_base_media_read_bytes(registry, 1u, 4u, readback, sizeof(readback),
            &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        lib_memory_compare(bytes, readback, sizeof(bytes)) != 0)) failed = 1;
    if (!failed && (nxvm_hardware_board_base_media_format_sectors(registry, 1u, 1u, 1u,
            0xa5u, &result) != LIB_STATUS_OK || result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        first.generation != 9u || first.bytes[4] != 0xa5u ||
        nxvm_hardware_board_base_media_flush(registry, 1u, &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || first.flush_count != 1u)) failed = 1;
    first.read_only = LIB_TRUE;
    if (!failed && (nxvm_hardware_board_base_media_write_bytes(registry, 1u, 0u, bytes,
            sizeof(bytes), &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY ||
        nxvm_hardware_board_base_media_read_sectors(registry, 1u, 4u, 1u, readback,
            &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE)) failed = 1;
    first.read_only = LIB_FALSE;
    first.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT;
    if (!failed && (nxvm_hardware_board_base_media_read_bytes(registry, 1u, 0u, readback,
            sizeof(readback), &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_TRANSIENT)) failed = 1;
    first.forced_read_result = NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    if (!failed && (nxvm_hardware_board_base_media_read_bytes(registry, 1u, 0u, readback,
            sizeof(readback), &result) != LIB_STATUS_OK ||
        result != NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT)) failed = 1;
    nxvm_hardware_board_base_media_registry_destroy(registry);
    failed |= nxvm_hardware_test_board_base_media_record_fallback();
    if (failed) return 1;
    lib_c_printf("MEDIA-PROVIDER:OK\n");
    lib_c_printf("MEDIA-ADDRESS-MARK:OK\n");
    return 0;
}
