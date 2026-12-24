#ifndef NXVM_MACHINE_TEST_RUNTIME_SUPPORT_SESSION_CHECKS_INTERFACE_H
#define NXVM_MACHINE_TEST_RUNTIME_SUPPORT_SESSION_CHECKS_INTERFACE_H

#include "nxvm-machine/runtime/machine_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "../../../nxvm-hardware/board-base/support/composition_fixture_interface.h"

/* Borrow from a live test session only while stopped or paused. Do not retain across
 * reset, reconfiguration or destroy, and never share with a worker. */
typedef struct nxvm_machine_test_runtime_support_session_view {
    x86_core_base_machine_context *core;
    nxvm_hardware_board_base_state *board;
    const nxvm_machine_runtime_construction *construction;
} nxvm_machine_test_runtime_support_session_view;

nxvm_machine_test_runtime_support_session_view nxvm_machine_test_runtime_support_session_observe(const nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_fdd_matches(const nxvm_machine_runtime_instance *session,
    lib_u32 cylinders, lib_u32 heads, lib_u32 sectors);
nxvm_hardware_test_board_base_support_plan_observation nxvm_machine_test_runtime_support_session_capture_plan(const nxvm_machine_runtime_instance *session);

lib_bool nxvm_machine_test_runtime_support_session_reset(nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_reject_reset(nxvm_machine_runtime_instance *session, lib_status failure);
lib_status nxvm_machine_test_runtime_support_session_detach(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_replace_floppy(nxvm_machine_runtime_instance *session,
    const void *bytes, lib_size length);
lib_status nxvm_machine_test_runtime_support_session_eject_floppy(nxvm_machine_runtime_instance *session);
lib_size nxvm_machine_test_runtime_support_session_floppy_size(const nxvm_machine_runtime_instance *session);
nxvm_hardware_board_base_media_info nxvm_machine_test_runtime_support_session_floppy_info(const nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_query_floppy(const nxvm_machine_runtime_instance *session,
    nxvm_hardware_board_base_media_info *info);
lib_bool nxvm_machine_test_runtime_support_session_mount_disk(nxvm_machine_runtime_instance *session, const void *image,
    lib_size bytes, lib_u32 cylinders, lib_u16 heads, lib_u16 sectors);
lib_bool nxvm_machine_test_runtime_support_session_publish_text(nxvm_machine_runtime_instance *session, lib_u16 columns,
    lib_u16 rows, lib_u8 height, lib_u8 cursor_top, lib_u8 cursor_bottom);
void nxvm_machine_test_runtime_support_session_start_executor(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_advance_wait(nxvm_machine_runtime_instance *session,
    const x86_core_base_machine_run_result *result, lib_bool *advanced);

void nxvm_machine_test_runtime_support_session_end_executor(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_copy_current(nxvm_machine_runtime_instance *session,
    const emulator_machine_driver *driver, kvm_types_window_frame_storage *frame,
    lib_bool *produced);

lib_bool nxvm_machine_test_runtime_support_session_active(const nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_running(const nxvm_machine_runtime_instance *session);
void nxvm_machine_test_runtime_support_session_start(nxvm_machine_runtime_instance *session);
void nxvm_machine_test_runtime_support_session_stop(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_receive_key(const nxvm_machine_runtime_instance *session, lib_u8 value);
lib_bool nxvm_machine_test_runtime_support_session_initialize_once(nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_distinct_dma(const nxvm_machine_runtime_instance *first,
    const nxvm_machine_runtime_instance *second);
lib_bool nxvm_machine_test_runtime_support_session_has_registry(const nxvm_machine_runtime_instance *session);
void nxvm_machine_test_runtime_support_session_create_floppy(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_insert_floppy(nxvm_machine_runtime_instance *session, const char *file_name,
    lib_storage_medium_mode mode);
nxvm_hardware_board_base_media_result nxvm_machine_test_runtime_support_session_write_floppy(nxvm_machine_runtime_instance *session,
    lib_u64 offset, const void *buffer, lib_u32 bytes);
nxvm_hardware_board_base_media_info nxvm_machine_test_runtime_support_session_disk_info(const nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_query_disk(const nxvm_machine_runtime_instance *session,
    nxvm_hardware_board_base_media_info *info, nxvm_hardware_board_base_media_result *result);
lib_status nxvm_machine_test_runtime_support_session_read_disk(const nxvm_machine_runtime_instance *session,
    lib_u64 offset, void *buffer, lib_u32 bytes, nxvm_hardware_board_base_media_result *result);
lib_status nxvm_machine_test_runtime_support_session_eject_disk(nxvm_machine_runtime_instance *session);
lib_status nxvm_machine_test_runtime_support_session_eject_all(nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_has_plan(const nxvm_machine_runtime_instance *session);
lib_bool nxvm_machine_test_runtime_support_session_plan_matches(const nxvm_machine_runtime_instance *session,
    const nxvm_hardware_board_base_config *expected,
    const nxvm_hardware_board_base_controller_timing_rules *controller_timing);

/* Whole test overlays only. The host validates all pointers before calling. */
lib_status nxvm_machine_test_runtime_support_session_overlay_read(const nxvm_machine_runtime_instance *machine,
    nxvm_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count);
lib_status nxvm_machine_test_runtime_support_session_overlay_write(nxvm_machine_runtime_instance *machine,
    nxvm_hardware_board_base_media_id id, const void *bytes, lib_size byte_count);

#endif
