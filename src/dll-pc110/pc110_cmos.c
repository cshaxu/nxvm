#include "exe-nxvm/nxvm_storage_interface.h"
#include "lib/types/memory_interface.h"
#include "dll-pc110/pc110_cmos_interface.h"
#include "lib/storage/file_interface.h"

lib_status dll_pc110_cmos_load(const char *path, lib_u8 *image, lib_bool *present)
{
    lib_storage_file_writer *writer = LIB_NULL;
    void *bytes = LIB_NULL;
    lib_size count = 0u;
    lib_status status;

    if (path == LIB_NULL || image == LIB_NULL || present == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *present = LIB_FALSE;
    /* Create an empty first-run file without truncating an existing image.
     * Open failures remain failures; they are not interpreted as absence. */
    status = lib_storage_file_writer_open(path, LIB_STORAGE_FILE_WRITER_APPEND, &writer);
    if (status == LIB_STATUS_OK) status = lib_storage_file_writer_close(&writer);
    if (status == LIB_STATUS_OK)
        status = lib_storage_file_read_owned(path, IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES,
            &bytes, &count);
    if (status == LIB_STATUS_OK && count != 0u &&
        count != IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES)
        status = LIB_STATUS_INVALID_ARGUMENT;
    if (status == LIB_STATUS_OK && count != 0u) {
        lib_memory_copy(image, bytes, count);
        *present = LIB_TRUE;
    }
    exe_nxvm_storage_release(bytes);
    return status;
}

lib_status dll_pc110_cmos_save(const char *path, ibmpc_machine_runtime_instance *machine)
{
    lib_u8 image[IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    lib_status status;

    if (path == LIB_NULL || machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = ibmpc_machine_runtime_capture_cmos(machine, image, sizeof(image));
    if (status == LIB_STATUS_OK)
        status = ibmpc_machine_runtime_capture_rtc(machine, image,
            IBMPC_MACHINE_RUNTIME_RTC_SEED_BYTES);
    return status == LIB_STATUS_OK ? dll_pc110_cmos_save_image(path, image) : status;
}

lib_status dll_pc110_cmos_save_image(const char *path, const lib_u8 *image)
{
    if (path == LIB_NULL || image == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return lib_storage_file_write_all(path, image, IBMPC_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES);
}
