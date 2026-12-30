#include "session_checks_interface.h"
#include "media.h"
#include "ibmpc-machine/media/media_interface.h"
#include "ibmpc-machine/runtime/display.h"
#include "ibmpc-machine/runtime/waiting.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/lifecycle.h"

ibmpc_machine_test_runtime_support_session_view ibmpc_machine_test_runtime_support_session_observe(const ibmpc_machine_runtime_instance *session)
{
    return (ibmpc_machine_test_runtime_support_session_view){
        .core = session->x86_core_base_machine_context,
        .board = session->board,
        .construction = &session->construction
    };
}

lib_bool ibmpc_machine_test_runtime_support_session_fdd_matches(const ibmpc_machine_runtime_instance *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors)
{
    const ibmpc_hardware_board_base_media_info info = ibmpc_machine_test_runtime_support_fdd_info(session->floppy[0]);

    return info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors;
}

lib_bool ibmpc_machine_test_runtime_support_session_reset(ibmpc_machine_runtime_instance *session)
{
    emulator_machine_driver driver;

    return ibmpc_machine_runtime_describe_emulator_driver(session, &driver) == LIB_STATUS_OK &&
        driver.reset(driver.context);
}

lib_bool ibmpc_machine_test_runtime_support_session_reject_reset(ibmpc_machine_runtime_instance *session, lib_status failure)
{
    return ibmpc_machine_runtime_finish_reset(session, failure) == failure;
}

lib_status ibmpc_machine_test_runtime_support_session_detach(ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_runtime_finalize(session);
}

lib_status ibmpc_machine_test_runtime_support_session_replace_floppy(ibmpc_machine_runtime_instance *session,
    const void *bytes, lib_size length)
{
    return ibmpc_machine_media_fdd_replace_bytes(session->floppy[0], bytes, length);
}

lib_status ibmpc_machine_test_runtime_support_session_eject_floppy(ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_media_fdd_remove_for(session->floppy[0]);
}

lib_size ibmpc_machine_test_runtime_support_session_floppy_size(const ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_media_fdd_image_size(session->floppy[0]);
}

ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_session_floppy_info(const ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_test_runtime_support_fdd_info(session->floppy[0]);
}

