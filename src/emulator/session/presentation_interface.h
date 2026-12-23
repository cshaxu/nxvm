#ifndef EMULATOR_PRESENTATION_INTERFACE_H
#define EMULATOR_PRESENTATION_INTERFACE_H

#include "emulator/session/session_interface.h"
#include "lib/console/console_interface.h"
#include "kvm/types/event_interface.h"
#include "kvm/types/frame_interface.h"
#include "kvm/session/session_interface.h"
#include "lib/types/scalar_interface.h"

typedef struct emulator_presentation emulator_presentation;

typedef struct emulator_presentation_plan {
    lib_bool window_enabled;
    lib_bool vm_console_enabled;
    lib_bool monitor_console_enabled;
} emulator_presentation_plan;

/* Only the serialized Session consumer controls this frontend. */
kvm_session *emulator_presentation_kvm(const emulator_presentation *ui);
emulator_presentation_plan emulator_session_derive_presentation(
    kvm_session_selection selection, lib_bool console_control,
    emulator_session_machine_state state, lib_bool frame_available, lib_bool graphics);

typedef enum emulator_presentation_action {
    EMULATOR_PRESENTATION_ACTION_NONE,
    EMULATOR_PRESENTATION_ACTION_CREATE_WINDOW,
    EMULATOR_PRESENTATION_ACTION_CREATE_VM_CONSOLE,
    EMULATOR_PRESENTATION_ACTION_BIND_VM_CONSOLE,
    EMULATOR_PRESENTATION_ACTION_BIND_MONITOR,
    EMULATOR_PRESENTATION_ACTION_DESTROY_VM_CONSOLE,
    EMULATOR_PRESENTATION_ACTION_DESTROY_WINDOW
} emulator_presentation_action;

typedef enum emulator_presentation_component {
    EMULATOR_PRESENTATION_COMPONENT_WINDOW,
    EMULATOR_PRESENTATION_COMPONENT_VM_CONSOLE
} emulator_presentation_component;

typedef enum emulator_presentation_event_kind {
    EMULATOR_PRESENTATION_EVENT_KVM_INPUT,
    EMULATOR_PRESENTATION_EVENT_MONITOR_LINE,
    EMULATOR_PRESENTATION_EVENT_COMPONENT_COMPLETED,
    EMULATOR_PRESENTATION_EVENT_BROKER_COMPLETED,
    EMULATOR_PRESENTATION_EVENT_KVM_DELIVERY_FAILED,
    EMULATOR_PRESENTATION_EVENT_CONSOLE_FAILED
} emulator_presentation_event_kind;

typedef struct emulator_presentation_event {
    emulator_presentation_event_kind kind;
    lib_u32 run_generation;
    lib_bool monitor_line_rejected;
    lib_bool from_console;
    union {
        kvm_input_event kvm;
        lib_console_line line;
        struct { emulator_presentation_component component; lib_bool exists; } component;
        lib_bool broker_vm_console_current;
        struct { lib_u64 source_identity; lib_status status; } delivery_failure;
    } value;
} emulator_presentation_event;

typedef lib_bool (*emulator_presentation_event_sink)(void *context, const emulator_presentation_event *event);

typedef struct emulator_presentation_options {
    void *event_context;
    emulator_presentation_event_sink event_sink;
    kvm_hotkey_registry hotkeys;
    const char *running_window_title;
    const char *paused_window_title;
    /* Product-owned text shown by a raw Console while graphics runs beside it. */
    const char *graphics_console_status_text;
    lib_bool keep_mouse_capture_on_unfocus;
    kvm_window_content_policy content_policy;
    struct kvm_publisher *publisher;
    kvm_session_selection display;
    lib_bool full_screen;
} emulator_presentation_options;

lib_status emulator_presentation_create(const emulator_presentation_options *options, emulator_presentation **out_ui);
/* Stop the producer first. Every normal return consumes ui and quiesces its
 * callbacks, including when independent resource cleanup reports an error. */
lib_status emulator_presentation_destroy(emulator_presentation *ui);
void emulator_presentation_set_run_generation(emulator_presentation *ui, lib_u32 run_generation);
lib_status emulator_presentation_apply_action(emulator_presentation *ui, emulator_presentation_action action,
    emulator_session_machine_state state);
lib_status emulator_presentation_set_state(emulator_presentation *ui, emulator_session_machine_state state);
/* Pure producer callback: reads immutable UI options, fills an executor-owned
 * slot, performs no host I/O. Stop the producer before destroying UI. */
lib_status emulator_presentation_produce_console_status(void *context, kvm_console_text_frame *frame);
/* Borrow both producer exchanges until their consumers have been destroyed. */
lib_bool emulator_presentation_observe(emulator_presentation *ui, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics);
lib_status emulator_presentation_publish_frame(emulator_presentation *ui, lib_bool graphics, lib_u32 sequence,
    lib_bool window_actual, lib_bool vm_console_current,
    lib_bool console_status_surface);
lib_status emulator_presentation_write_monitor(emulator_presentation *ui, const char *text);
lib_status emulator_presentation_request_monitor_line(emulator_presentation *ui);
lib_status emulator_presentation_cancel_monitor_line(emulator_presentation *ui, lib_bool *out_completed);

#endif
