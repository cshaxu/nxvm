#ifndef EMULATOR_SESSION_INTERFACE_H
#define EMULATOR_SESSION_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "kvm/session/session_interface.h"
#include "emulator/machine/machine_interface.h"

#define EMULATOR_SESSION_TEXT_CAPACITY 16384u
#define EMULATOR_SESSION_PROMPT_CAPACITY 64u
#define EMULATOR_SESSION_MONITOR_PROMPT "> "

typedef struct emulator_session emulator_session;

/* Copied facts consumed by the one emulator session reducer.  Product adapters
 * map their executor and configuration vocabulary at the boundary. */
typedef enum emulator_session_machine_state {
    EMULATOR_SESSION_MACHINE_INIT,
    EMULATOR_SESSION_MACHINE_STOPPED,
    EMULATOR_SESSION_MACHINE_RUNNING,
    EMULATOR_SESSION_MACHINE_PAUSED,
    EMULATOR_SESSION_MACHINE_ERROR,
    EMULATOR_SESSION_MACHINE_RESET_COMPLETED
} emulator_session_machine_state;

typedef enum emulator_session_console_actual {
    EMULATOR_SESSION_CONSOLE_MONITOR,
    EMULATOR_SESSION_CONSOLE_VM
} emulator_session_console_actual;

/* These are neutral control requests, not a product command vocabulary.
 * A caller supplies the one machine adapter that accepts or rejects them. */
typedef enum emulator_session_request {
    EMULATOR_SESSION_REQUEST_NONE,
    EMULATOR_SESSION_REQUEST_START,
    EMULATOR_SESSION_REQUEST_RESUME,
    EMULATOR_SESSION_REQUEST_PAUSE,
    EMULATOR_SESSION_REQUEST_STOP,
    EMULATOR_SESSION_REQUEST_RESET
} emulator_session_request;

/* Session owns neutral lifecycle selection from an observed machine state.
 * UI adapters use this for a pause-toggle hotkey; Product still owns command
 * grammar and user-facing results. */
lib_bool emulator_session_request_pause_toggle(emulator_session_machine_state state,
    emulator_session_request *out_request);

/* A product command provider parses one line and returns copied presentation
 * text plus, at most, one neutral lifecycle request. Session is the unique
 * lifecycle dispatcher, reader owner and delayed-result owner. Synchronous
 * debug/media access uses the machine's serialized executor boundary from
 * this same control thread. When text/detail re-arms a prompt, normal Monitor
 * output ends in one line ending and Session adds one CRLF blank separator;
 * Debug detail has no terminal line ending, so its prompt begins on the next
 * line without a blank separator. */
typedef struct emulator_session_command_result {
    char text[EMULATOR_SESSION_TEXT_CAPACITY];
    /* Optional additional text, borrowed until the next provider call.
     * Consumed synchronously by Session after text, before requests/prompt.
     * LF and CRLF are accepted; no fixed-size copy or ownership transfer. */
    const char *detail;
    char prompt[EMULATOR_SESSION_PROMPT_CAPACITY];
    emulator_session_request request;
    /* Every result producer may end the loop before output or dispatch. */
    lib_bool exit_requested;
    /* Level-triggered readiness, not proof that a reader was requested.
     * Supply prompt whenever true; session admits it only without a pending
     * line and while the monitor is Current. Text/requests are still handled. */
    lib_bool arm_prompt;
} emulator_session_command_result;

typedef struct emulator_session_command_provider {
    /* All four monitor callbacks are required at creation. */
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
    void (*note_viewport)(void *context, const kvm_window_viewport *viewport);
    /* Optional. Called on the Session thread while running with no request in flight.
     * Return NONE to keep the window live, PAUSE to hide it on pause.
     * With a handler, closing outside Running or during a pending request
     * suppresses the Window without calling the handler or sending a request.
     * Without a handler, close has no effect on Session. */
    emulator_session_request (*handle_window_close)(void *context);
    void *context;
} emulator_session_command_provider;

typedef struct emulator_presentation_options {
    /* Product supplies leaf hotkeys. Presentation binds one delivery contract. */
    kvm_session_options kvm;
    const char *running_window_title;
    const char *paused_window_title;
    /* Product-owned text shown by a raw Console while graphics runs beside it. */
    const char *graphics_console_status_text;
    struct kvm_publisher *publisher;
} emulator_presentation_options;

typedef struct emulator_session_options {
    emulator_presentation_options presentation;
    emulator_session_machine_state initial_state;
    lib_bool console_control;
    emulator_machine *machine;
    emulator_session_command_provider command;
} emulator_session_options;

struct emulator_presentation;
typedef struct emulator_presentation emulator_presentation;
typedef struct emulator_presentation_event emulator_presentation_event;

lib_status emulator_session_create(const emulator_session_options *options,
    emulator_session **out_session);
/* Stop Machine producers first. Destroy consumes the session even on UI cleanup failure. */
lib_status emulator_session_destroy(emulator_session *session);
lib_bool emulator_session_run(emulator_session *session);

/* These are the only async entry points. UI and machine adapters enqueue
 * copied facts; neither calls the reducer or product command provider. */
lib_bool emulator_session_enqueue_presentation_event(void *context,
    const emulator_presentation_event *event);
lib_bool emulator_session_enqueue_runtime_completed(emulator_session *session,
    emulator_session_machine_state state, lib_u32 run_generation);
/* Wake hint for this run; presentation metadata comes from the latest frame. */
lib_bool emulator_session_enqueue_frame_completed(emulator_session *session,
    lib_u32 run_generation);

#endif
