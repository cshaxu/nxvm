#ifndef KVM_WINDOW_WIN32_PRESENTATION_H
#define KVM_WINDOW_WIN32_PRESENTATION_H

#include "lib/kvm-window/win32/context.h"

#define WIN32_WINDOW_CURSOR_BLINK_INTERVAL_MS 250u
#define WIN32_WINDOW_CURSOR_TIMER 1u

void win32_window_begin_sizing(lib_win32_hwnd window, kvm_win32_window_context *context);
/* Always supplies input bounds. Returns whether a frame can be painted. */
lib_bool win32_window_display_rect(const kvm_win32_window_context *context,
    kvm_window_rect *display);
lib_status win32_window_destroy_surface(kvm_win32_surface *surface);
lib_bool win32_window_invalidate(lib_win32_hwnd window,
    kvm_win32_window_context *context, const lib_win32_rect *rect);
void win32_window_advance_cursor_blink(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_consume_frame(lib_win32_hwnd window,
    kvm_win32_window_context *context);
void win32_window_present(lib_win32_hwnd window, kvm_win32_window_context *context);

#endif
