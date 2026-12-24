#include "lib/types/memory_interface.h"
#include "x86-debug/product/linear_interface.h"

static lib_status debug_search_linear(x86_debug_linear_access access, void *context,
    const x86_debug_request *request, x86_debug_response *result)
{
    lib_u8 sample[X86_DEBUG_BYTES];
    if (!request->windows || request->windows > X86_DEBUG_SEARCH_WINDOWS ||
        request->windows - 1u > LIB_UINT32_MAX - request->address - (request->bytes - 1u))
        return LIB_STATUS_INVALID_ARGUMENT;

    for (lib_u32 i = 0; i < request->windows; ++i) {
        lib_status status = access(context, request->address + i, sample, request->bytes, LIB_FALSE);
        if (status != LIB_STATUS_OK) return status;
        if (!lib_memory_compare(sample, request->data, request->bytes))
            result->value |= 1u << i;
    }
    return LIB_STATUS_OK;
}

/* Preserve byte ordering and the successful prefix on a bus fault. */
static lib_status debug_transfer_linear(x86_debug_linear_access access, void *context,
    const x86_debug_request *request, x86_debug_response *result)
{
    const lib_bool move = request->operation == X86_DEBUG_MOVE_LINEAR;
    const lib_bool compare = request->operation == X86_DEBUG_COMPARE_LINEAR;
    const lib_bool reverse = move && request->second_address > request->address;
    const lib_u32 last = request->bytes - 1u;
    if (request->bytes > X86_DEBUG_TRANSFER_BYTES ||
        ((compare || move) && last > LIB_UINT32_MAX - request->second_address))
        return LIB_STATUS_INVALID_ARGUMENT;

    for (lib_u32 i = 0; i < request->bytes; ++i) {
        const lib_u32 offset = reverse ? last - i : i;
        lib_u8 *byte = &result->data[compare ? 2u * i : i];
        lib_status status;
        if (request->operation == X86_DEBUG_FILL_LINEAR) {
            *byte = request->data[i];
            status = access(context, request->address + i, byte, 1u, LIB_TRUE);
        } else {
            status = access(context, request->address + offset, byte, 1u, LIB_FALSE);
            if (status != LIB_STATUS_OK) return status;
            if (move)
                status = access(context, request->second_address + offset, byte, 1u, LIB_TRUE);
            else if (compare)
                status = access(context, request->second_address + i, byte + 1, 1u, LIB_FALSE);
        }
        if (status != LIB_STATUS_OK) return status;
    }
    result->bytes = request->bytes;
    return LIB_STATUS_OK;
}

lib_status x86_debug_linear_execute(x86_debug_linear_access access, void *context,
    const x86_debug_request *request, x86_debug_response *result)
{
    if (!request->bytes || request->bytes > X86_DEBUG_BYTES ||
        request->bytes - 1u > LIB_UINT32_MAX - request->address)
        return LIB_STATUS_INVALID_ARGUMENT;
    switch (request->operation) {
    case X86_DEBUG_SEARCH_LINEAR:
        return debug_search_linear(access, context, request, result);
    case X86_DEBUG_DUMP_LINEAR:
    case X86_DEBUG_COMPARE_LINEAR:
    case X86_DEBUG_MOVE_LINEAR:
    case X86_DEBUG_FILL_LINEAR:
        return debug_transfer_linear(access, context, request, result);
    default:
        return LIB_STATUS_INVALID_ARGUMENT;
    }
}
