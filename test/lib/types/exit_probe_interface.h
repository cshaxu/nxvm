#ifndef LIB_TYPES_TEST_EXIT_PROBE_H
#define LIB_TYPES_TEST_EXIT_PROBE_H

#include "lib/types/process_interface.h"
#include "lib/types/test_interface.h"

static lib_u32 lib_types_test_exits;

static inline void lib_types_test_exit(lib_status status)
{
    lib_test_assert(status == LIB_STATUS_INTERNAL_ERROR);
    ++lib_types_test_exits;
}

#undef lib_process_exit_immediate
#define lib_process_exit_immediate lib_types_test_exit

#endif
