#include "session_checks_interface.h"
#include "media.h"
#include "x86-nxvm/machine/media/media_interface.h"
#include "x86-nxvm/machine/display.h"
#include "x86-nxvm/machine/waiting.h"
#include "x86-nxvm/machine/machine_private.h"
#include "x86-nxvm/machine/lifecycle.h"

test_x86_nxvm_session_view test_x86_nxvm_session_observe(const x86_nxvm_machine *session)
{
    return (test_x86_nxvm_session_view){
        .core = session->x86_core_machine,
        .board = session->board,
        .construction = &session->construction
    };
}

lib_bool test_x86_nxvm_session_fdd_matches(const x86_nxvm_machine *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors)
{
    const x86_nxvm_board_media_info info = vm_test_fdd_info(session->floppy[0]);

    return info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors;
}

lib_bool test_x86_nxvm_session_reset(x86_nxvm_machine *session)
{
    emulator_machine_driver driver;

    return x86_nxvm_machine_describe_emulator_driver(session, &driver) == LIB_STATUS_OK &&
        driver.reset(driver.context);
}

lib_bool test_x86_nxvm_session_reject_reset(x86_nxvm_machine *session, lib_status failure)
{
    return x86_nxvm_machine_finish_reset(session, failure) == failure;
}

lib_status test_x86_nxvm_session_detach(x86_nxvm_machine *session)
{
    return x86_nxvm_machine_finalize(session);
}

lib_status test_x86_nxvm_session_replace_floppy(x86_nxvm_machine *session,
    const void *bytes, lib_size length)
{
    return x86_nxvm_machine_fdd_replace_bytes(session->floppy[0], bytes, length);
}

lib_status test_x86_nxvm_session_eject_floppy(x86_nxvm_machine *session)
{
    return x86_nxvm_machine_fdd_remove_for(session->floppy[0]);
}

lib_size test_x86_nxvm_session_floppy_size(const x86_nxvm_machine *session)
{
    return x86_nxvm_machine_fdd_image_size(session->floppy[0]);
}

x86_nxvm_board_media_info test_x86_nxvm_session_floppy_info(const x86_nxvm_machine *session)
{
    return vm_test_fdd_info(session->floppy[0]);
}

lib_bool test_x86_nxvm_session_query_floppy(const x86_nxvm_machine *session,
    x86_nxvm_board_media_info *info)
{
    x86_nxvm_board_media_result result;

    return x86_nxvm_board_media_query(session->media_registry, X86_NXVM_MACHINE_MEDIA_FDD_ID,
        info, &result) == LIB_STATUS_OK && result == X86_NXVM_BOARD_MEDIA_RESULT_OK;
}

lib_bool test_x86_nxvm_session_mount_disk(x86_nxvm_machine *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors)
{
    t_hdd *disk = session->fixed_disk[0];
    x86_nxvm_board_media_info info;

    if (x86_nxvm_machine_hdd_replace_bytes(disk, image, bytes) != LIB_STATUS_OK ||
            x86_nxvm_machine_hdd_set_geometry(disk, cylinders, heads, sectors) != LIB_STATUS_OK)
        return LIB_FALSE;
    info = vm_test_hdd_info(disk);
    return info.present && info.geometry.cylinders == cylinders && info.geometry.heads == heads &&
        info.geometry.sectors_per_track == sectors && info.geometry.bytes_per_sector == 512u;
}

lib_bool test_x86_nxvm_session_publish_text(x86_nxvm_machine *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom)
{
    const x86_video_snapshot *snapshot = &session->latest_snapshot;

    return x86_nxvm_machine_publish_display(session, LIB_TRUE) == LIB_STATUS_OK &&
        snapshot->kind == X86_VIDEO_KIND_TEXT && snapshot->cursor_enabled &&
        snapshot->text_glyph_height == height && snapshot->columns == columns &&
        snapshot->rows == rows && snapshot->cursor_top == cursor_top &&
        snapshot->cursor_bottom == cursor_bottom;
}

void test_x86_nxvm_session_start_executor(x86_nxvm_machine *session)
{
    x86_nxvm_machine_executor_state_start(&session->control.state);
}

lib_status test_x86_nxvm_session_advance_wait(x86_nxvm_machine *session,
    const x86_core_machine_run_result *result, lib_bool *advanced)
{
    return x86_nxvm_machine_waiting_advance(session, result, advanced);
}

void test_x86_nxvm_session_end_executor(x86_nxvm_machine *session)
{
    x86_nxvm_machine_control_end_run(&session->control);
}

