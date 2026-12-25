#include "app-myraidenii/core/board_interface.h"

#include "lib/types/test_interface.h"

static lib_u8 app_myraidenii_test_core_even_lane[APP_MYRAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_u8 app_myraidenii_test_core_odd_lane[APP_MYRAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_bool app_myraidenii_test_core_fail_reset;
static lib_bool app_myraidenii_test_core_fail_release;
static lib_u32 app_myraidenii_test_core_releases;

lib_status __real_x86_core_base_machine_reset(x86_core_base_machine_context *machine);
lib_status __real_x86_core_base_machine_destroy(x86_core_base_machine_context *machine);

lib_status __wrap_x86_core_base_machine_reset(x86_core_base_machine_context *machine)
{
    if (app_myraidenii_test_core_fail_reset) return LIB_STATUS_INTERNAL_ERROR;
    return __real_x86_core_base_machine_reset(machine);
}

lib_status __wrap_x86_core_base_machine_destroy(x86_core_base_machine_context *machine)
{
    if (app_myraidenii_test_core_fail_release) return LIB_STATUS_IO_ERROR;
    ++app_myraidenii_test_core_releases;
    return __real_x86_core_base_machine_destroy(machine);
}

int main(void)
{
    const app_myraidenii_core_board_config config = {
        .program_even = app_myraidenii_test_core_even_lane,
        .program_odd = app_myraidenii_test_core_odd_lane,
        .program_lane_bytes = APP_MYRAIDENII_CORE_PROGRAM_LANE_BYTES
    };
    app_myraidenii_core_board *board = LIB_NULL;
    x86_core_base_machine_context *borrowed;

    app_myraidenii_test_core_fail_reset = app_myraidenii_test_core_fail_release = LIB_TRUE;
    lib_test_assert(app_myraidenii_core_board_create(&config, &board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(board != LIB_NULL && app_myraidenii_core_board_machine_get(board) != LIB_NULL);
    app_myraidenii_test_core_fail_reset = app_myraidenii_test_core_fail_release = LIB_FALSE;
    lib_test_assert(app_myraidenii_core_board_destroy(board) == LIB_STATUS_OK && app_myraidenii_test_core_releases == 1u);

    lib_test_assert(app_myraidenii_core_board_create(&config, &board) == LIB_STATUS_OK);
    borrowed = app_myraidenii_core_board_machine_get(board);
    app_myraidenii_test_core_fail_release = LIB_TRUE;
    lib_test_assert(app_myraidenii_core_board_destroy(board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(app_myraidenii_core_board_machine_get(board) == borrowed && app_myraidenii_test_core_releases == 1u);
    app_myraidenii_test_core_fail_release = LIB_FALSE;
    lib_test_assert(app_myraidenii_core_board_release_machine(board) == LIB_STATUS_OK);
    lib_test_assert(app_myraidenii_core_board_machine_get(board) == LIB_NULL);
    lib_test_assert(app_myraidenii_core_board_destroy(board) == LIB_STATUS_OK && app_myraidenii_test_core_releases == 2u);
    return 0;
}
