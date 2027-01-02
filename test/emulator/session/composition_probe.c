#include "composition_probe_interface.h"
#include "emulator/session/session.c"

lib_bool emulator_session_test_take_completion(emulator_session *session,
    lib_u32 *generation, emulator_session_machine_state *state)
{
    emulator_session_event event;
    if (!emulator_session_queue_take(&session->queue, LIB_FALSE, &event)) return LIB_FALSE;
    *generation = event.run_generation;
    if (!state) return event.kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED;
    if (event.kind != EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED) return LIB_FALSE;
    *state = event.value.runtime_state;
    return LIB_TRUE;
}