lib_status test_x86_nxvm_session_copy_current(x86_nxvm_machine *session,
    const emulator_machine_driver *driver, kvm_window_frame_storage *frame,
    kvm_console_text_frame *console, lib_bool *produced)
{
    lib_status status = x86_nxvm_machine_publish_display(session, LIB_TRUE);

    if (status != LIB_STATUS_OK) return status;
    return driver->copy_frame(driver->context, frame, console, produced);
}

lib_bool test_x86_nxvm_session_active(const x86_nxvm_machine *session)
{
    return session->active;
}

lib_bool test_x86_nxvm_session_running(const x86_nxvm_machine *session)
{
    return x86_nxvm_machine_control_is_running(&session->control);
}

void test_x86_nxvm_session_start(x86_nxvm_machine *session)
{
    x86_nxvm_machine_control_start(&session->control);
}

void test_x86_nxvm_session_stop(x86_nxvm_machine *session)
{
    x86_nxvm_machine_stop(session);
}

lib_status test_x86_nxvm_session_receive_key(const x86_nxvm_machine *session, lib_u8 value)
{
    return x86_nxvm_board_keyboard_receive_native_byte(session->board, value);
}

lib_bool test_x86_nxvm_session_initialize_once(x86_nxvm_machine *session)
{
    const x86_core_machine *core = session->x86_core_machine;
    const x86_nxvm_machine_control_state *control = &session->control;

    return session->active && x86_nxvm_machine_initialize(session) == LIB_STATUS_INVALID_STATE &&
        session->active && session->x86_core_machine == core && &session->control == control;
}

lib_bool test_x86_nxvm_session_distinct_dma(const x86_nxvm_machine *first,
    const x86_nxvm_machine *second)
{
    return first->fdc_dma_request.core_token != second->fdc_dma_request.core_token;
}

lib_bool test_x86_nxvm_session_has_registry(const x86_nxvm_machine *session)
{
    return session->media_registry != LIB_NULL;
}

void test_x86_nxvm_session_create_floppy(x86_nxvm_machine *session)
{
    x86_nxvm_machine_fdd_create_for(session->floppy[0]);
}

lib_status test_x86_nxvm_session_insert_floppy(x86_nxvm_machine *session, const char *file_name,
    lib_storage_medium_mode mode)
{
    return x86_nxvm_machine_fdd_insert_for(session->floppy[0], file_name, mode);
}

x86_nxvm_board_media_result test_x86_nxvm_session_write_floppy(x86_nxvm_machine *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes)
{
    return x86_nxvm_machine_fdd_media_provider()->write_bytes(session->floppy[0],
        offset, buffer, bytes);
}

x86_nxvm_board_media_info test_x86_nxvm_session_disk_info(const x86_nxvm_machine *session)
{
    return vm_test_hdd_info(session->fixed_disk[0]);
}

lib_status test_x86_nxvm_session_query_disk(const x86_nxvm_machine *session,
    x86_nxvm_board_media_info *info, x86_nxvm_board_media_result *result)
{
    return x86_nxvm_board_media_query(session->media_registry, X86_NXVM_MACHINE_MEDIA_HDD_ID,
        info, result);
}

lib_status test_x86_nxvm_session_read_disk(const x86_nxvm_machine *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, x86_nxvm_board_media_result *result)
{
    return x86_nxvm_board_media_read_bytes(session->media_registry,
        X86_NXVM_MACHINE_MEDIA_HDD_ID, offset, buffer, bytes, result);
}

lib_status test_x86_nxvm_session_eject_disk(x86_nxvm_machine *session)
{
    return x86_nxvm_machine_hdd_remove(session->fixed_disk[0]);
}

lib_status test_x86_nxvm_session_eject_all(x86_nxvm_machine *session)
{
    lib_size slot;

    for (slot = 0u; slot < X86_NXVM_MACHINE_FLOPPY_SLOT_COUNT; ++slot)
        if (session->floppy[slot] != LIB_NULL &&
            x86_nxvm_machine_fdd_remove_for(session->floppy[slot]))
            return LIB_STATUS_IO_ERROR;
    for (slot = 0u; slot < X86_NXVM_MACHINE_FIXED_DISK_SLOT_COUNT; ++slot)
        if (session->fixed_disk[slot] != LIB_NULL &&
            x86_nxvm_machine_hdd_remove(session->fixed_disk[slot]))
            return LIB_STATUS_IO_ERROR;
    return LIB_STATUS_OK;
}
