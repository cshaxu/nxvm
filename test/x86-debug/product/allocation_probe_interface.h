#ifndef X86_DEBUG_PRODUCT_TEST_ALLOCATION_PROBE_H
#define X86_DEBUG_PRODUCT_TEST_ALLOCATION_PROBE_H

#include "lib/types/scalar_interface.h"

void x86_debug_product_test_fail_next_allocation(void);
lib_size x86_debug_product_test_live(void);

#endif
