#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-base/display_interface.h"

typedef struct ibmpc_hardware_test_board_base_capture_fixture {
    lib_u16 columns;
    lib_status status;
} ibmpc_hardware_test_board_base_capture_fixture;

static lib_status ibmpc_hardware_test_board_base_capture(void *context, ibmpc_hardware_chips_video_snapshot *snapshot)
{
    const ibmpc_hardware_test_board_base_capture_fixture *fixture = context;

    if (fixture->status != LIB_STATUS_OK) return fixture->status;
    snapshot->columns = fixture->columns;
    return LIB_STATUS_OK;
}

lib_i32 main(void)
{
    ibmpc_hardware_board_base_display_provider_slot *slot = LIB_NULL;
    ibmpc_hardware_chips_video_snapshot *snapshot;
    ibmpc_hardware_test_board_base_capture_fixture first = {7u, LIB_STATUS_OK};
    ibmpc_hardware_test_board_base_capture_fixture replacement = {9u, LIB_STATUS_OK};
    lib_i32 failed = 0;

    if (ibmpc_hardware_board_base_display_provider_slot_create(LIB_NULL) !=
            LIB_STATUS_INVALID_ARGUMENT) return 1;
    snapshot = lib_allocate_zero(1u, sizeof(*snapshot));
    if (snapshot == LIB_NULL) return 1;
    if (ibmpc_hardware_board_base_display_provider_slot_create(&slot) != LIB_STATUS_OK) {
        lib_release(snapshot);
        return 1;
    }
    failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, snapshot) != LIB_STATUS_INVALID_STATE;
    failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(LIB_NULL, snapshot) != LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_base_display_provider_slot_bind(slot, &first, ibmpc_hardware_test_board_base_capture);
    failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, snapshot) != LIB_STATUS_OK;
    failed |= snapshot->columns != first.columns;
    failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;
    ibmpc_hardware_board_base_display_provider_slot_freeze(slot);
    ibmpc_hardware_board_base_display_provider_slot_bind(slot,
        &replacement, ibmpc_hardware_test_board_base_capture);
    first.columns = 11u;
    failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, snapshot) != LIB_STATUS_OK;
    failed |= snapshot->columns != first.columns;
    {
        static const lib_status failures[] = {
            LIB_STATUS_UNSUPPORTED, LIB_STATUS_IO_ERROR, LIB_STATUS_LIMIT_EXCEEDED
        };

        for (lib_size index = 0u; index < sizeof(failures) / sizeof(failures[0]); ++index) {
            first.status = failures[index];
            failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, snapshot) != failures[index] ||
                snapshot->columns != first.columns;
        }
        first.status = LIB_STATUS_OK;
        failed |= ibmpc_hardware_board_base_display_capture_snapshot_from(slot, snapshot) != LIB_STATUS_OK;
    }
    ibmpc_hardware_board_base_display_provider_slot_destroy(slot);
    ibmpc_hardware_board_base_display_provider_slot_destroy(LIB_NULL);
    ibmpc_hardware_board_base_display_provider_slot_bind(LIB_NULL, LIB_NULL, LIB_NULL);
    ibmpc_hardware_board_base_display_provider_slot_freeze(LIB_NULL);
    lib_release(snapshot);
    return failed;
}
