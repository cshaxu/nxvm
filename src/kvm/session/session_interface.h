#ifndef KVM_SESSION_INTERFACE_H
#define KVM_SESSION_INTERFACE_H

#include "lib/console/console_interface.h"
#include "kvm/console/console_interface.h"
#include "kvm/window/window_interface.h"
#include "kvm/types/event_interface.h"
#include "kvm/types/frame_interface.h"

typedef struct kvm_session kvm_session;
struct kvm_publisher;

typedef struct kvm_session_options {
    kvm_window_options window;
    kvm_console_options console;
    /* Independent startup preferences. A zero initializer selects Console and windowed mode. */
    kvm_session_selection display;
    lib_bool full_screen;
} kvm_session_options;

/* Serialize on the host control thread. Sinks only enqueue, including during teardown.
 * Both arguments are required. Creation copies the options and clears the output
 * on allocation failure. Each leaf validates its sinks when it is created. */
lib_status kvm_session_create(const kvm_session_options *options, kvm_session **out_kvm);
lib_status kvm_session_destroy(kvm_session *kvm);
const kvm_session_selection *kvm_session_get_selection(const kvm_session *kvm);
lib_status kvm_session_handle_hotkey(kvm_session *kvm,
    const kvm_input_event *event, lib_bool *out_handled);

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
    kvm_window_viewport *out_viewport);
lib_status kvm_session_request_ack(kvm_session *kvm, kvm_session_selection target);

/* The leaves borrow exchanges until destruction. Destroy both before replacing
 * the source or detaching it with NULL. Each notification consumes latest. */
lib_status kvm_session_bind_publisher(kvm_session *kvm, struct kvm_publisher *publisher);
lib_status kvm_session_publish_frame(kvm_session *kvm, lib_u32 sequence,
    lib_bool window, lib_bool console);

#endif
