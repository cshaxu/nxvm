#ifndef EMULATOR_UI_INTERFACE_H
#define EMULATOR_UI_INTERFACE_H

#include "lib/console/console_interface.h"
#include "lib/kvm-types/event_interface.h"
#include "lib/kvm-types/frame_interface.h"
#include "lib/kvm-base/hotkey_interface.h"
#include "lib/types/scalar_interface.h"

typedef struct emulator_ui emulator_ui;

typedef enum emulator_ui_state {
    EMULATOR_UI_STATE_STOPPED,
    EMULATOR_UI_STATE_RUNNING,
    EMULATOR_UI_STATE_PAUSED,
    EMULATOR_UI_STATE_ERROR
} emulator_ui_state;

#define EMULATOR_UI_TOGGLE_INTERFACE "toggle-interface"
#define EMULATOR_UI_TOGGLE_FULLSCREEN "toggle-fullscreen"

typedef enum emulator_ui_selection {
    EMULATOR_UI_CONSOLE,
    EMULATOR_UI_WINDOW
} emulator_ui_selection;

typedef struct emulator_ui_presentation_plan {
    lib_bool window_enabled;
    lib_bool vm_console_enabled;
    lib_bool monitor_console_enabled;
} emulator_ui_presentation_plan;

/* UI owns the selection for its lifetime. Only the control thread uses it. */
const emulator_ui_selection *emulator_ui_get_selection(const emulator_ui *ui);
/* Only unhandled identifiers pass to the product. */
lib_status emulator_ui_handle_hotkey(emulator_ui *ui,
    const kvm_input_event *event, lib_bool *out_handled);
emulator_ui_presentation_plan emulator_ui_derive_presentation(
    emulator_ui_selection selection, lib_bool console_control,
    emulator_ui_state state, lib_bool frame_available, lib_bool graphics);

typedef enum emulator_ui_action {
    EMULATOR_UI_ACTION_NONE,
    EMULATOR_UI_ACTION_CREATE_WINDOW,
    EMULATOR_UI_ACTION_CREATE_VM_CONSOLE,
    EMULATOR_UI_ACTION_BIND_VM_CONSOLE,
    EMULATOR_UI_ACTION_BIND_MONITOR,
    EMULATOR_UI_ACTION_DESTROY_VM_CONSOLE,
    EMULATOR_UI_ACTION_DESTROY_WINDOW
} emulator_ui_action;

typedef enum emulator_ui_component {
    EMULATOR_UI_COMPONENT_WINDOW,
    EMULATOR_UI_COMPONENT_VM_CONSOLE
} emulator_ui_component;

typedef enum emulator_ui_event_kind {
    EMULATOR_UI_EVENT_KVM_INPUT,
    EMULATOR_UI_EVENT_MONITOR_LINE,
    EMULATOR_UI_EVENT_COMPONENT_COMPLETED,
    EMULATOR_UI_EVENT_BROKER_COMPLETED,
    EMULATOR_UI_EVENT_KVM_DELIVERY_FAILED,
    EMULATOR_UI_EVENT_CONSOLE_FAILED
} emulator_ui_event_kind;

typedef struct emulator_ui_event {
    emulator_ui_event_kind kind;
    lib_u32 run_generation;
    lib_bool monitor_line_rejected;
    union {
        kvm_input_event kvm;
        lib_console_line line;
        struct { emulator_ui_component component; lib_bool exists; } component;
        lib_bool broker_vm_console_current;
        struct { lib_u64 source_identity; lib_status status; } delivery_failure;
    } value;
} emulator_ui_event;

typedef lib_bool (*emulator_ui_event_sink)(void *context, const emulator_ui_event *event);

typedef struct emulator_ui_options {
    void *event_context;
    emulator_ui_event_sink event_sink;
    kvm_hotkey_registry hotkeys;
    const char *running_window_title;
    const char *paused_window_title;
    /* Product-owned text shown by a raw Console while graphics runs beside it. */
    const char *graphics_console_status_text;
    lib_bool keep_mouse_capture_on_unfocus;
    kvm_window_content_policy content_policy;
    struct kvm_publisher *publisher;
    /* Seed the Window preference without changing Console selection. */
    lib_bool initial_full_screen;
} emulator_ui_options;

lib_status emulator_ui_create(const emulator_ui_options *options, emulator_ui **out_ui);
/* Stop the producer first. Every normal return consumes ui and quiesces its
 * callbacks, including when independent resource cleanup reports an error. */
lib_status emulator_ui_destroy(emulator_ui *ui);
void emulator_ui_set_run_generation(emulator_ui *ui, lib_u32 run_generation);
lib_status emulator_ui_apply_action(emulator_ui *ui, emulator_ui_action action,
    emulator_ui_state state);
lib_status emulator_ui_set_state(emulator_ui *ui, emulator_ui_state state);
/* Pure producer callback: reads immutable UI options, fills an executor-owned
 * slot, performs no host I/O. Stop the producer before destroying UI. */
lib_status emulator_ui_produce_console_status(void *context, kvm_console_text_frame *frame);
/* Borrow both producer exchanges until their consumers have been destroyed. */
lib_bool emulator_ui_read_presentation(emulator_ui *ui, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics);
lib_status emulator_ui_publish_frame(emulator_ui *ui, lib_bool graphics, lib_u32 sequence,
    lib_bool window_actual, lib_bool vm_console_current,
    lib_bool console_status_surface);
/* Consume one pending snapshot from the matching live Window. */
lib_bool emulator_ui_take_viewport(emulator_ui *ui, lib_u64 source_identity,
    kvm_window_viewport *out_viewport);
lib_status emulator_ui_release_window_mouse(emulator_ui *ui);
lib_status emulator_ui_write_monitor(emulator_ui *ui, const char *text);
lib_status emulator_ui_request_monitor_line(emulator_ui *ui);
lib_status emulator_ui_cancel_monitor_line(emulator_ui *ui, lib_bool *out_completed);

#endif
