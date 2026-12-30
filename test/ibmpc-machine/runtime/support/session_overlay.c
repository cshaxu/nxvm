#include "lib/types/memory_interface.h"
#include "session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"

lib_status ibmpc_machine_test_runtime_support_session_overlay_read(const ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count)
{
    ibmpc_hardware_board_base_media_info info;
    ibmpc_hardware_board_base_media_result result;
    lib_size count;
    void *bytes;

    if (ibmpc_hardware_board_base_media_query(machine->media_registry, id, &info, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        info.geometry.bytes_per_sector == 0u ||
        info.geometry.logical_sector_count > (lib_size)-1 / info.geometry.bytes_per_sector) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    count = (lib_size)info.geometry.logical_sector_count * info.geometry.bytes_per_sector;
    if (count == 0u || count > LIB_UINT32_MAX) return LIB_STATUS_INVALID_ARGUMENT;
    bytes = lib_allocate(count);
    if (bytes == LIB_NULL || ibmpc_hardware_board_base_media_read_bytes(machine->media_registry,
            id, 0u, bytes, (lib_u32)count, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) {
        lib_release(bytes);
        return LIB_STATUS_INTERNAL_ERROR;
    }
    *out_bytes = bytes;
    *out_count = count;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_test_runtime_support_session_overlay_write(ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_board_base_media_id id, const void *bytes, lib_size byte_count)
{
    ibmpc_hardware_board_base_media_result result;

    if (byte_count > LIB_UINT32_MAX ||
        ibmpc_hardware_board_base_media_write_bytes(machine->media_registry, id, 0u, bytes,
            (lib_u32)byte_count, &result) != LIB_STATUS_OK ||
        result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK) return LIB_STATUS_INVALID_ARGUMENT;
    return LIB_STATUS_OK;
}
