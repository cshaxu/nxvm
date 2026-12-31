#ifndef EMULATOR_SESSION_PRESENTATION_INTERFACE_H
#define EMULATOR_SESSION_PRESENTATION_INTERFACE_H

#include "emulator/session/session_interface.h"
#include "lib/console/console_interface.h"
#include "kvm/types/event_interface.h"
#include "kvm/types/frame_interface.h"
#include "kvm/session/session_interface.h"
#include "lib/types/scalar_interface.h"

typedef struct emulator_session_presentation emulator_session_presentation;

/* Only the serialized Session consumer controls this frontend. State and frame
 * operations require a live presentation. Destroy accepts NULL after failed setup. */
kvm_session *emulator_session_presentation_kvm(const emulator_session_presentation *presentation);

typedef enum emulator_session_presentation_component {
    EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW,
    EMULATOR_SESSION_PRESENTATION_COMPONENT_VM_CONSOLE
} emulator_session_presentation_component;

typedef enum emulator_session_presentation_event_kind {
    EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT,
    EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE,
    EMULATOR_SESSION_PRESENTATION_EVENT_COMPONENT_COMPLETED,
    EMULATOR_SESSION_PRESENTATION_EVENT_BROKER_COMPLETED,
    EMULATOR_SESSION_PRESENTATION_EVENT_KVM_DELIVERY_FAILED,
    EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED
} emulator_session_presentation_event_kind;

typedef struct emulator_session_presentation_event {
    emulator_session_presentation_event_kind kind;
    lib_u32 run_generation;
    lib_bool monitor_line_rejected;
    union {
        kvm_types_input_event kvm;
        lib_console_line line;
        struct { emulator_session_presentation_component component; lib_bool exists; } component;
        lib_bool broker_vm_console_current;
        struct { lib_u64 source_identity; lib_status status; } delivery_failure;
    } value;
} emulator_session_presentation_event;

typedef lib_bool (*emulator_session_presentation_event_sink)(void *context, const emulator_session_presentation_event *event);

lib_status emulator_session_presentation_create(const emulator_session_presentation_options *options,
    emulator_session_presentation_event_sink event_sink, void *event_context, emulator_session_presentation **out_presentation);
/* Stop the producer first. Every normal return consumes presentation and quiesces its
 * callbacks, including when independent resource cleanup reports an error. */
lib_status emulator_session_presentation_destroy(emulator_session_presentation *presentation);
void emulator_session_presentation_set_run_generation(emulator_session_presentation *presentation, lib_u32 run_generation);
lib_status emulator_session_presentation_apply_action(emulator_session_presentation *presentation, kvm_session_surface_action action,
    emulator_session_machine_state state);
lib_status emulator_session_presentation_set_state(emulator_session_presentation *presentation, emulator_session_machine_state state);
/* Pure producer callback: reads immutable UI options, fills an executor-owned
 * slot, performs no host I/O. Stop the producer before destroying UI. */
lib_status emulator_session_presentation_produce_console_status(void *context, kvm_types_text_frame *frame);
/* Borrow both producer exchanges until their consumers have been destroyed. */
lib_bool emulator_session_presentation_observe(emulator_session_presentation *presentation, lib_u32 run_generation,
    lib_u32 *out_sequence, lib_bool *out_graphics);
lib_status emulator_session_presentation_publish_frame(emulator_session_presentation *presentation, lib_bool graphics, lib_u32 sequence,
    lib_bool window_actual, lib_bool vm_console_current);
lib_status emulator_session_presentation_write_monitor(emulator_session_presentation *presentation, const char *text);
lib_status emulator_session_presentation_request_monitor_line(emulator_session_presentation *presentation);
lib_status emulator_session_presentation_cancel_monitor_line(emulator_session_presentation *presentation, lib_bool *out_completed);

#endif
