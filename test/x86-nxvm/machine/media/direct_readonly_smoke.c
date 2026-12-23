#include "lib/types/file_interface.h"
#include "lib/types/scalar_interface.h"
#include "x86-nxvm/board-base/media_interface.h"
#include "x86-nxvm/machine/media/fdd.h"
#include "x86-nxvm/machine/media/hdd.h"
#include "lib/storage/file_interface.h"

static const char vm_media_direct_fdd_path[] = "vm_media_direct_fdd.img";
static const char vm_media_direct_hdd_path[] = "vm_media_direct_hdd.img";
static lib_u8 vm_media_direct_fdd_bytes[80u * 2u * 18u * 512u];
static const x86_nxvm_board_media_geometry vm_media_direct_fdd_geometry = {
    2880u, 512u, 80u, 2u, 18u
};

static lib_i32 vm_media_direct_write(const char *path, const void *bytes,
    lib_size byte_count)
{
    lib_storage_file_writer *writer = LIB_NULL;
    lib_i32 failed = lib_storage_file_writer_open(path,
        LIB_STORAGE_FILE_WRITER_TRUNCATE, &writer) != LIB_STATUS_OK ||
        (byte_count != 0u && lib_storage_file_writer_write(writer, bytes,
            byte_count) != LIB_STATUS_OK);

    if (writer != LIB_NULL && lib_storage_file_writer_close(&writer) !=
            LIB_STATUS_OK) failed = 1;
    return failed;
}

static lib_i32 vm_media_direct_read_first(const char *path,
    lib_u8 expected)
{
    lib_storage_file_reader *reader = LIB_NULL;
    lib_u8 value = 0u;
    lib_i32 failed = lib_storage_file_reader_open(path, &reader) != LIB_STATUS_OK ||
        lib_storage_file_reader_read(reader, 1u, &value) != LIB_STATUS_OK ||
        value != expected;

    if (reader != LIB_NULL && lib_storage_file_reader_close(&reader) !=
            LIB_STATUS_OK) failed = 1;
    return failed;
}