lib_bool ibmpc_machine_test_runtime_support_session_query_floppy(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_media_info *info)
{
    ibmpc_hardware_board_base_media_result result;

    return ibmpc_hardware_board_base_media_query(session->media_registry, IBMPC_MACHINE_MEDIA_FDD_ID,
        info, &result) == LIB_STATUS_OK && result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

lib_bool ibmpc_machine_test_runtime_support_session_mount_disk(ibmpc_machine_runtime_instance *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors)
{
    ibmpc_machine_media_hdd *disk = session->fixed_disk[0];
    ibmpc_hardware_board_base_media_info info;

    if (ibmpc_machine_media_hdd_replace_bytes(disk, image, bytes) != LIB_STATUS_OK ||
            ibmpc_machine_media_hdd_set_geometry(disk, cylinders, heads, sectors) != LIB_STATUS_OK)
        return LIB_FALSE;
    info = ibmpc_machine_test_runtime_support_hdd_info(disk);
    return info.present && info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors && info.geometry.bytes_per_sector == 512u;
}

lib_bool ibmpc_machine_test_runtime_support_session_publish_text(ibmpc_machine_runtime_instance *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom)
{
    const ibmpc_hardware_chips_video_snapshot *snapshot = &session->latest_snapshot;

    return ibmpc_machine_runtime_publish_display(session, LIB_TRUE) == LIB_STATUS_OK &&
        snapshot->kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT && snapshot->cursor_enabled &&
        snapshot->text_glyph_height == height && snapshot->columns == columns &&
        snapshot->rows == rows && snapshot->cursor_top == cursor_top &&
        snapshot->cursor_bottom == cursor_bottom;
}

void ibmpc_machine_test_runtime_support_session_start_executor(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_runtime_executor_state_start(&session->control);
}

lib_status ibmpc_machine_test_runtime_support_session_advance_wait(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *result, lib_bool *advanced)
{
    return ibmpc_machine_runtime_waiting_advance(session, result, advanced);
}

void ibmpc_machine_test_runtime_support_session_end_executor(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_runtime_executor_state_stop(&session->control);
}

lib_status ibmpc_machine_test_runtime_support_session_copy_current(ibmpc_machine_runtime_instance *session,
    const emulator_machine_driver *driver, kvm_types_window_frame_storage *frame,
    lib_bool *produced)
{
    lib_status status = ibmpc_machine_runtime_publish_display(session, LIB_TRUE);

    if (status != LIB_STATUS_OK) return status;
    return driver->copy_frame(driver->context, frame, produced);
}

lib_bool ibmpc_machine_test_runtime_support_session_active(const ibmpc_machine_runtime_instance *session)
{
    return session->active;
}

lib_bool ibmpc_machine_test_runtime_support_session_running(const ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_runtime_executor_state_is_active(&session->control);
}

void ibmpc_machine_test_runtime_support_session_start(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_runtime_control_start(session);
}

void ibmpc_machine_test_runtime_support_session_stop(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_runtime_stop(session);
}

lib_status ibmpc_machine_test_runtime_support_session_receive_key(const ibmpc_machine_runtime_instance *session, lib_u8 value)
{
    return ibmpc_hardware_board_base_keyboard_receive_native_byte(session->board, value);
}

lib_bool ibmpc_machine_test_runtime_support_session_initialize_once(ibmpc_machine_runtime_instance *session)
{
    const x86_core_base_machine_context *core = session->x86_core_base_machine_context;
    const ibmpc_machine_runtime_executor_state *control = &session->control;

    return session->active && ibmpc_machine_runtime_initialize(session) == LIB_STATUS_INVALID_STATE &&
        session->active && session->x86_core_base_machine_context == core && &session->control == control;
}

lib_bool ibmpc_machine_test_runtime_support_session_distinct_dma(const ibmpc_machine_runtime_instance *first,
    const ibmpc_machine_runtime_instance *second)
{
    return first->fdc_dma_request.core_token != second->fdc_dma_request.core_token;
}

lib_bool ibmpc_machine_test_runtime_support_session_has_registry(const ibmpc_machine_runtime_instance *session)
{
    return session->media_registry != LIB_NULL;
}

void ibmpc_machine_test_runtime_support_session_create_floppy(ibmpc_machine_runtime_instance *session)
{
    ibmpc_machine_media_fdd_create_for(session->floppy[0]);
}

lib_status ibmpc_machine_test_runtime_support_session_insert_floppy(ibmpc_machine_runtime_instance *session, const char *file_name,
    lib_storage_medium_mode mode)
{
    return ibmpc_machine_media_fdd_insert_for(session->floppy[0], file_name, mode);
}

ibmpc_hardware_board_base_media_result ibmpc_machine_test_runtime_support_session_write_floppy(ibmpc_machine_runtime_instance *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes)
{
    return ibmpc_machine_media_fdd_media_provider()->write_bytes(session->floppy[0],
        offset, buffer, bytes);
}

ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_session_disk_info(const ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_test_runtime_support_hdd_info(session->fixed_disk[0]);
}

lib_status ibmpc_machine_test_runtime_support_session_query_disk(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_media_info *info, ibmpc_hardware_board_base_media_result *result)
{
    return ibmpc_hardware_board_base_media_query(session->media_registry, IBMPC_MACHINE_MEDIA_HDD_ID,
        info, result);
}

lib_status ibmpc_machine_test_runtime_support_session_read_disk(const ibmpc_machine_runtime_instance *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, ibmpc_hardware_board_base_media_result *result)
{
    return ibmpc_hardware_board_base_media_read_bytes(session->media_registry,
        IBMPC_MACHINE_MEDIA_HDD_ID, offset, buffer, bytes, result);
}

lib_status ibmpc_machine_test_runtime_support_session_eject_disk(ibmpc_machine_runtime_instance *session)
{
    return ibmpc_machine_media_hdd_remove(session->fixed_disk[0]);
}

lib_status ibmpc_machine_test_runtime_support_session_eject_all(ibmpc_machine_runtime_instance *session)
{
    lib_size slot;

    for (slot = 0u; slot < IBMPC_MACHINE_RUNTIME_FLOPPY_SLOT_COUNT; ++slot)
        if (session->floppy[slot] != LIB_NULL &&
            ibmpc_machine_media_fdd_remove_for(session->floppy[slot]))
            return LIB_STATUS_IO_ERROR;
    for (slot = 0u; slot < IBMPC_MACHINE_RUNTIME_FIXED_DISK_SLOT_COUNT; ++slot)
        if (session->fixed_disk[slot] != LIB_NULL &&
            ibmpc_machine_media_hdd_remove(session->fixed_disk[slot]))
            return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}
