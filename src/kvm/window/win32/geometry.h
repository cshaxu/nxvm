#ifndef KVM_WIN32_GEOMETRY_H
#define KVM_WIN32_GEOMETRY_H

#include "lib/types/scalar_interface.h"

#include "lib/types/os_window_interface.h"

#include "kvm/window/layout.h"

/* Native rectangle marshalling only; all arithmetic belongs to geometry.c. */
static inline kvm_window_rect kvm_win32_rect_value(const lib_win32_rect *r)
{
    return (kvm_window_rect) { r->left, r->top, r->right, r->bottom };
}
static inline void kvm_win32_rect_store(lib_win32_rect *to, const kvm_window_rect *r)
{
    to->left = r->left;
    to->top = r->top;
    to->right = r->right;
    to->bottom = r->bottom;
}
kvm_window_snap kvm_win32_snap_state(lib_win32_hwnd window);
lib_status kvm_win32_constrain_sizing(kvm_window_state *state, lib_win32_wparam edge,
    lib_win32_rect *outer, lib_u32 source_width, lib_u32 source_height);
#endif
