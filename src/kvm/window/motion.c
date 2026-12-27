#include "kvm/window/worker.h"

void kvm_window_reset_motion(kvm_window_state *state)
{
    state->motion = (kvm_window_motion){0};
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

lib_bool kvm_window_motion_move(kvm_window_state *state, lib_bool absolute,
    lib_i32 x, lib_i32 y, lib_i32 client_width, lib_i32 client_height,
    lib_u32 content_width, lib_u32 content_height, lib_i32 *out_dx, lib_i32 *out_dy)
{
    kvm_window_motion *mouse = &state->motion;
    *out_dx = x; *out_dy = y;
    if (absolute) {
        *out_dx = mouse->valid ? x - mouse->x : 0;
        *out_dy = mouse->valid ? y - mouse->y : 0;
        mouse->x = x;
        mouse->y = y;
        mouse->valid = LIB_TRUE;
    }
    if (mouse->client_width != client_width || mouse->content_width != content_width)
        mouse->remainder_x = 0;
    if (mouse->client_height != client_height || mouse->content_height != content_height)
        mouse->remainder_y = 0;
    mouse->client_width = client_width; mouse->client_height = client_height;
    mouse->content_width = content_width; mouse->content_height = content_height;
    return kvm_window_scale_axis(out_dx, client_width, content_width, &mouse->remainder_x) &&
        kvm_window_scale_axis(out_dy, client_height, content_height, &mouse->remainder_y);
}
