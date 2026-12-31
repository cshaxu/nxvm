#ifndef EMULATOR_SESSION_INTERFACE_H
#define EMULATOR_SESSION_INTERFACE_H

#include "emulator/session/result_interface.h"
#include "kvm/session/session_interface.h"
#include "emulator/machine/machine_interface.h"

typedef struct emulator_session emulator_session;

typedef enum emulator_session_console_actual {
    EMULATOR_SESSION_CONSOLE_MONITOR,
    EMULATOR_SESSION_CONSOLE_VM
} emulator_session_console_actual;

/* Session owns neutral lifecycle selection from an observed machine state.
 * UI adapters use this for a pause-toggle hotkey; Product still owns command
 * grammar and user-facing results. A non-toggle state yields NONE and false. */
lib_bool emulator_session_request_pause_toggle(emulator_session_machine_state state,
    emulator_session_request *out_request);

typedef struct emulator_session_command_provider {
    /* All four monitor callbacks are required at creation. Session supplies
     * empty strings and neutral fields. Providers terminate written strings
     * and must not rely on unused buffer contents. */
    void (*open)(void *context, emulator_session_command_result *out_result);
    void (*reject_line)(void *context, emulator_session_command_result *out_result);
    void (*submit_line)(void *context, emulator_session_machine_state state,
        const char *line, emulator_session_command_result *out_result);
    void (*note_runtime)(void *context, emulator_session_machine_state prior,
        emulator_session_machine_state completed,
        emulator_session_command_result *out_result);
    /* Required when either leaf registers hotkeys beyond KVM's own controls. */
    lib_bool (*handle_hotkey)(void *context, emulator_session_machine_state state,
        const lib_u8 *identifier, emulator_session_command_result *out_result);
    /* Optional. Called synchronously on the Session thread for settled sizes.
     * The provider owns guest mode selection and any executor handoff. */
    void (*note_viewport)(void *context, const kvm_types_window_viewport *viewport);
    /* Optional. Called on the Session thread while running with no request in flight.
     * Return NONE to keep the window live, PAUSE to hide it on pause.
     * With a handler, closing outside Running or during a pending request
     * suppresses the Window without calling the handler or sending a request.
     * Without a handler, close has no effect on Session. */
    emulator_session_request (*handle_window_close)(void *context);
    void *context;
} emulator_session_command_provider;

typedef struct emulator_session_presentation_options {
    /* Product supplies leaf hotkeys. Presentation binds one delivery contract. */
    kvm_session_options kvm;
    const char *running_window_title;
    const char *paused_window_title;
    /* Product-owned text shown by a raw Console while graphics runs beside it. */
    const char *graphics_console_status_text;
    struct kvm_base_publisher *publisher;
} emulator_session_presentation_options;

typedef struct emulator_session_options {
    emulator_session_presentation_options presentation;
    emulator_session_machine_state initial_state;
    lib_bool console_control;
    emulator_machine *machine;
    emulator_session_command_provider command;
} emulator_session_options;

struct emulator_session_presentation;
typedef struct emulator_session_presentation emulator_session_presentation;
typedef struct emulator_session_presentation_event emulator_session_presentation_event;

lib_status emulator_session_create(const emulator_session_options *options,
    emulator_session **out_session);
/* Stop Machine producers first. Destroy consumes the session even on UI cleanup failure. */
lib_status emulator_session_destroy(emulator_session *session);
lib_bool emulator_session_run(emulator_session *session);

/* These are the only async entry points. UI and machine adapters enqueue
 * copied facts; neither calls the reducer or product command provider. */
lib_bool emulator_session_enqueue_presentation_event(void *context,
    const emulator_session_presentation_event *event);
lib_bool emulator_session_enqueue_runtime_completed(emulator_session *session,
    emulator_session_machine_state state, lib_u32 run_generation);
/* Wake hint for this run; presentation metadata comes from the latest frame. */
lib_bool emulator_session_enqueue_frame_completed(emulator_session *session,
    lib_u32 run_generation);

#endif
