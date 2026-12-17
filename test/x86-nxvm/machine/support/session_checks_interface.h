#ifndef TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H
#define TEST_X86_NXVM_MACHINE_SESSION_CHECKS_H

#include "x86-nxvm/machine/machine_interface.h"
#include "x86-nxvm/board-base/media_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "../../board-base/support/composition_fixture_interface.h"

/* Borrow from a live test session only while stopped or paused. Do not retain across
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

lib_bool test_x86_nxvm_session_active(const x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_running(const x86_nxvm_machine *session);
void test_x86_nxvm_session_start(x86_nxvm_machine *session);
void test_x86_nxvm_session_stop(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_receive_key(const x86_nxvm_machine *session, lib_u8 value);
lib_bool test_x86_nxvm_session_initialize_once(x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_distinct_dma(const x86_nxvm_machine *first,
    const x86_nxvm_machine *second);
lib_bool test_x86_nxvm_session_has_registry(const x86_nxvm_machine *session);
void test_x86_nxvm_session_create_floppy(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_insert_floppy(x86_nxvm_machine *session, const char *file_name,
    lib_storage_medium_mode mode);
x86_nxvm_board_media_result test_x86_nxvm_session_write_floppy(x86_nxvm_machine *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes);
x86_nxvm_board_media_info test_x86_nxvm_session_disk_info(const x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_query_disk(const x86_nxvm_machine *session,
    x86_nxvm_board_media_info *info, x86_nxvm_board_media_result *result);
lib_status test_x86_nxvm_session_read_disk(const x86_nxvm_machine *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, x86_nxvm_board_media_result *result);
lib_status test_x86_nxvm_session_eject_disk(x86_nxvm_machine *session);
lib_status test_x86_nxvm_session_eject_all(x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_has_plan(const x86_nxvm_machine *session);
lib_bool test_x86_nxvm_session_plan_matches(const x86_nxvm_machine *session,
    const x86_nxvm_board_config *expected,
    const x86_nxvm_board_controller_timing_rules *controller_timing);

/* Whole test overlays only. The host validates all pointers before calling. */
lib_status test_x86_nxvm_session_overlay_read(const x86_nxvm_machine *machine,
    x86_nxvm_board_media_id id, void **out_bytes, lib_size *out_count);
lib_status test_x86_nxvm_session_overlay_write(x86_nxvm_machine *machine,
    x86_nxvm_board_media_id id, const void *bytes, lib_size byte_count);

#endif
