#include "lib/types/test_interface.h"
#include "emulator/session/presentation_interface.h"

int main(void)
{
    static const struct {
        kvm_session_selection display;
        lib_bool control;
        emulator_session_machine_state state;
        lib_bool frame, graphics;
        lib_bool window, vm_console, monitor;
    } cases[] = {
        { KVM_SESSION_CONSOLE, 1, EMULATOR_SESSION_MACHINE_RUNNING, 0, 0, 0, 0, 1 },
        { KVM_SESSION_CONSOLE, 1, EMULATOR_SESSION_MACHINE_RUNNING, 1, 0, 0, 1, 0 },
        { KVM_SESSION_CONSOLE, 0, EMULATOR_SESSION_MACHINE_RUNNING, 1, 1, 1, 1, 0 },
        { KVM_SESSION_CONSOLE, 1, EMULATOR_SESSION_MACHINE_RUNNING, 1, 1, 1, 0, 1 },
        { KVM_SESSION_WINDOW, 0, EMULATOR_SESSION_MACHINE_RUNNING, 0, 0, 1, 0, 1 },
        { KVM_SESSION_WINDOW, 1, EMULATOR_SESSION_MACHINE_PAUSED, 1, 1, 1, 0, 1 },
        { KVM_SESSION_WINDOW, 0, EMULATOR_SESSION_MACHINE_RUNNING, 1, 1, 1, 0, 1 },
        { KVM_SESSION_WINDOW, 1, EMULATOR_SESSION_MACHINE_RUNNING, 1, 0, 1, 0, 1 },
        { KVM_SESSION_CONSOLE, 0, EMULATOR_SESSION_MACHINE_RUNNING, 1, 0, 0, 1, 0 },
        { KVM_SESSION_CONSOLE, 0, EMULATOR_SESSION_MACHINE_PAUSED, 1, 0, 0, 0, 1 },
        { KVM_SESSION_CONSOLE, 0, EMULATOR_SESSION_MACHINE_PAUSED, 1, 1, 1, 0, 1 },
        { KVM_SESSION_WINDOW, 1, EMULATOR_SESSION_MACHINE_STOPPED, 1, 1, 0, 0, 1 },
        { KVM_SESSION_CONSOLE, 0, EMULATOR_SESSION_MACHINE_ERROR, 1, 1, 0, 0, 1 }
    };
    for (lib_size i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        emulator_presentation_plan plan = emulator_session_derive_presentation(
            cases[i].display, cases[i].control, cases[i].state, cases[i].frame, cases[i].graphics);
        lib_test_assert(plan.window_enabled == cases[i].window);
        lib_test_assert(plan.vm_console_enabled == cases[i].vm_console);
        lib_test_assert(plan.monitor_console_enabled == cases[i].monitor);
    }
    return 0;
}
