#ifndef LIB_TYPES_TEST_GUARD_INTERFACE_H
#define LIB_TYPES_TEST_GUARD_INTERFACE_H
#include "lib/types/scalar_interface.h"

lib_u8 *lib_types_test_guard_create(lib_size *out_size);
void lib_types_test_guard_destroy(lib_u8 *pages, lib_size size);
#endif
