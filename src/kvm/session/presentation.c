#include "kvm/session/session_interface.h"

kvm_session_surface_action kvm_session_next_action(kvm_session_route desired, lib_bool active,
    lib_bool window_live, lib_bool console_live, lib_bool console_bound)
{
    /* Settle Console ownership before activating a newly created Window. */
    if (desired.console != KVM_SESSION_CONSOLE_UNUSED) {
        if (!console_live) return KVM_SESSION_SURFACE_CREATE_CONSOLE;
        if (!console_bound) return KVM_SESSION_SURFACE_ATTACH_CONSOLE;
    } else {
        if (console_bound) return KVM_SESSION_SURFACE_DETACH_CONSOLE;
        if (console_live) return KVM_SESSION_SURFACE_DESTROY_CONSOLE;
    }
    /* A frozen display can keep a live Window but cannot create one. */
    if (desired.window_enabled && !window_live && active) return KVM_SESSION_SURFACE_CREATE_WINDOW;
    if (!desired.window_enabled && window_live) return KVM_SESSION_SURFACE_DESTROY_WINDOW;
    return KVM_SESSION_SURFACE_NONE;
}
