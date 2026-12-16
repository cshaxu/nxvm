#ifndef TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H
#define TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H

#include "x86-nxvm/machine/machine_interface.h"
#include "x86-nxvm/board-base/media_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "../../board-base/support/composition_fixture.h"

/* Borrow from a live, stopped test session only. Do not retain across
 * reset, reconfiguration or destroy, and never share with a worker. */
typedef struct test_x86_nxvm_session_view {
    x86_core_machine *core;
    x86_nxvm_board_state *board;
    const x86_nxvm_machine_construction *construction;
} test_x86_nxvm_session_view;

test_x86_nxvm_session_view test_x86_nxvm_session_observe(const x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_fdd_matches(const x86_nxvm_machine *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors);
test_board_plan_observation test_x86_nxvm_session_capture_plan(const x86_nxvm_machine *session);

lib_bool test_x86_nxvm_session_reset(x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_reject_reset(x86_nxvm_machine *session, lib_status failure);
lib_status test_x86_nxvm_session_detach(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_replace_floppy(x86_nxvm_machine *session,
    const void *bytes, lib_size length);
lib_status test_x86_nxvm_session_eject_floppy(x86_nxvm_machine *session);
lib_size test_x86_nxvm_session_floppy_size(const x86_nxvm_machine *session);
x86_nxvm_board_media_info test_x86_nxvm_session_floppy_info(const x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_query_floppy(const x86_nxvm_machine *session,
    x86_nxvm_board_media_info *info);
lib_bool test_x86_nxvm_session_mount_disk(x86_nxvm_machine *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors);
lib_bool test_x86_nxvm_session_publish_text(x86_nxvm_machine *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom);
void test_x86_nxvm_session_start_executor(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_advance_wait(x86_nxvm_machine *session,
    const x86_core_machine_run_result *result, lib_bool *advanced);

void test_x86_nxvm_session_end_executor(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_copy_current(x86_nxvm_machine *session,
    const emulator_machine_driver *driver, kvm_window_frame_storage *frame,
    kvm_console_text_frame *console, lib_bool *produced);

#endif