lib_i32 main(void)
{
    t_fdd fdd;
    t_hdd hdd;
    lib_u8 hdd_bytes[512] = {0x5au};
    lib_u8 direct_value = 0x3cu;
    lib_u8 byte = 0u;
    lib_i32 failed = 0;

    vm_media_direct_fdd_bytes[0u] = 0xa5u;
    if (vm_media_direct_write(vm_media_direct_fdd_path, vm_media_direct_fdd_bytes,
            sizeof(vm_media_direct_fdd_bytes)) ||
        vm_media_direct_write(vm_media_direct_hdd_path, hdd_bytes, sizeof(hdd_bytes))) {
        return 1;
    }
    if (x86_nxvm_machine_fdd_initialize_with_geometry(&fdd,
            &vm_media_direct_fdd_geometry) != LIB_FALSE) return 1;
    x86_nxvm_machine_hdd_initialize(&hdd);
    if (x86_nxvm_machine_fdd_insert_for(&fdd, vm_media_direct_fdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_FALSE ||
        !fdd.connect.flagReadOnly || x86_nxvm_machine_fdd_media_provider()->read_bytes(&fdd, 0u,
            &byte, 1u) != X86_NXVM_BOARD_MEDIA_RESULT_OK || byte != 0xa5u ||
        x86_nxvm_machine_fdd_media_provider()->write_bytes(&fdd, 0u, &byte, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_READ_ONLY ||
        x86_nxvm_machine_hdd_insert(&hdd, vm_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_FALSE ||
        !hdd.connect.flagReadOnly || x86_nxvm_machine_hdd_media_provider()->write_bytes(&hdd,
            0u, &byte, 1u) != X86_NXVM_BOARD_MEDIA_RESULT_READ_ONLY ||
        x86_nxvm_machine_hdd_media_provider()->read_bytes(&hdd, 0u, &byte, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_OK || byte != 0x5au) {
        failed = 1;
    }
    /* Failed candidates preserve the installed medium and its protection. */
    if (!failed && (x86_nxvm_machine_fdd_replace_bytes(&fdd, hdd_bytes,
            sizeof(hdd_bytes)) != LIB_STATUS_INVALID_ARGUMENT ||
        !fdd.connect.flagReadOnly ||
        x86_nxvm_machine_hdd_replace_bytes(&hdd, LIB_NULL, 1u) != LIB_STATUS_INVALID_ARGUMENT ||
        !hdd.connect.flagReadOnly ||
        x86_nxvm_machine_fdd_insert_for(&fdd, "missing-medium.img",
            LIB_STORAGE_MEDIUM_OVERLAY) != LIB_STATUS_IO_ERROR ||
        !fdd.connect.flagReadOnly)) failed = 1;
    /* Install commits protection as well as bytes; no eject is needed. */
    if (!failed && (x86_nxvm_machine_fdd_replace_bytes(&fdd, vm_media_direct_fdd_bytes,
            sizeof(vm_media_direct_fdd_bytes)) != LIB_STATUS_OK ||
        fdd.connect.flagReadOnly ||
        x86_nxvm_machine_fdd_media_provider()->write_bytes(&fdd, 0u, &direct_value, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_OK ||
        x86_nxvm_machine_hdd_replace_bytes(&hdd, hdd_bytes, sizeof(hdd_bytes)) != LIB_STATUS_OK ||
        hdd.connect.flagReadOnly ||
        x86_nxvm_machine_hdd_media_provider()->write_bytes(&hdd, 0u, &direct_value, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_OK)) failed = 1;
    if (!failed && (x86_nxvm_machine_hdd_insert(&hdd, vm_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_READONLY) != LIB_STATUS_OK ||
        x86_nxvm_machine_hdd_set_geometry(&hdd, 1u, 1u, 1u) != LIB_STATUS_OK ||
        x86_nxvm_machine_hdd_create(&hdd, 1u) != LIB_STATUS_OK ||
        hdd.connect.flagReadOnly ||
        hdd.data.nhead != 16u || hdd.data.nsector != 63u ||
        x86_nxvm_machine_hdd_media_provider()->write_bytes(&hdd, 0u, &direct_value, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_OK)) failed = 1;
#if !LIB_UPTR_IS_64_BIT
    if (!failed && (x86_nxvm_machine_hdd_create(&hdd, 8323u) != LIB_STATUS_LIMIT_EXCEEDED ||
        x86_nxvm_machine_hdd_image_size(&hdd) != 16u * 63u * 512u)) failed = 1;
#endif
    if (x86_nxvm_machine_fdd_remove_for(&fdd) != LIB_FALSE ||
        x86_nxvm_machine_hdd_remove(&hdd) != LIB_FALSE) failed = 1;
    if (!failed && (x86_nxvm_machine_fdd_insert_for(&fdd, vm_media_direct_fdd_path,
            LIB_STORAGE_MEDIUM_DIRECT) != LIB_FALSE ||
        x86_nxvm_machine_fdd_media_provider()->write_bytes(&fdd, 0u, &direct_value, 1u) !=
            X86_NXVM_BOARD_MEDIA_RESULT_OK ||
        x86_nxvm_machine_hdd_insert(&hdd, vm_media_direct_hdd_path,
            LIB_STORAGE_MEDIUM_DIRECT) != LIB_FALSE ||
        x86_nxvm_machine_hdd_media_provider()->write_bytes(&hdd, 0u, &direct_value,
            1u) != X86_NXVM_BOARD_MEDIA_RESULT_OK ||
        x86_nxvm_machine_fdd_remove_for(&fdd) != LIB_FALSE ||
        x86_nxvm_machine_hdd_remove(&hdd) != LIB_FALSE ||
        vm_media_direct_read_first(vm_media_direct_fdd_path, direct_value) ||
        vm_media_direct_read_first(vm_media_direct_hdd_path, direct_value))) failed = 1;
    /* Extreme geometry must not wrap to the empty medium's zero capacity. */
    if (!failed && (x86_nxvm_machine_hdd_replace_bytes(&hdd, LIB_NULL, 0u) != LIB_STATUS_OK ||
        x86_nxvm_machine_hdd_set_geometry(&hdd, 0x80000000u, 0x8000u, 0x8000u) !=
            LIB_STATUS_INVALID_ARGUMENT)) failed = 1;
    x86_nxvm_machine_fdd_finalize(&fdd);
    x86_nxvm_machine_hdd_finalize(&hdd);
    (void)lib_c_remove(vm_media_direct_fdd_path);
    (void)lib_c_remove(vm_media_direct_hdd_path);
    if (failed) return 1;
    lib_c_printf("MEDIA-DIRECT-READONLY:OK\n");
    return 0;
}
