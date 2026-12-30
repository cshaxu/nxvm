#include "dll-raidenii/core/board_interface.h"

#include "lib/types/test_interface.h"

static lib_u8 dll_raidenii_test_core_even_lane[DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_u8 dll_raidenii_test_core_odd_lane[DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES];
static lib_bool dll_raidenii_test_core_fail_reset;
static lib_bool dll_raidenii_test_core_fail_release;
static lib_u32 dll_raidenii_test_core_releases;

lib_status __real_x86_core_base_machine_reset(x86_core_base_machine_context *machine);
lib_status __real_x86_core_base_machine_destroy(x86_core_base_machine_context *machine);

lib_status __wrap_x86_core_base_machine_reset(x86_core_base_machine_context *machine)
{
    if (dll_raidenii_test_core_fail_reset) return LIB_STATUS_INTERNAL_ERROR;
    return __real_x86_core_base_machine_reset(machine);
}

lib_status __wrap_x86_core_base_machine_destroy(x86_core_base_machine_context *machine)
{
    if (dll_raidenii_test_core_fail_release) return LIB_STATUS_IO_ERROR;
    ++dll_raidenii_test_core_releases;
    return __real_x86_core_base_machine_destroy(machine);
}

int main(void)
{
    const dll_raidenii_core_board_config config = {
        .program_even = dll_raidenii_test_core_even_lane,
        .program_odd = dll_raidenii_test_core_odd_lane,
        .program_lane_bytes = DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES
    };
    dll_raidenii_core_board *board = LIB_NULL;
    x86_core_base_machine_context *borrowed;

    dll_raidenii_test_core_fail_reset = dll_raidenii_test_core_fail_release = LIB_TRUE;
    lib_test_assert(dll_raidenii_core_board_create(&config, &board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(board != LIB_NULL && dll_raidenii_core_board_machine_get(board) != LIB_NULL);
    dll_raidenii_test_core_fail_reset = dll_raidenii_test_core_fail_release = LIB_FALSE;
    lib_test_assert(dll_raidenii_core_board_destroy(board) == LIB_STATUS_OK && dll_raidenii_test_core_releases == 1u);

    lib_test_assert(dll_raidenii_core_board_create(&config, &board) == LIB_STATUS_OK);
    borrowed = dll_raidenii_core_board_machine_get(board);
    dll_raidenii_test_core_fail_release = LIB_TRUE;
    lib_test_assert(dll_raidenii_core_board_destroy(board) == LIB_STATUS_IO_ERROR);
    lib_test_assert(dll_raidenii_core_board_machine_get(board) == borrowed && dll_raidenii_test_core_releases == 1u);
    dll_raidenii_test_core_fail_release = LIB_FALSE;
    lib_test_assert(dll_raidenii_core_board_release_machine(board) == LIB_STATUS_OK);
    lib_test_assert(dll_raidenii_core_board_machine_get(board) == LIB_NULL);
    lib_test_assert(dll_raidenii_core_board_destroy(board) == LIB_STATUS_OK && dll_raidenii_test_core_releases == 2u);
    return 0;
}
