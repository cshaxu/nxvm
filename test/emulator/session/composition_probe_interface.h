#ifndef EMULATOR_SESSION_TEST_COMPOSITION_PROBE_H
#define EMULATOR_SESSION_TEST_COMPOSITION_PROBE_H

#include "../../lib/console/probe_interface.h"
#include "emulator/session/session_interface.h"

/* Pass no state to receive a frame completion. */
lib_bool emulator_session_test_take_completion(emulator_session *session,
    lib_u32 *generation, emulator_session_machine_state *state);

static inline void emulator_session_test_fail_cleanup(lib_status status)
{ lib_console_test_probe.destroy_status = status; }

static inline lib_u32 emulator_session_test_disposals(void)
{ return lib_console_test_probe.destroys; }

#endif
