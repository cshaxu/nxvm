#include "emulator/session/session_interface.h"

#include "emulator/session/event_queue.h"
#include "emulator/session/presentation_state.h"
#include "emulator/session/presentation_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/file_interface.h"

struct emulator_session {
    emulator_session_queue queue;
    emulator_session_state state;
    emulator_machine *machine;
    emulator_session_command_provider command;
    emulator_session_presentation *presentation;
    lib_bool pending_line;
    emulator_session_request pending_request;
    lib_bool prompt_due;
    char pending_monitor_text[EMULATOR_SESSION_TEXT_CAPACITY];
    char pending_prompt[EMULATOR_SESSION_PROMPT_CAPACITY];
};

static void emulator_session_clear_result(emulator_session_command_result *result)
{
    result->text[0] = '\0';
    result->detail = LIB_NULL;
    result->prompt[0] = '\0';
    result->request = EMULATOR_SESSION_REQUEST_NONE;
    result->exit_requested = LIB_FALSE;
    result->arm_prompt = LIB_FALSE;
}

static lib_bool emulator_session_deliver_machine_input(void *context,
    const kvm_types_input_event *event)
{
    lib_status status = emulator_machine_enqueue_input((emulator_machine *)context, event);
    return status == LIB_STATUS_OK || status == LIB_STATUS_INVALID_STATE;
}

static lib_bool emulator_session_dispatch_request(emulator_session *session,
    emulator_session_request request)
{
    switch (request) {
    case EMULATOR_SESSION_REQUEST_START: return emulator_machine_start(session->machine);
    case EMULATOR_SESSION_REQUEST_RESUME: return emulator_machine_resume(session->machine);
    case EMULATOR_SESSION_REQUEST_PAUSE: return emulator_machine_pause(session->machine);
    case EMULATOR_SESSION_REQUEST_STOP: return emulator_machine_stop(session->machine);
    case EMULATOR_SESSION_REQUEST_RESET: return emulator_machine_reset(session->machine);
    default: return LIB_FALSE;
    }
}

