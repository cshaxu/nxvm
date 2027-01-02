#include "allocation_probe_interface.h"
#include "../../lib/types/allocation_interface.h"
#include "x86-debug/product/command.c"

void x86_debug_product_test_fail_next_allocation(void)
{
    lib_types_test_memory.fail_at = lib_types_test_memory.attempts + 1u;
}

lib_size x86_debug_product_test_live(void)
{
    return lib_types_test_live();
}
