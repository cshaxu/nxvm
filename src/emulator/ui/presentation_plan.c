#include "emulator/ui/ui_interface.h"

emulator_ui_presentation_plan emulator_ui_derive_presentation(
    emulator_ui_selection selection, lib_bool console_control,
    emulator_ui_state state, lib_bool frame_available, lib_bool graphics)
{
    lib_bool running = state == EMULATOR_UI_STATE_RUNNING;
    lib_bool window = selection == EMULATOR_UI_WINDOW;
    /* Keep the cooked reader until a Console guest supplies its first frame. */
    lib_bool raw = running && !window && frame_available && !(graphics && console_control);
    return (emulator_ui_presentation_plan) {
        (running || state == EMULATOR_UI_STATE_PAUSED) && (window || graphics),
        raw, !raw
    };
}
