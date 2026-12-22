#include "lib/types/test_interface.h"
#include "emulator/ui/ui_interface.h"

int main(void)
{
    static const struct {
        emulator_ui_selection display;
        lib_bool control;
        emulator_ui_state state;
        lib_bool frame, graphics;
        lib_bool window, vm_console, monitor;
    } cases[] = {
        { EMULATOR_UI_CONSOLE, 1, EMULATOR_UI_STATE_RUNNING, 0, 0, 0, 0, 1 },
        { EMULATOR_UI_CONSOLE, 1, EMULATOR_UI_STATE_RUNNING, 1, 0, 0, 1, 0 },
        { EMULATOR_UI_CONSOLE, 0, EMULATOR_UI_STATE_RUNNING, 1, 1, 1, 1, 0 },
        { EMULATOR_UI_CONSOLE, 1, EMULATOR_UI_STATE_RUNNING, 1, 1, 1, 0, 1 },
        { EMULATOR_UI_WINDOW, 0, EMULATOR_UI_STATE_RUNNING, 0, 0, 1, 0, 1 },
        { EMULATOR_UI_WINDOW, 1, EMULATOR_UI_STATE_PAUSED, 1, 1, 1, 0, 1 },
        { EMULATOR_UI_WINDOW, 0, EMULATOR_UI_STATE_RUNNING, 1, 1, 1, 0, 1 },
        { EMULATOR_UI_WINDOW, 1, EMULATOR_UI_STATE_RUNNING, 1, 0, 1, 0, 1 },
        { EMULATOR_UI_CONSOLE, 0, EMULATOR_UI_STATE_RUNNING, 1, 0, 0, 1, 0 },
        { EMULATOR_UI_CONSOLE, 0, EMULATOR_UI_STATE_PAUSED, 1, 0, 0, 0, 1 },
        { EMULATOR_UI_CONSOLE, 0, EMULATOR_UI_STATE_PAUSED, 1, 1, 1, 0, 1 },
        { EMULATOR_UI_WINDOW, 1, EMULATOR_UI_STATE_STOPPED, 1, 1, 0, 0, 1 },
        { EMULATOR_UI_CONSOLE, 0, EMULATOR_UI_STATE_ERROR, 1, 1, 0, 0, 1 }
    };
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        emulator_ui_presentation_plan plan = emulator_ui_derive_presentation(
            cases[i].display, cases[i].control, cases[i].state, cases[i].frame, cases[i].graphics);
        lib_test_assert(plan.window_enabled == cases[i].window);
        lib_test_assert(plan.vm_console_enabled == cases[i].vm_console);
        lib_test_assert(plan.monitor_console_enabled == cases[i].monitor);
    }
    return 0;
}
