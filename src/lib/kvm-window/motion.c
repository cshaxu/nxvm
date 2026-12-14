#include "lib/kvm-window/motion.h"

lib_bool kvm_window_motion_move(kvm_window_motion *mouse, lib_i32 x, lib_i32 y, lib_i32 client_width, lib_i32 client_height,
    lib_u32 content_width, lib_u32 content_height, lib_i32 *dx, lib_i32 *dy)
{
    if (mouse == LIB_NULL || dx == LIB_NULL || dy == LIB_NULL) return LIB_FALSE;
    *dx = mouse->valid ? x - mouse->x : 0;
    *dy = mouse->valid ? y - mouse->y : 0;
    mouse->x = x;
    mouse->y = y;
    mouse->valid = LIB_TRUE;
    return kvm_window_motion_scale(mouse, *dx, *dy, client_width, client_height,
        content_width, content_height, dx, dy);
}

static lib_bool kvm_window_scale_axis(lib_i32 *delta, lib_i32 client, lib_u32 content,
    lib_i64 *remainder)
{
    if (client <= 0 || content == 0u) return LIB_TRUE;
    lib_i64 total = (lib_i64)*delta * content + *remainder;
    lib_i64 scaled = total / client;
    if (scaled > LIB_INT32_MAX || scaled < LIB_INT32_MIN) return LIB_FALSE;
    *delta = (lib_i32)scaled;
    *remainder = total % client;
    return LIB_TRUE;
}

lib_bool kvm_window_motion_scale(kvm_window_motion *mouse, lib_i32 x, lib_i32 y,
    lib_i32 client_width, lib_i32 client_height, lib_u32 content_width,
    lib_u32 content_height, lib_i32 *dx, lib_i32 *dy)
{
    if (mouse == LIB_NULL || dx == LIB_NULL || dy == LIB_NULL) return LIB_FALSE;
    *dx = x; *dy = y;
    if (mouse->client_width != client_width || mouse->content_width != content_width)
        mouse->remainder_x = 0;
    if (mouse->client_height != client_height || mouse->content_height != content_height)
        mouse->remainder_y = 0;
    mouse->client_width = client_width; mouse->client_height = client_height;
    mouse->content_width = content_width; mouse->content_height = content_height;
    return kvm_window_scale_axis(dx, client_width, content_width, &mouse->remainder_x) &&
        kvm_window_scale_axis(dy, client_height, content_height, &mouse->remainder_y);
}
