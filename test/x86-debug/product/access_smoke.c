#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/linear_interface.h"

static lib_u8 x86_debug_product_test_memory[] = {1, 1, 1, 2, 3, 4};
static lib_u32 x86_debug_product_test_calls;
static lib_u32 x86_debug_product_test_fail_at;

static lib_status x86_debug_product_test_access_bytes(void *context, lib_u32 address, lib_u8 *data,
    lib_u8 size, lib_bool write)
{
    lib_test_assert(context == x86_debug_product_test_memory && address <= sizeof(x86_debug_product_test_memory) - size);
    if (++x86_debug_product_test_calls == x86_debug_product_test_fail_at) return LIB_STATUS_INVALID_STATE;
    if (write) lib_memory_copy(x86_debug_product_test_memory + address, data, size);
    else lib_memory_copy(data, x86_debug_product_test_memory + address, size);
    return LIB_STATUS_OK;
}

static lib_status x86_debug_product_test_execute(x86_debug_request request, x86_debug_response *out_response)
{
    x86_debug_product_test_calls = 0;
    *out_response = (x86_debug_response){0};
    return x86_debug_linear_execute(x86_debug_product_test_access_bytes, x86_debug_product_test_memory, &request, out_response);
}

int main(void)
{
    x86_debug_response result;
    x86_debug_request q = {.operation = X86_DEBUG_SEARCH_LINEAR, .bytes = 2,
        .windows = 3, .data = {1, 1}};
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_OK && x86_debug_product_test_calls == 3 && result.value == 3);
    q.address = LIB_UINT32_MAX - 1u;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.address = 2;
    q.windows = 0;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.windows = X86_DEBUG_SEARCH_WINDOWS + 1u;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.operation = X86_DEBUG_MOVE_LINEAR;
    q.second_address = LIB_UINT32_MAX;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.operation = X86_DEBUG_COMPARE_LINEAR;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.operation = X86_DEBUG_MOVE_LINEAR;
    q.second_address = 3;
    q.bytes = 3;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_OK && x86_debug_product_test_calls == 6);
    lib_test_assert(x86_debug_product_test_memory[3] == 1 && x86_debug_product_test_memory[4] == 2 && x86_debug_product_test_memory[5] == 3);
    q.operation = X86_DEBUG_COMPARE_LINEAR;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_OK && result.bytes == 3);
    const lib_u8 pairs[] = {1, 1, 1, 2, 2, 3};
    lib_test_assert(!lib_memory_compare(result.data, pairs, sizeof(pairs)));
    q.operation = X86_DEBUG_FILL_LINEAR;
    q.data[0] = q.data[1] = q.data[2] = 9;
    x86_debug_product_test_fail_at = 2;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_STATE && x86_debug_product_test_calls == 2);
    lib_test_assert(x86_debug_product_test_memory[2] == 9 && x86_debug_product_test_memory[3] == 1 && x86_debug_product_test_memory[4] == 2);
    x86_debug_product_test_fail_at = 0;
    q.operation = X86_DEBUG_DUMP_LINEAR;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_OK && result.bytes == 3);
    lib_test_assert(!lib_memory_compare(result.data, x86_debug_product_test_memory + 2, 3));
    q.bytes = X86_DEBUG_TRANSFER_BYTES + 1u;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.bytes = 0;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    q.address = LIB_UINT32_MAX;
    q.bytes = 2u;
    lib_test_assert(x86_debug_product_test_execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !x86_debug_product_test_calls);
    return 0;
}
