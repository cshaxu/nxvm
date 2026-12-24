#include "session_checks_interface.h"
#include "media.h"
#include "nxvm-machine/media/media_interface.h"
#include "nxvm-machine/runtime/display.h"
#include "nxvm-machine/runtime/waiting.h"
#include "nxvm-machine/runtime/machine_private.h"
#include "nxvm-machine/runtime/lifecycle.h"

test_nxvm_session_view test_nxvm_session_observe(const nxvm_machine *session)
{
    return (test_nxvm_session_view){
        .core = session->x86_core_machine,
        .board = session->board,
        .construction = &session->construction
    };
}

lib_bool test_nxvm_session_fdd_matches(const nxvm_machine *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors)
{
    const nxvm_board_media_info info = vm_test_fdd_info(session->floppy[0]);

    return info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors;
}

lib_bool test_nxvm_session_reset(nxvm_machine *session)
{
    emulator_machine_driver driver;

    return nxvm_machine_describe_emulator_driver(session, &driver) == LIB_STATUS_OK &&
        driver.reset(driver.context);
}

lib_bool test_nxvm_session_reject_reset(nxvm_machine *session, lib_status failure)
{
    return nxvm_machine_finish_reset(session, failure) == failure;
}

lib_status test_nxvm_session_detach(nxvm_machine *session)
{
    return nxvm_machine_finalize(session);
}

lib_status test_nxvm_session_replace_floppy(nxvm_machine *session,
    const void *bytes, lib_size length)
{
    return nxvm_machine_fdd_replace_bytes(session->floppy[0], bytes, length);
}

lib_status test_nxvm_session_eject_floppy(nxvm_machine *session)
{
    return nxvm_machine_fdd_remove_for(session->floppy[0]);
}

lib_size test_nxvm_session_floppy_size(const nxvm_machine *session)
{
    return nxvm_machine_fdd_image_size(session->floppy[0]);
}

nxvm_board_media_info test_nxvm_session_floppy_info(const nxvm_machine *session)
{
    return vm_test_fdd_info(session->floppy[0]);
}

lib_bool test_nxvm_session_query_floppy(const nxvm_machine *session,
    nxvm_board_media_info *info)
{
    nxvm_board_media_result result;

    return nxvm_board_media_query(session->media_registry, NXVM_MACHINE_MEDIA_FDD_ID,
        info, &result) == LIB_STATUS_OK && result == NXVM_BOARD_MEDIA_RESULT_OK;
}

lib_bool test_nxvm_session_mount_disk(nxvm_machine *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors)
{
    t_hdd *disk = session->fixed_disk[0];
    nxvm_board_media_info info;

    if (nxvm_machine_hdd_replace_bytes(disk, image, bytes) != LIB_STATUS_OK ||
            nxvm_machine_hdd_set_geometry(disk, cylinders, heads, sectors) != LIB_STATUS_OK)
        return LIB_FALSE;
    info = vm_test_hdd_info(disk);
    return info.present && info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors && info.geometry.bytes_per_sector == 512u;
}

lib_bool test_nxvm_session_publish_text(nxvm_machine *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom)
{
    const x86_video_snapshot *snapshot = &session->latest_snapshot;

    return nxvm_machine_publish_display(session, LIB_TRUE) == LIB_STATUS_OK &&
        snapshot->kind == X86_VIDEO_KIND_TEXT && snapshot->cursor_enabled &&
        snapshot->text_glyph_height == height && snapshot->columns == columns &&
        snapshot->rows == rows && snapshot->cursor_top == cursor_top &&
        snapshot->cursor_bottom == cursor_bottom;
}

void test_nxvm_session_start_executor(nxvm_machine *session)
{
    nxvm_machine_executor_state_start(&session->control.state);
}

lib_status test_nxvm_session_advance_wait(nxvm_machine *session,
    const x86_core_machine_run_result *result, lib_bool *advanced)
{
    return nxvm_machine_waiting_advance(session, result, advanced);
}

