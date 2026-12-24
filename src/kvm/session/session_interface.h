#ifndef KVM_SESSION_INTERFACE_H
#define KVM_SESSION_INTERFACE_H

#include "lib/console/console_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "kvm/types/event_interface.h"
#include "kvm/types/frame_interface.h"

typedef struct kvm_session kvm_session;
struct kvm_base_publisher;

typedef enum kvm_session_action {
    KVM_SESSION_ACTION_UNHANDLED,
    KVM_SESSION_ACTION_INTERFACE,
    KVM_SESSION_ACTION_FULLSCREEN,
    KVM_SESSION_ACTION_RELEASE_MOUSE
} kvm_session_action;

typedef enum kvm_session_console_usage {
    KVM_SESSION_CONSOLE_UNUSED,
    KVM_SESSION_CONSOLE_TEXT,
    KVM_SESSION_CONSOLE_STATUS
} kvm_session_console_usage;

typedef struct kvm_session_route {
    lib_bool window_enabled;
    kvm_session_console_usage console;
} kvm_session_route;

typedef enum kvm_session_activity {
    KVM_SESSION_INACTIVE,
    KVM_SESSION_ACTIVE,
    KVM_SESSION_FROZEN
} kvm_session_activity;

typedef enum kvm_session_surface_action {
    KVM_SESSION_SURFACE_NONE,
    KVM_SESSION_SURFACE_CREATE_WINDOW,
    KVM_SESSION_SURFACE_DESTROY_WINDOW,
    KVM_SESSION_SURFACE_CREATE_CONSOLE,
    KVM_SESSION_SURFACE_DESTROY_CONSOLE,
    KVM_SESSION_SURFACE_ATTACH_CONSOLE,
    KVM_SESSION_SURFACE_DETACH_CONSOLE
} kvm_session_surface_action;

/* Resolve display capabilities before the owner applies its Console policy. */
static inline kvm_session_route kvm_session_route_for(kvm_types_session_selection selection,
    kvm_session_activity activity, lib_bool available, lib_bool graphics)
{
    kvm_session_route route = {
        .window_enabled = activity != KVM_SESSION_INACTIVE &&
            (selection == KVM_TYPES_SESSION_WINDOW || graphics)
    };
    if (activity == KVM_SESSION_ACTIVE && selection == KVM_TYPES_SESSION_CONSOLE && available)
        route.console = graphics ? KVM_SESSION_CONSOLE_STATUS : KVM_SESSION_CONSOLE_TEXT;
    return route;
}

kvm_session_surface_action kvm_session_next_action(kvm_session_route desired, lib_bool active,
    lib_bool window_live, lib_bool console_live, lib_bool console_bound);

typedef struct kvm_session_options {
    kvm_base_component_delivery delivery;
    kvm_window_options window;
    kvm_console_options console;
    /* Independent startup preferences. A zero initializer selects Console and windowed mode. */
    kvm_types_session_selection display;
    lib_bool full_screen;
} kvm_session_options;

/* Serialize on the host control thread. Sinks only enqueue, including during teardown.
 * Both arguments are required. Creation copies the options and clears the output
 * on allocation failure. Each leaf validates its sinks when it is created. */
lib_status kvm_session_create(const kvm_session_options *options, kvm_session **out_kvm);
lib_status kvm_session_destroy(kvm_session *kvm);
const kvm_types_session_selection *kvm_session_get_selection(const kvm_session *kvm);
/* Classify a registered action before constructing a session. */
kvm_session_action kvm_session_classify_hotkey(const lib_u8 *identifier);
lib_status kvm_session_handle_hotkey(kvm_session *kvm,
    const kvm_types_input_event *event, lib_bool *out_handled);

/* Restoring fullscreen may fail after creation. Destroy the window before retrying. */
lib_status kvm_session_create_window(kvm_session *kvm, const char *title, lib_bool frozen);
lib_status kvm_session_create_console(kvm_session *kvm);
lib_status kvm_session_destroy_window(kvm_session *kvm);
lib_status kvm_session_destroy_console(kvm_session *kvm);
/* Borrow for raw binding. Detach the broker before destroying the Console. */
lib_console *kvm_session_console(kvm_session *kvm);
lib_status kvm_session_set_title(kvm_session *kvm, const char *title);
lib_status kvm_session_set_frozen(kvm_session *kvm, lib_bool frozen);
lib_status kvm_session_release_window_mouse(kvm_session *kvm);
lib_bool kvm_session_take_viewport(kvm_session *kvm, lib_u64 source_identity,
    kvm_types_window_viewport *out_viewport);
lib_status kvm_session_request_ack(kvm_session *kvm, kvm_types_session_selection target);

/* The leaves borrow exchanges until destruction. Destroy both before replacing
 * the source or detaching it with NULL. Each notification consumes latest. */
lib_status kvm_session_bind_publisher(kvm_session *kvm, struct kvm_base_publisher *publisher);

/* Report content and the current raw Console grant. Session selects the Window. */
typedef struct kvm_session_frame_publication {
    lib_u32 sequence;
    lib_bool graphics;
    lib_bool console_current;
} kvm_session_frame_publication;

lib_status kvm_session_publish_frame(kvm_session *kvm, kvm_session_frame_publication frame);

#endif
