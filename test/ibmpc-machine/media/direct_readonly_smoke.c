#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "ibmpc-machine/media/fdd.h"
#include "ibmpc-machine/media/hdd.h"
#include "file_fixture.h"

static const char ibmpc_machine_test_media_direct_fdd_path[] = "vm_media_direct_fdd.img";
static const char ibmpc_machine_test_media_direct_hdd_path[] = "vm_media_direct_hdd.img";

lib_i32 main(void)
{
    ibmpc_machine_media_fdd fdd;
    ibmpc_machine_media_hdd hdd;
    const ibmpc_hardware_board_base_media_provider *floppy = ibmpc_machine_media_fdd_media_provider();
    const ibmpc_hardware_board_base_media_provider *fixed = ibmpc_machine_media_hdd_media_provider();
    static const lib_u8 fdd_bytes[IBMPC_MACHINE_TEST_MEDIA_FDD_BYTES] = {0xa5u};
    const lib_u8 hdd_bytes[512] = {0x5au};
    lib_u8 direct_value = 0x3cu;
    lib_u8 byte = 0u;
    lib_i32 failed = 1;

    if (ibmpc_machine_media_fdd_initialize_with_geometry(&fdd,
            &ibmpc_machine_test_media_fdd_geometry) != LIB_STATUS_OK) return 1;
    ibmpc_machine_media_hdd_initialize(&hdd);
    if (lib_storage_file_write_all(ibmpc_machine_test_media_direct_fdd_path,
            fdd_bytes, sizeof(fdd_bytes)) != LIB_STATUS_OK ||
        lib_storage_file_write_all(ibmpc_machine_test_media_direct_hdd_path,
            hdd_bytes, sizeof(hdd_bytes)) != LIB_STATUS_OK) goto cleanup;
    if (ibmpc_machine_media_fdd_insert_for(&fdd, ibmpc_machine_test_media_direct_fdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        !fdd.connect.flagReadOnly || floppy->read_bytes(&fdd, 0u,
            &byte, 1u) != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || byte != 0xa5u ||
        floppy->write_bytes(&fdd, 0u, &byte, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY ||
        ibmpc_machine_media_hdd_insert(&hdd, ibmpc_machine_test_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        !hdd.connect.flagReadOnly || fixed->write_bytes(&hdd,
            0u, &byte, 1u) != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_READ_ONLY ||
        fixed->read_bytes(&hdd, 0u, &byte, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK || byte != 0x5au) goto cleanup;
    /* Failed candidates preserve the installed medium and its protection. */
    if (ibmpc_machine_media_fdd_replace_bytes(&fdd, hdd_bytes,
            sizeof(hdd_bytes)) != LIB_STATUS_INVALID_ARGUMENT ||
        !fdd.connect.flagReadOnly ||
        ibmpc_machine_media_hdd_replace_bytes(&hdd, LIB_NULL, 1u) != LIB_STATUS_INVALID_ARGUMENT ||
        !hdd.connect.flagReadOnly ||
        ibmpc_machine_media_fdd_insert_for(&fdd, "missing-medium.img",
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_IO_ERROR ||
        !fdd.connect.flagReadOnly) goto cleanup;
    /* Install commits protection as well as bytes; no eject is needed. */
    if (ibmpc_machine_media_fdd_replace_bytes(&fdd, fdd_bytes,
            sizeof(fdd_bytes)) != LIB_STATUS_OK ||
        fdd.connect.flagReadOnly ||
        floppy->write_bytes(&fdd, 0u, &direct_value, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_machine_media_hdd_replace_bytes(&hdd, hdd_bytes, sizeof(hdd_bytes)) != LIB_STATUS_OK ||
        hdd.connect.flagReadOnly ||
        fixed->write_bytes(&hdd, 0u, &direct_value, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) goto cleanup;
    if (ibmpc_machine_media_hdd_insert(&hdd, ibmpc_machine_test_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_set_geometry(&hdd, 1u, 1u, 1u) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_create(&hdd, 1u) != LIB_STATUS_OK ||
        hdd.connect.flagReadOnly ||
        hdd.data.nhead != 16u || hdd.data.nsector != 63u ||
        fixed->write_bytes(&hdd, 0u, &direct_value, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) goto cleanup;
#if !LIB_UPTR_IS_64_BIT
    if (ibmpc_machine_media_hdd_create(&hdd, 8323u) != LIB_STATUS_LIMIT_EXCEEDED ||
        ibmpc_machine_media_hdd_image_size(&hdd) != 16u * 63u * 512u) goto cleanup;
#endif
    if (ibmpc_machine_media_fdd_remove_for(&fdd) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_remove(&hdd) != LIB_STATUS_OK) goto cleanup;
    if (ibmpc_machine_media_fdd_insert_for(&fdd, ibmpc_machine_test_media_direct_fdd_path,
            LIB_STORAGE_MEDIUM_DIRECT) != LIB_STATUS_OK ||
        floppy->write_bytes(&fdd, 0u, &direct_value, 1u) !=
            IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_machine_media_hdd_insert(&hdd, ibmpc_machine_test_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_DIRECT) != LIB_STATUS_OK ||
        fixed->write_bytes(&hdd, 0u, &direct_value,
            1u) != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        ibmpc_machine_media_fdd_remove_for(&fdd) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_remove(&hdd) != LIB_STATUS_OK ||
        !ibmpc_machine_test_media_first_byte_matches(ibmpc_machine_test_media_direct_fdd_path, direct_value) ||
        !ibmpc_machine_test_media_first_byte_matches(ibmpc_machine_test_media_direct_hdd_path, direct_value)) goto cleanup;
    /* Extreme geometry must not wrap to the empty medium's zero capacity. */
    if (ibmpc_machine_media_hdd_replace_bytes(&hdd, LIB_NULL, 0u) != LIB_STATUS_OK ||
        ibmpc_machine_media_hdd_set_geometry(&hdd, 0x80000000u, 0x8000u, 0x8000u) !=
            LIB_STATUS_INVALID_ARGUMENT) goto cleanup;
    failed = 0;

cleanup:
    ibmpc_machine_media_fdd_finalize(&fdd);
    ibmpc_machine_media_hdd_finalize(&hdd);
    (void)lib_c_remove(ibmpc_machine_test_media_direct_fdd_path);
    (void)lib_c_remove(ibmpc_machine_test_media_direct_hdd_path);
    if (failed) return 1;
    lib_c_printf("MEDIA-DIRECT-READONLY:OK\n");
    return 0;
}
