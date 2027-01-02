#ifndef X86_DEBUG_PRODUCT_TEST_OBSERVE_PROBE_H
#define X86_DEBUG_PRODUCT_TEST_OBSERVE_PROBE_H

#include "lib/types/test_interface.h"
#include "x86-debug/product/debug_interface.h"

static x86_debug_machine_state x86_debug_product_test_observed_state;
static lib_status x86_debug_product_test_observe(x86_debug *debug, x86_debug_machine_state state,
    lib_status status, x86_debug_result *out_result)
{
    lib_test_assert(status == LIB_STATUS_OK);
    x86_debug_product_test_observed_state = state;
    return x86_debug_observe_machine(debug, state, status, out_result);
}

#define x86_debug_observe_machine x86_debug_product_test_observe

#endif