lib_bool emulator_session_request_pause_toggle(emulator_session_machine_state state,
    emulator_session_request *out_request)
{
    if (out_request == LIB_NULL) return LIB_FALSE;
    *out_request = EMULATOR_SESSION_REQUEST_NONE;
    if (state == EMULATOR_SESSION_MACHINE_RUNNING)
        *out_request = EMULATOR_SESSION_REQUEST_PAUSE;
    else if (state == EMULATOR_SESSION_MACHINE_PAUSED)
        *out_request = EMULATOR_SESSION_REQUEST_RESUME;
    else
        return LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool emulator_session_output(emulator_session *session, lib_bool immediate, const char *text)
{
    lib_size used;
    lib_size available;
    lib_size length;
    if (text == LIB_NULL || text[0] == '\0') return LIB_TRUE;
    if (immediate) return emulator_session_presentation_write_monitor(session->presentation, text) == LIB_STATUS_OK;
    used = lib_text_length(session->pending_monitor_text);
    available = sizeof(session->pending_monitor_text) - used;
    length = lib_text_length(text);
    if (length >= available) return LIB_FALSE;
    lib_memory_copy(session->pending_monitor_text + used, text, length + 1u);
    return LIB_TRUE;
}

static lib_bool emulator_session_begin_output(emulator_session *session)
{
    lib_bool completed;
    if (!session->pending_line) return LIB_TRUE;
    if (emulator_session_presentation_cancel_monitor_line(session->presentation, &completed) != LIB_STATUS_OK)
        return LIB_FALSE;
    session->pending_line = completed;
    return completed || emulator_session_presentation_write_monitor(session->presentation, "\r\n") == LIB_STATUS_OK;
}

static void emulator_session_note_prompt(emulator_session *session,
    const emulator_session_command_result *result)
{
    if (!result->arm_prompt) return;
    (void)lib_c_snprintf(session->pending_prompt, sizeof(session->pending_prompt), "%s", result->prompt);
    session->prompt_due = LIB_TRUE;
}

static lib_bool emulator_session_arm_if_ready(emulator_session *session)
{
    if (!emulator_session_state_monitor_is_current(&session->state)) return LIB_TRUE;
    if (session->pending_monitor_text[0] != '\0') {
        if (!emulator_session_begin_output(session) ||
            !emulator_session_output(session, LIB_TRUE, session->pending_monitor_text)) return LIB_FALSE;
        session->pending_monitor_text[0] = '\0';
    }
    if (session->pending_request != EMULATOR_SESSION_REQUEST_NONE ||
        !session->prompt_due || session->pending_line) return LIB_TRUE;
    if (emulator_session_presentation_write_monitor(session->presentation,
            session->pending_prompt[0] != '\0' ? session->pending_prompt :
                EMULATOR_SESSION_MONITOR_PROMPT) != LIB_STATUS_OK ||
        emulator_session_presentation_request_monitor_line(session->presentation) != LIB_STATUS_OK) return LIB_FALSE;
    session->pending_line = LIB_TRUE;
    session->prompt_due = LIB_FALSE;
    return LIB_TRUE;
}

static lib_bool emulator_session_apply_result(emulator_session *session,
    const emulator_session_command_result *result)
{
    if (result->text[0] != '\0' || (result->detail != LIB_NULL && result->detail[0] != '\0')) {
        const char *gap = result->arm_prompt ? "\r\n" : "";
        lib_bool immediate = emulator_session_state_monitor_is_current(&session->state);
        if (immediate && !emulator_session_begin_output(session)) return LIB_FALSE;
        if (!emulator_session_output(session, immediate, result->text) ||
            !emulator_session_output(session, immediate, result->detail) ||
            !emulator_session_output(session, immediate, gap)) return LIB_FALSE;
    }
    if (result->request != EMULATOR_SESSION_REQUEST_NONE) {
        if (session->pending_request != EMULATOR_SESSION_REQUEST_NONE) {
            return emulator_session_output(session, LIB_FALSE,
                "Machine state transition is in progress.\r\n\r\n");
        }
        if (!emulator_session_dispatch_request(session, result->request)) return LIB_FALSE;
        session->pending_request = result->request;
        session->prompt_due = LIB_FALSE;
        return LIB_TRUE;
    }
    emulator_session_note_prompt(session, result);
    return LIB_TRUE;
}

static const char *const emulator_session_failures[EMULATOR_SESSION_EVENT_COUNT] = {
    [EMULATOR_SESSION_EVENT_CONSOLE_FAILED] = "Console input failed.\r\n",
    [EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED] = "KVM input delivery failed.\r\n",
    [EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED] = "Control queue delivery failed.\r\n"
};

static lib_bool emulator_session_drive(emulator_session *session)
{
    kvm_session_surface_action action;
    lib_bool vm_console_current;
    lib_bool graphics;
    lib_u32 sequence;
    lib_u32 generation = emulator_machine_run_generation(session->machine);
    emulator_session_presentation_set_run_generation(session->presentation, generation);
    lib_bool available = emulator_session_presentation_observe(session->presentation, generation, &sequence, &graphics);
    if (available)
        (void)emulator_session_state_note_frame(&session->state, sequence, graphics);
    action = emulator_session_state_take_action(&session->state);
    if (action != KVM_SESSION_SURFACE_NONE &&
        emulator_session_presentation_apply_action(session->presentation, action,
            session->state.runtime_actual) != LIB_STATUS_OK) {
        /* Synchronous completion may fail before the next queue take. */
        emulator_session_event_kind kind = emulator_session_queue_pending_failure(&session->queue);
        if (kind != EMULATOR_SESSION_EVENT_COUNT)
            (void)emulator_session_presentation_write_monitor(session->presentation, emulator_session_failures[kind]);
        return LIB_FALSE;
    }
    if (!available || !emulator_session_state_frame_targets_ready(&session->state))
        return LIB_TRUE;
    vm_console_current = session->state.vm_console_actual &&
        session->state.current_console_actual == EMULATOR_SESSION_CONSOLE_VM;
    return emulator_session_presentation_publish_frame(session->presentation, graphics, sequence,
        session->state.window_actual, vm_console_current) == LIB_STATUS_OK;
}

static lib_bool emulator_session_handle_kvm_input(emulator_session *session,
    const kvm_types_input_event *event, emulator_session_command_result *result)
{
    emulator_session_machine_state state = session->state.monitor_actual;
    if (event->type == KVM_TYPES_EVENT_WINDOW_VIEWPORT_CHANGED) {
        kvm_types_window_viewport viewport;
        if (kvm_session_take_viewport(emulator_session_presentation_kvm(session->presentation), event->origin.identity, &viewport) &&
            session->command.note_viewport)
            session->command.note_viewport(session->command.context, &viewport);
        return LIB_TRUE;
    }
    if (event->type == KVM_TYPES_EVENT_WINDOW_CLOSE) {
        if (!session->command.handle_window_close) return LIB_TRUE;
        if (state == EMULATOR_SESSION_MACHINE_RUNNING &&
            session->pending_request == EMULATOR_SESSION_REQUEST_NONE) {
            emulator_session_clear_result(result);
            result->request = session->command.handle_window_close(session->command.context);
            if (result->request == EMULATOR_SESSION_REQUEST_NONE) return LIB_TRUE;
            if (!emulator_session_apply_result(session, result)) return LIB_FALSE;
        }
        emulator_session_state_note_window_close(&session->state);
        return LIB_TRUE;
    }
    if (event->type == KVM_TYPES_EVENT_HOTKEY) {
        lib_bool handled;
        if (kvm_session_handle_hotkey(emulator_session_presentation_kvm(session->presentation), event, &handled) != LIB_STATUS_OK) return LIB_FALSE;
        if (handled || !session->command.handle_hotkey) return LIB_TRUE;
        emulator_session_clear_result(result);
        if (!session->command.handle_hotkey(session->command.context, state,
                event->data.hotkey.identifier, result)) return LIB_FALSE;
        return result->exit_requested || emulator_session_apply_result(session, result);
    }
    return emulator_session_dispatch_input(&session->queue, event, state,
        emulator_session_deliver_machine_input, session->machine);
}

static void emulator_session_complete_runtime(emulator_session *session,
    emulator_session_machine_state completed, emulator_session_command_result *result)
{
    lib_bool initial_stopped = session->state.monitor_actual == EMULATOR_SESSION_MACHINE_INIT &&
        completed == EMULATOR_SESSION_MACHINE_STOPPED;
    if (!initial_stopped)
        session->command.note_runtime(session->command.context,
            session->state.monitor_actual, completed, result);
    emulator_session_state_note_runtime(&session->state, completed);
    if (completed != EMULATOR_SESSION_MACHINE_INIT)
        session->pending_request = EMULATOR_SESSION_REQUEST_NONE;
}

static lib_bool emulator_session_stale(emulator_session *session, const emulator_session_event *event)
{
    return event->run_generation != 0u &&
        event->run_generation != emulator_machine_run_generation(session->machine);
}

static lib_bool emulator_session_present_completed(emulator_session *session,
    const emulator_session_event *event)
{
    if (!emulator_session_drive(session)) return LIB_FALSE;
    if ((event->kind == EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED ||
         event->kind == EMULATOR_SESSION_EVENT_BROKER_COMPLETED) &&
        (session->state.runtime_actual != EMULATOR_SESSION_MACHINE_RUNNING ||
         emulator_session_state_frame_targets_ready(&session->state)) &&
        emulator_session_presentation_set_state(session->presentation,
            session->state.runtime_actual) != LIB_STATUS_OK)
        return LIB_FALSE;
    if (event->kind == EMULATOR_SESSION_EVENT_BROKER_COMPLETED &&
        session->state.monitor_actual == EMULATOR_SESSION_MACHINE_RUNNING) {
        if (event->value.broker_vm_console_current) {
            session->prompt_due = LIB_FALSE;
            session->pending_monitor_text[0] = '\0';
        } else {
            session->prompt_due = LIB_TRUE;
        }
    }
    return emulator_session_arm_if_ready(session);
}

static lib_bool emulator_session_process_completed(emulator_session *session,
    const emulator_session_event *event)
{
    /* Host completions release pending transitions across guest restarts. */
    if (event->kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED)
        return emulator_session_stale(session, event) || emulator_session_drive(session);
    if (event->kind == EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED) {
        if (event->value.component.component == EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW) {
            if (!emulator_session_release_mouse(&session->queue, session->state.monitor_actual,
                    emulator_session_deliver_machine_input, session->machine)) return LIB_FALSE;
            emulator_session_state_note_window(&session->state, event->value.component.exists);
        }
        else emulator_session_state_note_vm_console(&session->state,
            event->value.component.exists);
    } else if (event->kind == EMULATOR_SESSION_EVENT_BROKER_COMPLETED) {
        /* The broker's completed takeover includes old-reader join. */
        session->pending_line = LIB_FALSE;
        emulator_session_state_note_current_console(&session->state,
            event->value.broker_vm_console_current);
    } else return LIB_TRUE;
    return emulator_session_present_completed(session, event);
}

static lib_bool emulator_session_kvm_only(const kvm_base_hotkey_registry *registry)
{
    if (registry->count > KVM_BASE_HOTKEY_CAPACITY) return LIB_FALSE;
    for (lib_u32 i = 0; i < registry->count; ++i)
        if (kvm_session_classify_hotkey(registry->entries[i].identifier) == KVM_SESSION_ACTION_UNHANDLED)
            return LIB_FALSE;
    return LIB_TRUE;
}

lib_status emulator_session_create(const emulator_session_options *options,
    emulator_session **out_session)
{
    emulator_session *session;
    if (out_session == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_session = LIB_NULL;
    if (options == LIB_NULL || options->machine == LIB_NULL ||
        options->command.open == LIB_NULL || options->command.reject_line == LIB_NULL ||
        options->command.submit_line == LIB_NULL || options->command.note_runtime == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (!options->command.handle_hotkey &&
        (!emulator_session_kvm_only(&options->presentation.kvm.console.hotkeys) ||
         !emulator_session_kvm_only(&options->presentation.kvm.window.component.hotkeys)))
        return LIB_STATUS_INVALID_ARGUMENT;
    session = lib_allocate_zero(1u, sizeof(*session));
    if (session == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (!emulator_session_queue_initialize(&session->queue)) {
        lib_release(session);
        return LIB_STATUS_NO_MEMORY;
    }
    session->machine = options->machine;
    session->command = options->command;
    /* Broker callbacks may arrive during creation. Queue the machine fact first. */
    lib_status status = LIB_STATUS_INTERNAL_ERROR;
    if (emulator_session_enqueue_runtime_completed(session, options->initial_state,
            emulator_machine_run_generation(session->machine)))
        status = emulator_session_presentation_create(&options->presentation,
            emulator_session_enqueue_presentation_event, session, &session->presentation);
    if (status != LIB_STATUS_OK) {
        emulator_session_destroy(session);
        return status;
    }
    emulator_session_state_initialize(&session->state,
        kvm_session_get_selection(emulator_session_presentation_kvm(session->presentation)), options->console_control);
    *out_session = session;
    return LIB_STATUS_OK;
}

lib_status emulator_session_destroy(emulator_session *session)
{
    if (session == LIB_NULL) return LIB_STATUS_OK;
    lib_status status = emulator_session_presentation_destroy(session->presentation);
    emulator_session_queue_dispose(&session->queue);
    lib_release(session);
    return status;
}

lib_bool emulator_session_enqueue_presentation_event(void *context, const emulator_session_presentation_event *event)
{
    emulator_session *session = (emulator_session *)context;
    if (session == LIB_NULL || event == LIB_NULL) return LIB_FALSE;
    switch (event->kind) {
    case EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT:
        return emulator_session_queue_push_kvm_for_run(&session->queue, &event->value.kvm,
            event->run_generation);
    case EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE:
        return emulator_session_queue_push_monitor_line(&session->queue, &event->value.line,
            event->monitor_line_rejected);
    case EMULATOR_SESSION_PRESENTATION_EVENT_COMPONENT_COMPLETED:
        return emulator_session_queue_push(&session->queue, &(emulator_session_event){
            .kind = EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED,
            .value.component = { event->value.component.component, event->value.component.exists } });
    case EMULATOR_SESSION_PRESENTATION_EVENT_BROKER_COMPLETED:
        return emulator_session_queue_push(&session->queue, &(emulator_session_event){
            .kind = EMULATOR_SESSION_EVENT_BROKER_COMPLETED,
            .value.broker_vm_console_current = event->value.broker_vm_console_current });
    case EMULATOR_SESSION_PRESENTATION_EVENT_KVM_DELIVERY_FAILED:
        return emulator_session_queue_push(&session->queue, &(emulator_session_event){
            .kind = EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED, .run_generation = event->run_generation,
            .value.delivery_failure = { event->value.delivery_failure.source_identity,
                event->value.delivery_failure.status } });
    case EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED:
        return emulator_session_queue_push_console_failed(&session->queue);
    }
    return LIB_FALSE;
}

lib_bool emulator_session_enqueue_runtime_completed(emulator_session *session,
    emulator_session_machine_state state, lib_u32 run_generation)
{
    return session != LIB_NULL && emulator_session_queue_push_runtime_completed(&session->queue,
        state, run_generation);
}

lib_bool emulator_session_enqueue_frame_completed(emulator_session *session,
    lib_u32 run_generation)
{
    return session != LIB_NULL && emulator_session_queue_push_frame_completed(&session->queue,
        run_generation);
}

static lib_bool emulator_session_submit_line(emulator_session *session,
    emulator_session_event *event, emulator_session_command_result *result)
{
    session->pending_line = LIB_FALSE;
    emulator_session_clear_result(result);
    if (event->monitor_line_rejected) {
        session->command.reject_line(session->command.context, result);
    } else {
        lib_console_line *line = &event->value.line;
        if (line->length >= sizeof(line->text)) return LIB_FALSE;
        line->text[line->length] = '\0';
        session->command.submit_line(session->command.context,
            session->state.monitor_actual, line->text, result);
    }
    return LIB_TRUE;
}

lib_bool emulator_session_run(emulator_session *session)
{
    emulator_session_command_result result;
    if (session == LIB_NULL) return LIB_FALSE;
    emulator_session_clear_result(&result);
    session->command.open(session->command.context, &result);
    if (result.exit_requested) return LIB_TRUE;
    if (!emulator_session_apply_result(session, &result) || !emulator_session_arm_if_ready(session))
        return LIB_FALSE;
    for (;;) {
        emulator_session_event event;
        /* No periodic work: a failed indefinite wait is terminal, not idle. */
        if (!emulator_session_queue_take(&session->queue, LIB_TRUE, &event)) return LIB_FALSE;
        if (event.kind == EMULATOR_SESSION_EVENT_KVM_INPUT) {
            if (!emulator_session_accept_kvm_event(&event,
                    emulator_machine_run_generation(session->machine),
                    session->state.monitor_actual)) continue;
            if (!emulator_session_handle_kvm_input(session, &event.value.kvm, &result)) return LIB_FALSE;
            if (result.exit_requested) return LIB_TRUE;
            if (!emulator_session_drive(session) || !emulator_session_arm_if_ready(session)) return LIB_FALSE;
            continue;
        }
        if (emulator_session_failures[event.kind]) {
            (void)emulator_session_presentation_write_monitor(session->presentation, emulator_session_failures[event.kind]);
            return LIB_FALSE;
        }
        if (event.kind == EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED) {
            if (emulator_session_stale(session, &event)) continue;
            emulator_session_clear_result(&result);
            emulator_session_complete_runtime(session, event.value.runtime_state, &result);
        } else if (event.kind == EMULATOR_SESSION_EVENT_MONITOR_LINE) {
            if (!emulator_session_submit_line(session, &event, &result)) return LIB_FALSE;
        } else {
            if (!emulator_session_process_completed(session, &event)) return LIB_FALSE;
            continue;
        }
        if (result.exit_requested) return LIB_TRUE;
        if (!emulator_session_apply_result(session, &result) ||
            !emulator_session_present_completed(session, &event)) return LIB_FALSE;
    }
}
