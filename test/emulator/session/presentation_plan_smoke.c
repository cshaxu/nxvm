#include "lib/types/test_interface.h"
#include "emulator/session/presentation_state.h"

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
        emulator_session_state state;
        emulator_session_state_initialize(&state, &cases[i].display, cases[i].control);
        state.runtime_actual = cases[i].state;
        state.frame_actual = cases[i].frame;
        state.graphics_actual = cases[i].graphics;
        kvm_session_route plan = emulator_session_state_desired(&state);
        lib_test_assert(plan.window_enabled == cases[i].window);
        lib_test_assert((plan.console != KVM_CONSOLE_UNUSED) == cases[i].vm_console);
        lib_test_assert((plan.console == KVM_CONSOLE_UNUSED) == cases[i].monitor);
    }
    return 0;
}