void test_nxvm_session_end_executor(nxvm_machine *session)
{
    nxvm_machine_control_end_run(&session->control);
}

lib_status test_nxvm_session_copy_current(nxvm_machine *session,
    const emulator_machine_driver *driver, kvm_types_window_frame_storage *frame,
    lib_bool *produced)
{
    lib_status status = nxvm_machine_publish_display(session, LIB_TRUE);

    if (status != LIB_STATUS_OK) return status;
    return driver->copy_frame(driver->context, frame, produced);
}

lib_bool test_nxvm_session_active(const nxvm_machine *session)
{
    return session->active;
}

lib_bool test_nxvm_session_running(const nxvm_machine *session)
{
    return nxvm_machine_control_is_running(&session->control);
}

void test_nxvm_session_start(nxvm_machine *session)
{
    nxvm_machine_control_start(&session->control);
}

void test_nxvm_session_stop(nxvm_machine *session)
{
    nxvm_machine_stop(session);
}

lib_status test_nxvm_session_receive_key(const nxvm_machine *session, lib_u8 value)
{
    return nxvm_board_keyboard_receive_native_byte(session->board, value);
}

lib_bool test_nxvm_session_initialize_once(nxvm_machine *session)
{
    const x86_core_machine *core = session->x86_core_machine;
    const nxvm_machine_control_state *control = &session->control;

    return session->active && nxvm_machine_initialize(session) == LIB_STATUS_INVALID_STATE &&
        session->active && session->x86_core_machine == core && &session->control == control;
}

lib_bool test_nxvm_session_distinct_dma(const nxvm_machine *first,
    const nxvm_machine *second)
{
    return first->fdc_dma_request.core_token != second->fdc_dma_request.core_token;
}

lib_bool test_nxvm_session_has_registry(const nxvm_machine *session)
{
    return session->media_registry != LIB_NULL;
}

void test_nxvm_session_create_floppy(nxvm_machine *session)
{
    nxvm_machine_fdd_create_for(session->floppy[0]);
}

lib_status test_nxvm_session_insert_floppy(nxvm_machine *session, const char *file_name,
    lib_storage_medium_mode mode)
{
    return nxvm_machine_fdd_insert_for(session->floppy[0], file_name, mode);
}

nxvm_board_media_result test_nxvm_session_write_floppy(nxvm_machine *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes)
{
    return nxvm_machine_fdd_media_provider()->write_bytes(session->floppy[0],
        offset, buffer, bytes);
}

nxvm_board_media_info test_nxvm_session_disk_info(const nxvm_machine *session)
{
    return vm_test_hdd_info(session->fixed_disk[0]);
}

lib_status test_nxvm_session_query_disk(const nxvm_machine *session,
    nxvm_board_media_info *info, nxvm_board_media_result *result)
{
    return nxvm_board_media_query(session->media_registry, NXVM_MACHINE_MEDIA_HDD_ID,
        info, result);
}

lib_status test_nxvm_session_read_disk(const nxvm_machine *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, nxvm_board_media_result *result)
{
    return nxvm_board_media_read_bytes(session->media_registry,
        NXVM_MACHINE_MEDIA_HDD_ID, offset, buffer, bytes, result);
}

lib_status test_nxvm_session_eject_disk(nxvm_machine *session)
{
    return nxvm_machine_hdd_remove(session->fixed_disk[0]);
}

lib_status test_nxvm_session_eject_all(nxvm_machine *session)
{
    lib_size slot;

    for (slot = 0u; slot < NXVM_MACHINE_FLOPPY_SLOT_COUNT; ++slot)
        if (session->floppy[slot] != LIB_NULL &&
            nxvm_machine_fdd_remove_for(session->floppy[slot]))
            return LIB_STATUS_IO_ERROR;
    for (slot = 0u; slot < NXVM_MACHINE_FIXED_DISK_SLOT_COUNT; ++slot)
        if (session->fixed_disk[slot] != LIB_NULL &&
            nxvm_machine_hdd_remove(session->fixed_disk[slot]))
            return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}
