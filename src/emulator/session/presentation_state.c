#include "emulator/session/presentation_state.h"

void emulator_session_state_initialize(emulator_session_state *state,
    const kvm_types_session_selection *selection, lib_bool console_control)
{
    *state = (emulator_session_state) { 0 };
    state->monitor_actual = EMULATOR_SESSION_MACHINE_INIT;
    state->selection = selection;
    state->console_control = console_control != 0;
    state->runtime_actual = EMULATOR_SESSION_MACHINE_STOPPED;
    state->current_console_actual = EMULATOR_SESSION_CONSOLE_MONITOR;
}

void emulator_session_state_note_window_close(emulator_session_state *state)
{
    state->window_suppressed = LIB_TRUE;
}

void emulator_session_state_note_runtime(emulator_session_state *state,
    emulator_session_machine_state completed)
{
    emulator_session_machine_state presentation_state = completed;
    lib_bool was_stopped = state->runtime_actual == EMULATOR_SESSION_MACHINE_STOPPED;
    if (completed == EMULATOR_SESSION_MACHINE_RESET_COMPLETED)
        presentation_state = EMULATOR_SESSION_MACHINE_PAUSED;
    if (presentation_state >= EMULATOR_SESSION_MACHINE_STOPPED &&
        presentation_state <= EMULATOR_SESSION_MACHINE_ERROR)
        state->monitor_actual = presentation_state;
    /* A paused view retains a pre-existing Window; it never synthesizes one.
       This covers X close and a stopped-to-paused state restore alike. */
    if (completed == EMULATOR_SESSION_MACHINE_PAUSED && was_stopped &&
        !state->window_actual)
        state->window_suppressed = LIB_TRUE;
    if (presentation_state == EMULATOR_SESSION_MACHINE_RUNNING &&
        state->runtime_actual != EMULATOR_SESSION_MACHINE_RUNNING)
        state->window_suppressed = LIB_FALSE;
    state->runtime_actual = presentation_state;
    if (presentation_state == EMULATOR_SESSION_MACHINE_STOPPED || presentation_state == EMULATOR_SESSION_MACHINE_ERROR) {
        /* A subsequent run must not inherit the previous run's display
         * route before it has committed a frame of its own. */
        state->frame_actual = LIB_FALSE;
        state->graphics_actual = LIB_FALSE;
    }
}

lib_bool emulator_session_state_note_frame(emulator_session_state *state, lib_u32 sequence,
    lib_bool graphics)
{
    if (!emulator_session_frame_is_newer(sequence,
            state->observed_frame_sequence)) return LIB_FALSE;
    state->observed_frame_sequence = sequence;
    state->frame_actual = LIB_TRUE;
    state->graphics_actual = graphics != 0;
    return LIB_TRUE;
}

void emulator_session_state_note_window(emulator_session_state *state, lib_bool exists)
{
    state->window_actual = exists != 0;
    if (state->in_flight == (exists ? KVM_SESSION_SURFACE_CREATE_WINDOW :
            KVM_SESSION_SURFACE_DESTROY_WINDOW))
        state->in_flight = KVM_SESSION_SURFACE_NONE;
}

void emulator_session_state_note_vm_console(emulator_session_state *state,
    lib_bool exists)
{
    state->vm_console_actual = exists != 0;
    if (state->in_flight == (exists ? KVM_SESSION_SURFACE_CREATE_CONSOLE :
            KVM_SESSION_SURFACE_DESTROY_CONSOLE))
        state->in_flight = KVM_SESSION_SURFACE_NONE;
}

void emulator_session_state_note_current_console(emulator_session_state *state,
    lib_bool vm_console_current)
{
    emulator_session_console_actual current = vm_console_current ?
        EMULATOR_SESSION_CONSOLE_VM : EMULATOR_SESSION_CONSOLE_MONITOR;
    state->current_console_actual = current;
    if (state->in_flight == (vm_console_current ? KVM_SESSION_SURFACE_ATTACH_CONSOLE :
            KVM_SESSION_SURFACE_DETACH_CONSOLE))
        state->in_flight = KVM_SESSION_SURFACE_NONE;
}

kvm_session_surface_action emulator_session_state_take_action(emulator_session_state *state)
{
    kvm_session_surface_action action = emulator_session_state_next_action(state);
    if (action != KVM_SESSION_SURFACE_NONE)
        state->in_flight = action;
    return action;
}

lib_bool emulator_session_state_monitor_is_current(const emulator_session_state *state)
{
    kvm_session_route desired = emulator_session_state_desired(state);
    return desired.console == KVM_SESSION_CONSOLE_UNUSED &&
        state->current_console_actual ==
            EMULATOR_SESSION_CONSOLE_MONITOR &&
        state->in_flight != KVM_SESSION_SURFACE_ATTACH_CONSOLE;
}

lib_bool emulator_session_state_frame_targets_ready(const emulator_session_state *state)
{
    kvm_session_route desired = emulator_session_state_desired(state);
    if (!desired.window_enabled && desired.console == KVM_SESSION_CONSOLE_UNUSED) return LIB_FALSE;
    if (desired.window_enabled && !state->window_actual) return LIB_FALSE;
    return desired.console == KVM_SESSION_CONSOLE_UNUSED ||
        (state->vm_console_actual &&
         state->current_console_actual == EMULATOR_SESSION_CONSOLE_VM);
}

kvm_session_route emulator_session_state_desired(const emulator_session_state *state)
{
    kvm_session_activity activity = KVM_SESSION_INACTIVE;
    if (state->runtime_actual == EMULATOR_SESSION_MACHINE_RUNNING)
        activity = KVM_SESSION_ACTIVE;
    else if (state->runtime_actual == EMULATOR_SESSION_MACHINE_PAUSED && !state->window_suppressed)
        activity = KVM_SESSION_FROZEN;
    kvm_session_route route = kvm_session_route_for(*state->selection, activity,
        state->frame_actual, state->graphics_actual);
    if (state->console_control && route.console == KVM_SESSION_CONSOLE_STATUS)
        route.console = KVM_SESSION_CONSOLE_UNUSED;
    return route;
}

kvm_session_surface_action emulator_session_state_next_action(const emulator_session_state *state)
{
    if (state->in_flight != KVM_SESSION_SURFACE_NONE) return KVM_SESSION_SURFACE_NONE;
    return kvm_session_next_action(emulator_session_state_desired(state),
        state->runtime_actual == EMULATOR_SESSION_MACHINE_RUNNING,
        state->window_actual, state->vm_console_actual,
        state->current_console_actual == EMULATOR_SESSION_CONSOLE_VM);
}
