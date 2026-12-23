#include "emulator/session/presentation_interface.h"

emulator_presentation_plan emulator_session_derive_presentation(
    kvm_session_selection selection, lib_bool console_control,
    emulator_session_machine_state state, lib_bool frame_available, lib_bool graphics)
{
    lib_bool running = state == EMULATOR_SESSION_MACHINE_RUNNING;
    lib_bool window = selection == KVM_SESSION_WINDOW;
    /* Keep the cooked reader until a Console guest supplies its first frame. */
    lib_bool raw = running && !window && frame_available && !(graphics && console_control);
    return (emulator_presentation_plan) {
        (running || state == EMULATOR_SESSION_MACHINE_PAUSED) && (window || graphics),
        raw, !raw
    };
}
