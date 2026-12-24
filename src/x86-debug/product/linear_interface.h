#ifndef X86_DEBUG_LINEAR_INTERFACE_H
#define X86_DEBUG_LINEAR_INTERFACE_H

#include "x86-debug/product/protocol_interface.h"

/* Read or write guest bytes in bus order. Stop at the first error.
 * The response is zero-initialized by the protocol dispatch owner. */
typedef lib_status (*x86_debug_linear_access)(void *context, lib_u32 address,
    lib_u8 *data, lib_u8 size, lib_bool write);

lib_status x86_debug_linear_execute(x86_debug_linear_access access, void *context,
    const x86_debug_request *request, x86_debug_response *result);

#endif
