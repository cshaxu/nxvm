#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-machine/media/fdd.h"
#include "ibmpc-machine/media/hdd_interface.h"
#include "ibmpc-machine/media/hdd.h"
#include "lib/storage/file_interface.h"

static const char ibmpc_machine_test_media_fdd_path[] = "vm-media-overlay-fdd.img";
static const char ibmpc_machine_test_media_hdd_path[] = "vm-media-overlay-hdd.img";
static const ibmpc_hardware_board_base_media_geometry ibmpc_machine_test_media_fdd_geometry = {
    2880u, 512u, 80u, 2u, 18u
};

static lib_i32 ibmpc_machine_test_media_write_file(const char *path, const void *bytes,
    lib_size count)
{
    lib_storage_file_writer *writer = LIB_NULL;
    lib_i32 failed = lib_storage_file_writer_open(path,
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) != LIB_STATUS_OK ||
        (count != 0u && lib_storage_file_writer_write(writer, bytes, count) !=
            LIB_STATUS_OK);

    if (writer != LIB_NULL && lib_storage_file_writer_close(&writer) !=
            LIB_STATUS_OK) failed = LIB_TRUE;
    return failed;
}

static lib_i32 ibmpc_machine_test_media_read_first(const char *path, lib_u8 expected)
{
    lib_storage_file_reader *reader = LIB_NULL;
    lib_u8 value = 0u;
    lib_i32 failed = lib_storage_file_reader_open(path, &reader) != LIB_STATUS_OK ||
        lib_storage_file_reader_read(reader, 1u, &value) != LIB_STATUS_OK ||
        value != expected;

    if (reader != LIB_NULL && lib_storage_file_reader_close(&reader) !=
            LIB_STATUS_OK) failed = LIB_TRUE;
    return failed;
}

