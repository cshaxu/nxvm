#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-debug/product/linear_interface.h"

static lib_u8 memory[] = {1, 1, 1, 2, 3, 4};
static lib_u32 calls;
static lib_u32 fail_at;

static lib_status access_bytes(void *context, lib_u32 address, lib_u8 *data,
    lib_u8 size, lib_bool write)
{
    lib_test_assert(context == memory && address <= sizeof(memory) - size);
    if (++calls == fail_at) return LIB_STATUS_INVALID_STATE;
    if (write) lib_memory_copy(memory + address, data, size);
    else lib_memory_copy(data, memory + address, size);
    return LIB_STATUS_OK;
}

static lib_status execute(x86_debug_request request, x86_debug_response *result)
{
    calls = 0;
    *result = (x86_debug_response){0};
    return x86_debug_linear_execute(access_bytes, memory, &request, result);
}

int main(void)
{
    x86_debug_response result;
    x86_debug_request q = {.operation = X86_DEBUG_SEARCH_LINEAR, .bytes = 2,
        .windows = 3, .data = {1, 1}};
    lib_test_assert(execute(q, &result) == LIB_STATUS_OK && calls == 3 && result.value == 3);
    q.address = LIB_UINT32_MAX - 1u;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !calls);
    q.address = 2;
    q.windows = 0;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !calls);
    q.operation = X86_DEBUG_MOVE_LINEAR;
    q.second_address = LIB_UINT32_MAX;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !calls);
    q.second_address = 3;
    q.bytes = 3;
    lib_test_assert(execute(q, &result) == LIB_STATUS_OK && calls == 6);
    lib_test_assert(memory[3] == 1 && memory[4] == 2 && memory[5] == 3);
    q.operation = X86_DEBUG_COMPARE_LINEAR;
    lib_test_assert(execute(q, &result) == LIB_STATUS_OK && result.bytes == 3);
    const lib_u8 pairs[] = {1, 1, 1, 2, 2, 3};
    lib_test_assert(!lib_memory_compare(result.data, pairs, sizeof(pairs)));
    q.operation = X86_DEBUG_FILL_LINEAR;
    q.data[0] = q.data[1] = q.data[2] = 9;
    fail_at = 2;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_STATE && calls == 2);
    lib_test_assert(memory[2] == 9 && memory[3] == 1 && memory[4] == 2);
    fail_at = 0;
    q.operation = X86_DEBUG_DUMP_LINEAR;
    lib_test_assert(execute(q, &result) == LIB_STATUS_OK && result.bytes == 3);
    lib_test_assert(!lib_memory_compare(result.data, memory + 2, 3));
    q.bytes = X86_DEBUG_TRANSFER_BYTES + 1u;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !calls);
    q.bytes = 0;
    lib_test_assert(execute(q, &result) == LIB_STATUS_INVALID_ARGUMENT && !calls);
    return 0;
}
