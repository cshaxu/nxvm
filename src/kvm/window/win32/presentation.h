#ifndef KVM_WINDOW_WIN32_PRESENTATION_H
#define KVM_WINDOW_WIN32_PRESENTATION_H

#include "kvm/window/win32/context.h"
#include "kvm/window/presentation.h"

#define WIN32_WINDOW_CURSOR_TIMER 1u

void win32_window_begin_sizing(lib_win32_hwnd window, kvm_win32_window_context *context);
lib_status win32_window_destroy_surface(kvm_win32_surface *surface);
void win32_window_present(lib_win32_hwnd window, kvm_win32_window_context *context);

#endif
