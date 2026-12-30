#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_SESSION_CHECKS_INTERFACE_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_SESSION_CHECKS_INTERFACE_H

#include "ibmpc-machine/runtime/machine_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "../../../ibmpc-hardware/board-base/support/composition_fixture_interface.h"

/* Borrow from a live test session only while stopped or paused. Do not retain across
 * reset, reconfiguration or destroy, and never share with a worker. */
typedef struct ibmpc_machine_test_runtime_support_session_view {
    x86_core_base_machine_context *core;
    ibmpc_hardware_board_base_state *board;
    const ibmpc_machine_runtime_construction *construction;
} ibmpc_machine_test_runtime_support_session_view;

ibmpc_machine_test_runtime_support_session_view ibmpc_machine_test_runtime_support_session_observe(const ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_fdd_matches(const ibmpc_machine_runtime_instance *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors);
ibmpc_hardware_test_board_base_support_plan_observation ibmpc_machine_test_runtime_support_session_capture_plan(const ibmpc_machine_runtime_instance *session);

lib_bool ibmpc_machine_test_runtime_support_session_reset(ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_reject_reset(ibmpc_machine_runtime_instance *session, lib_status failure);
lib_status ibmpc_machine_test_runtime_support_session_detach(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_replace_floppy(ibmpc_machine_runtime_instance *session,
    const void *bytes, lib_size length);
lib_status ibmpc_machine_test_runtime_support_session_eject_floppy(ibmpc_machine_runtime_instance *session);
lib_size ibmpc_machine_test_runtime_support_session_floppy_size(const ibmpc_machine_runtime_instance *session);
ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_session_floppy_info(const ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_query_floppy(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_media_info *info);
lib_bool ibmpc_machine_test_runtime_support_session_mount_disk(ibmpc_machine_runtime_instance *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors);
lib_bool ibmpc_machine_test_runtime_support_session_publish_text(ibmpc_machine_runtime_instance *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom);
void ibmpc_machine_test_runtime_support_session_start_executor(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_advance_wait(ibmpc_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *result, lib_bool *advanced);

void ibmpc_machine_test_runtime_support_session_end_executor(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_copy_current(ibmpc_machine_runtime_instance *session,
    const emulator_machine_driver *driver, kvm_types_window_frame_storage *frame,
    lib_bool *produced);

lib_bool ibmpc_machine_test_runtime_support_session_active(const ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_running(const ibmpc_machine_runtime_instance *session);
void ibmpc_machine_test_runtime_support_session_start(ibmpc_machine_runtime_instance *session);
void ibmpc_machine_test_runtime_support_session_stop(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_receive_key(const ibmpc_machine_runtime_instance *session, lib_u8 value);
lib_bool ibmpc_machine_test_runtime_support_session_initialize_once(ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_distinct_dma(const ibmpc_machine_runtime_instance *first,
    const ibmpc_machine_runtime_instance *second);
lib_bool ibmpc_machine_test_runtime_support_session_has_registry(const ibmpc_machine_runtime_instance *session);
void ibmpc_machine_test_runtime_support_session_create_floppy(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_insert_floppy(ibmpc_machine_runtime_instance *session, const char *file_name,
    lib_storage_medium_mode mode);
ibmpc_hardware_board_base_media_result ibmpc_machine_test_runtime_support_session_write_floppy(ibmpc_machine_runtime_instance *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes);
ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_session_disk_info(const ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_query_disk(const ibmpc_machine_runtime_instance *session,
    ibmpc_hardware_board_base_media_info *info, ibmpc_hardware_board_base_media_result *result);
lib_status ibmpc_machine_test_runtime_support_session_read_disk(const ibmpc_machine_runtime_instance *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, ibmpc_hardware_board_base_media_result *result);
lib_status ibmpc_machine_test_runtime_support_session_eject_disk(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_test_runtime_support_session_eject_all(ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_has_plan(const ibmpc_machine_runtime_instance *session);
lib_bool ibmpc_machine_test_runtime_support_session_plan_matches(const ibmpc_machine_runtime_instance *session,
    const ibmpc_hardware_board_base_config *expected,
    const ibmpc_hardware_board_base_controller_timing_rules *controller_timing);

/* Whole test overlays only. The host validates all pointers before calling. */
lib_status ibmpc_machine_test_runtime_support_session_overlay_read(const ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count);
lib_status ibmpc_machine_test_runtime_support_session_overlay_write(ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_board_base_media_id id, const void *bytes, lib_size byte_count);

#endif
