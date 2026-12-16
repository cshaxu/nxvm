#include "session_checks.h"
#include "media.h"
#include "x86-nxvm/machine/media/media_interface.h"
#include "x86-nxvm/machine/display.h"
#include "x86-nxvm/machine/waiting.h"
#include "x86-nxvm/machine/machine_private.h"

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
