#include "app-myraidenii/core/board_interface.h"

#include "lib/types/test_interface.h"

static lib_u8 even_lane[MYRAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_u8 odd_lane[MYRAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_bool fail_reset;
static lib_bool fail_release;
static lib_u32 releases;

lib_status __real_x86_core_base_machine_reset(x86_core_base_machine_context *machine);
lib_status __real_x86_core_base_machine_destroy(x86_core_base_machine_context *machine);

lib_status __wrap_x86_core_base_machine_reset(x86_core_base_machine_context *machine)
{
    if (fail_reset) return LIB_STATUS_INTERNAL_ERROR;
    return __real_x86_core_base_machine_reset(machine);
}

lib_status __wrap_x86_core_base_machine_destroy(x86_core_base_machine_context *machine)
{
    if (fail_release) return LIB_STATUS_IO_ERROR;
    ++releases;
    return __real_x86_core_base_machine_destroy(machine);
}

int main(void)
{
    const myraidenii_core_board_config config = {
        .program_even = even_lane,
        .program_odd = odd_lane,
        .program_lane_bytes = MYRAIDENII_CORE_PROGRAM_LANE_BYTES
    };
    myraidenii_core_board *board = LIB_NULL;
    x86_core_base_machine_context *borrowed;

    fail_reset = fail_release = LIB_TRUE;
    lib_test_assert(myraidenii_core_board_create(&config, &board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(board != LIB_NULL && myraidenii_core_board_machine_get(board) != LIB_NULL);
    fail_reset = fail_release = LIB_FALSE;
    lib_test_assert(myraidenii_core_board_destroy(board) == LIB_STATUS_OK && releases == 1u);

    lib_test_assert(myraidenii_core_board_create(&config, &board) == LIB_STATUS_OK);
    borrowed = myraidenii_core_board_machine_get(board);
    fail_release = LIB_TRUE;
    lib_test_assert(myraidenii_core_board_destroy(board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(myraidenii_core_board_machine_get(board) == borrowed && releases == 1u);
    fail_release = LIB_FALSE;
    lib_test_assert(myraidenii_core_board_release_machine(board) == LIB_STATUS_OK);
    lib_test_assert(myraidenii_core_board_machine_get(board) == LIB_NULL);
    lib_test_assert(myraidenii_core_board_destroy(board) == LIB_STATUS_OK && releases == 2u);
    return 0;
}
