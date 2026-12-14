#include "lib/types/test.h"
#include "x86-core-base/executor_interface.h"

int main(void)
{
    x86_core_region pages[] = {
        {0u, 4096u, 4096u, LIB_TRUE},
        {4096u, 4096u, 8192u, LIB_FALSE}
    };
    x86_core_plan plan = {.regions = pages, .count = 2u};

    lib_test_assert(x86_core_plan_valid(&plan));
    pages[1].address = 0u;
    lib_test_assert(!x86_core_plan_valid(&plan));
    pages[1].address = 0xfffff000u;
    lib_test_assert(x86_core_plan_valid(&plan));
    pages[1].bytes = 8192u;
    lib_test_assert(!x86_core_plan_valid(&plan));
    pages[1].bytes = 4096u;
    ++pages[1].backing;
    lib_test_assert(!x86_core_plan_valid(&plan));
    return 0;
}
