#ifndef EMULATOR_SESSION_RESULT_INTERFACE_H
#define EMULATOR_SESSION_RESULT_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define EMULATOR_SESSION_TEXT_CAPACITY 16384u
#define EMULATOR_SESSION_PROMPT_CAPACITY 64u
#define EMULATOR_SESSION_MONITOR_PROMPT "> "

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

#endif