static lib_i32 ibmpc_machine_test_media_fdd_marks_survive_reset(ibmpc_machine_media_fdd *fdd,
    const ibmpc_hardware_board_base_media_registry *registry)
{
    ibmpc_hardware_board_base_media_info before = {0}, after = {0};
    ibmpc_hardware_board_base_media_address_mark mark;
    ibmpc_hardware_board_base_media_result result;
    lib_u8 byte = 0u;

    if (ibmpc_hardware_board_base_media_query(registry, 1u, &before, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_set_address_mark(registry, 1u, 0u,
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return LIB_TRUE;
    ibmpc_machine_media_fdd_reset(fdd);
    if (ibmpc_hardware_board_base_media_query(registry, 1u, &after, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || after.generation != before.generation ||
        ibmpc_hardware_board_base_media_get_address_mark(registry, 1u, 0u, &mark, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA ||
        ibmpc_hardware_board_base_media_read_bytes(registry, 1u, 0u, &byte, 1u, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || byte != 0x11u) return LIB_TRUE;
    /* A rejected replacement cannot erase the installed record metadata. */
    if (ibmpc_machine_media_fdd_insert_for(fdd, ibmpc_machine_test_media_hdd_path,
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_board_base_media_get_address_mark(registry, 1u, 0u, &mark, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DELETED_DATA)
        return LIB_TRUE;
    if (ibmpc_machine_media_fdd_insert_for(fdd, ibmpc_machine_test_media_fdd_path,
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_query(registry, 1u, &after, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || after.generation != before.generation + 1u ||
        ibmpc_hardware_board_base_media_get_address_mark(registry, 1u, 0u, &mark, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || mark != IBMPC_HARDWARE_BOARD_BASE_MEDIA_ADDRESS_MARK_DATA)
        return LIB_TRUE;
    return LIB_FALSE;
}

static lib_bool ibmpc_machine_test_media_hdd_record_lifetime(ibmpc_machine_media_hdd *hdd,
    const ibmpc_hardware_board_base_media_registry *registry)
{
    ibmpc_hardware_board_base_media_record record = {0}, observed = {0};
    ibmpc_hardware_board_base_media_result result;
    const lib_u8 ecc[] = {0x13u, 0x57u, 0x9bu, 0xdfu};
    lib_u8 byte = 0x31u;
    static const lib_u8 replacement[1024] = {0x22u};

    if (ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        observed.ecc_present || observed.data[0] != 0x22u) return LIB_TRUE;
    record.data[0] = 0x42u;
    record.ecc_present = LIB_TRUE;
    lib_memory_copy(record.ecc, ecc, sizeof(ecc));
    if (ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &record, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK)
        return LIB_TRUE;
    ibmpc_machine_media_hdd_reset(hdd);
    if (ibmpc_machine_media_hdd_insert(hdd, "missing-hdd-record-image.img",
            LIB_STORAGE_MEDIUM_OVERLAY) == LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        !observed.ecc_present || observed.data[0] != 0x42u ||
        lib_memory_compare(observed.ecc, ecc, sizeof(ecc)) != 0)
        return LIB_TRUE;
    /* Partial byte writes and format cannot retain ECC for changed payload. */
    if (ibmpc_hardware_board_base_media_write_bytes(registry, 2u, 7u, &byte, 1u, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        observed.ecc_present || observed.data[7] != byte ||
        ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &record, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_format_sectors(registry, 2u, 0u, 1u, 0x11u, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        observed.ecc_present || observed.data[0] != 0x11u)
        return LIB_TRUE;
    if (ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &record, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_machine_media_hdd_replace_bytes(hdd, replacement, sizeof(replacement)) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        observed.ecc_present || observed.data[0] != 0x22u)
        return LIB_TRUE;
    /* A failed read never publishes a partial or stale record. */
    observed.data[0] = 0xabu;
    observed.ecc_present = LIB_TRUE;
    if (ibmpc_hardware_board_base_media_read_record(registry, 2u, 2u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE ||
        observed.data[0] != 0xabu || !observed.ecc_present ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT ||
        observed.data[0] != 0xabu || !observed.ecc_present)
        return LIB_TRUE;
    if (ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &record, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        observed.ecc_present || observed.data[0] != 0x22u ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_STATUS_OK)
        return LIB_TRUE;
    /* Direct stores payload in the file, but ECC still belongs to the lease. */
    record.data[0] = 0x22u;
    if (ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path,
            LIB_STORAGE_MEDIUM_DIRECT) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &record, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        !observed.ecc_present || lib_memory_compare(observed.ecc, ecc, sizeof(ecc)) != 0 ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path,
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) !=
            LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || observed.ecc_present)
        return LIB_TRUE;
    return LIB_FALSE;
}

static lib_bool ibmpc_machine_test_media_hdd_track_lifetime(ibmpc_machine_media_hdd *hdd,
    const ibmpc_hardware_board_base_media_registry *registry)
{
    ibmpc_hardware_board_base_media_track track = {.sector_count = 2u, .ids = {1u, 0u},
        .bad = {LIB_FALSE, LIB_TRUE}};
    ibmpc_hardware_board_base_media_record observed = {.data = {0xabu}};
    const ibmpc_hardware_board_base_media_record tagged = {.data = {0x77u},
        .ecc = {0x12u, 0x34u, 0x56u, 0x78u}, .ecc_present = LIB_TRUE};
    ibmpc_hardware_board_base_media_result result;
    lib_u8 byte = 0x55u;

    if (ibmpc_hardware_board_base_media_write_record(registry, 2u, 1u, &tagged, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 1u, &observed, &result) != LIB_STATUS_OK ||
        !observed.ecc_present || observed.data[0] != 0x77u) return LIB_TRUE;
    observed.data[0] = 0xabu;
    if (ibmpc_hardware_board_base_media_format_track(registry, 2u, &track, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || hdd->connect.tracks == LIB_NULL ||
        hdd->connect.tracks->format.ids[0] != 1u ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK || observed.data[0] != 0xabu ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 1u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || observed.ecc_present ||
        observed.data[0] != 0x77u) return LIB_TRUE;
    ibmpc_machine_media_hdd_reset(hdd);
    if (ibmpc_hardware_board_base_media_write_bytes(registry, 2u, 0u, &byte, 1u, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK ||
        ibmpc_hardware_board_base_media_write_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK) return LIB_TRUE;
    track.ids[1] = 1u;
    if (ibmpc_hardware_board_base_media_format_track(registry, 2u, &track, &result) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK) return LIB_TRUE;
    track.ids[1] = 0u;
    track.first_sector = 2u;
    if (ibmpc_hardware_board_base_media_format_track(registry, 2u, &track, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE) return LIB_TRUE;
    track.first_sector = 0u;
    if (ibmpc_machine_media_hdd_insert(hdd, "missing-track-replacement.img",
            LIB_STORAGE_MEDIUM_OVERLAY) == LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_BAD_TRACK) return LIB_TRUE;
    track.bad[1] = LIB_FALSE;
    track.fill_payload = LIB_TRUE;
    track.fill = 0x66u;
    if (ibmpc_hardware_board_base_media_format_track(registry, 2u, &track, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || observed.data[0] != 0x66u || observed.ecc_present ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_STATUS_OK || hdd->connect.tracks != LIB_NULL ||
        ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path, LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_format_track(registry, 2u, &track, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY || hdd->connect.tracks != LIB_NULL ||
        ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path, LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_OK ||
        hdd->connect.tracks != LIB_NULL ||
        ibmpc_hardware_board_base_media_read_record(registry, 2u, 0u, &observed, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || observed.data[0] != 0x22u)
        return LIB_TRUE;
    return LIB_FALSE;
}

lib_i32 main(void)
{
    static lib_u8 fdd_bytes[80u * 2u * 18u * 512u];
    static lib_u8 hdd_bytes[1024u];
    ibmpc_machine_media_fdd *fdd = LIB_NULL;
    ibmpc_machine_media_hdd *hdd = LIB_NULL;
    ibmpc_hardware_board_base_media_registry *registry = LIB_NULL;
    ibmpc_hardware_board_base_media_info hdd_info = {0};
    ibmpc_hardware_board_base_media_result result;
    lib_u8 value = 0x5au;
    lib_i32 failed = LIB_FALSE;

    fdd_bytes[0] = 0x11u;
    hdd_bytes[0] = 0x22u;
    if (ibmpc_machine_test_media_write_file(ibmpc_machine_test_media_fdd_path, fdd_bytes, sizeof(fdd_bytes)) ||
        ibmpc_machine_test_media_write_file(ibmpc_machine_test_media_hdd_path, hdd_bytes, sizeof(hdd_bytes))) failed = LIB_TRUE;
    /* Rejected construction never publishes an object; destroy accepts empty slots. */
    ibmpc_machine_media_fdd_destroy(&fdd);
    ibmpc_machine_media_hdd_destroy(&hdd);
    if (ibmpc_machine_media_fdd_allocate(LIB_NULL, &fdd) != LIB_STATUS_INVALID_ARGUMENT ||
        fdd != LIB_NULL || ibmpc_machine_media_hdd_allocate(LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT)
        return 1;
    if (ibmpc_machine_media_fdd_allocate(&ibmpc_machine_test_media_fdd_geometry, &fdd) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_allocate(&hdd) != LIB_STATUS_OK) {
        ibmpc_machine_media_fdd_destroy(&fdd);
        ibmpc_machine_media_hdd_destroy(&hdd);
        return 1;
    }
    {
        ibmpc_machine_media_fdd *identity = fdd;
        ibmpc_machine_media_hdd *disk_identity = hdd;
        if (ibmpc_machine_media_fdd_allocate(&ibmpc_machine_test_media_fdd_geometry, &fdd) !=
                LIB_STATUS_INVALID_ARGUMENT || fdd != identity ||
            ibmpc_machine_media_hdd_allocate(&hdd) != LIB_STATUS_INVALID_ARGUMENT ||
            hdd != disk_identity) failed = LIB_TRUE;
    }
    if (ibmpc_machine_media_fdd_has_media(fdd)) failed = LIB_TRUE;
    ibmpc_machine_media_fdd_create_for(fdd);
    if (!ibmpc_machine_media_fdd_has_media(fdd)) failed = LIB_TRUE;
    if (!failed && (ibmpc_machine_media_fdd_remove_for(fdd) != LIB_FALSE ||
        ibmpc_machine_media_hdd_create(hdd, 0u) != LIB_TRUE ||
        ibmpc_machine_media_hdd_create(hdd, 1u) != LIB_FALSE ||
        !ibmpc_machine_media_hdd_has_media(hdd) ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_FALSE ||
        ibmpc_machine_media_fdd_insert_for(fdd, ibmpc_machine_test_media_fdd_path,
        LIB_STORAGE_MEDIUM_OVERLAY) != LIB_FALSE ||
        ibmpc_machine_media_hdd_insert(hdd, ibmpc_machine_test_media_hdd_path,
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_FALSE ||
        ibmpc_hardware_board_base_media_registry_create(&registry) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_registry_bind(registry, 1u, fdd,
            ibmpc_machine_media_fdd_media_provider()) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_registry_bind(registry, 2u, hdd,
            ibmpc_machine_media_hdd_media_provider()) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_media_registry_freeze(registry) != LIB_STATUS_OK ||
        ibmpc_machine_test_media_fdd_marks_survive_reset(fdd, registry) ||
        ibmpc_machine_test_media_hdd_record_lifetime(hdd, registry) ||
        ibmpc_machine_test_media_hdd_track_lifetime(hdd, registry) ||
        ibmpc_hardware_board_base_media_query(registry, 2u, &hdd_info, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        (hdd_info.capabilities & (IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_REMOVABLE |
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_CHANGE_DETECTABLE)) != 0u ||
        (hdd_info.capabilities & (IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE)) !=
            (IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_GEOMETRY_KNOWN |
                IBMPC_HARDWARE_BOARD_BASE_MEDIA_CAPABILITY_FORMATTABLE) ||
        ibmpc_hardware_board_base_media_write_bytes(registry, 1u, 0u, &value, 1u,
            &result) != LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_hardware_board_base_media_write_bytes(registry, 2u, 0u, &value, 1u,
            &result) != LIB_STATUS_OK || result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_machine_media_fdd_remove_for(fdd) != LIB_FALSE ||
        ibmpc_machine_media_hdd_remove(hdd) != LIB_FALSE ||
        ibmpc_machine_test_media_read_first(ibmpc_machine_test_media_fdd_path, 0x11u) ||
        ibmpc_machine_test_media_read_first(ibmpc_machine_test_media_hdd_path, 0x22u))) failed = LIB_TRUE;
    ibmpc_hardware_board_base_media_registry_destroy(registry);
    ibmpc_machine_media_fdd_destroy(&fdd);
    ibmpc_machine_media_hdd_destroy(&hdd);
    if (fdd != LIB_NULL || hdd != LIB_NULL) failed = LIB_TRUE;
    ibmpc_machine_media_fdd_destroy(&fdd);
    ibmpc_machine_media_hdd_destroy(&hdd);
    (void)lib_c_remove(ibmpc_machine_test_media_fdd_path);
    (void)lib_c_remove(ibmpc_machine_test_media_hdd_path);
    return failed;
}
