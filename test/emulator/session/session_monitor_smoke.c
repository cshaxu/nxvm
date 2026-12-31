#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/base/text_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/session/presentation_interface.h"
#include "emulator/session/event_queue.h"

static lib_u32 emulator_session_test_requests, emulator_session_test_prompts, emulator_session_test_notices, emulator_session_test_cancellations, emulator_session_test_commands, emulator_session_test_runtime_notices;
static lib_bool emulator_session_test_completed, emulator_session_test_fail_cancel, emulator_session_test_fail_request, emulator_session_test_exit_on_request;
static lib_bool emulator_session_test_collect;
static char emulator_session_test_output[40000];
static lib_size emulator_session_test_output_used;
static lib_u32 emulator_session_test_writes, emulator_session_test_fail_write;
static lib_u32 emulator_session_test_waits;
static lib_bool emulator_session_test_fail_wait;
static lib_bool emulator_session_test_fail_session_allocation;
static lib_bool emulator_session_test_fail_session_queue;
static lib_bool emulator_session_test_fail_initial_event;
static lib_u32 emulator_session_test_session_allocations, emulator_session_test_session_releases;
static void *emulator_session_test_allocate_session(lib_size count, lib_size size)
{
    if (emulator_session_test_fail_session_allocation) return LIB_NULL;
    void *memory = lib_allocate_zero(count, size);
    if (memory != LIB_NULL) ++emulator_session_test_session_allocations;
    return memory;
}
static void emulator_session_test_release_session(void *memory)
{
    if (memory != LIB_NULL) ++emulator_session_test_session_releases;
    lib_release(memory);
}
static lib_bool emulator_session_test_initialize_session_queue(emulator_session_queue *queue)
{
    if (emulator_session_test_fail_session_queue || !emulator_session_queue_initialize(queue)) return LIB_FALSE;
    if (emulator_session_test_fail_initial_event) queue->capacity = 0u; /* Fail the first FIFO growth. */
    return LIB_TRUE;
}
static lib_bool emulator_session_test_take_event(emulator_session_queue *queue, lib_bool wait,
    emulator_session_event *out_event)
{
    lib_test_assert(wait == LIB_TRUE);
    ++emulator_session_test_waits;
    if (emulator_session_test_fail_wait) {
        lib_test_assert(emulator_session_test_waits == 1u); /* A failed wait must never be retried. */
        return LIB_FALSE;
    }
    return emulator_session_queue_take(queue, wait, out_event);
}
static lib_u32 emulator_session_test_run(const emulator_machine *m) { (void)m; return 1; }
lib_bool emulator_session_presentation_observe(emulator_session_presentation *presentation, lib_u32 run_generation, lib_u32 *out_sequence,
    lib_bool *out_graphics)
{ (void)presentation; (void)run_generation; (void)out_sequence; (void)out_graphics; return LIB_FALSE; }
static lib_u32 emulator_session_test_lifecycle_calls[EMULATOR_SESSION_REQUEST_RESET + 1u];
static emulator_session_request emulator_session_test_opened_request;
static lib_status emulator_session_test_input_status;
static lib_status emulator_session_test_machine_input(emulator_machine *machine, const kvm_types_input_event *event)
{ (void)machine; (void)event; return emulator_session_test_input_status; }
static lib_bool emulator_session_test_machine_request(emulator_machine *m, emulator_session_request request)
{ (void)m; ++emulator_session_test_commands; ++emulator_session_test_lifecycle_calls[request]; return LIB_TRUE; }
#define emulator_machine_run_generation emulator_session_test_run
#define emulator_machine_enqueue_input emulator_session_test_machine_input
#define emulator_machine_start(machine) emulator_session_test_machine_request(machine, EMULATOR_SESSION_REQUEST_START)
#define emulator_machine_resume(machine) emulator_session_test_machine_request(machine, EMULATOR_SESSION_REQUEST_RESUME)
#define emulator_machine_pause(machine) emulator_session_test_machine_request(machine, EMULATOR_SESSION_REQUEST_PAUSE)
#define emulator_machine_reset(machine) emulator_session_test_machine_request(machine, EMULATOR_SESSION_REQUEST_RESET)
#define emulator_machine_stop(machine) emulator_session_test_machine_request(machine, EMULATOR_SESSION_REQUEST_STOP)
#define emulator_session_queue_take emulator_session_test_take_event
#define lib_allocate_zero emulator_session_test_allocate_session
#define lib_release emulator_session_test_release_session
#define emulator_session_queue_initialize emulator_session_test_initialize_session_queue
#include "emulator/session/session.c"
#undef emulator_session_queue_take
#undef lib_allocate_zero
#undef lib_release
#undef emulator_session_queue_initialize

static emulator_session *emulator_session_test_active;
static lib_u32 emulator_session_test_presentation_creates, emulator_session_test_presentation_destroys;
static lib_status emulator_session_test_presentation_create_status, emulator_session_test_presentation_destroy_status;
lib_status emulator_session_presentation_create(const emulator_session_presentation_options *options,
    emulator_session_presentation_event_sink sink, void *context, emulator_session_presentation **out_presentation)
{
    emulator_session_presentation_event first = { .kind = EMULATOR_SESSION_PRESENTATION_EVENT_BROKER_COMPLETED };
    (void)options;
    ++emulator_session_test_presentation_creates;
    *out_presentation = LIB_NULL;
    if (emulator_session_test_presentation_create_status != LIB_STATUS_OK) return emulator_session_test_presentation_create_status;
    lib_test_assert(sink(context, &first));
    *out_presentation = (emulator_session_presentation *)context;
    return LIB_STATUS_OK;
}
lib_status emulator_session_presentation_destroy(emulator_session_presentation *presentation)
{
    if (presentation == LIB_NULL) return LIB_STATUS_OK;
    lib_test_assert(((emulator_session *)presentation)->queue.events != LIB_NULL);
    ++emulator_session_test_presentation_destroys;
    return emulator_session_test_presentation_destroy_status;
}
lib_status emulator_session_presentation_cancel_monitor_line(emulator_session_presentation *presentation, lib_bool *out_completed)
{ (void)presentation; ++emulator_session_test_cancellations; *out_completed = emulator_session_test_completed;
  return emulator_session_test_fail_cancel ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK; }
lib_status emulator_session_presentation_write_monitor(emulator_session_presentation *presentation, const char *text)
{
    (void)presentation;
    if (!lib_base_text_utf8_valid(text)) return LIB_STATUS_INVALID_ARGUMENT;
    if (emulator_session_test_collect) {
        if (++emulator_session_test_writes == emulator_session_test_fail_write) return LIB_STATUS_IO_ERROR;
        lib_test_assert(emulator_session_test_output_used + lib_text_length(text) < sizeof(emulator_session_test_output));
        lib_memory_copy(emulator_session_test_output + emulator_session_test_output_used, text, lib_text_length(text) + 1u);
        emulator_session_test_output_used += lib_text_length(text);
    }
    if (lib_text_compare(text, "> ") == 0) ++emulator_session_test_prompts;
    else if (lib_text_compare(text, "notice") == 0) ++emulator_session_test_notices;
    return LIB_STATUS_OK;
}
lib_status emulator_session_presentation_request_monitor_line(emulator_session_presentation *presentation)
{
    (void)presentation; ++emulator_session_test_requests;
    if (emulator_session_test_exit_on_request) {
        lib_console_line line = {0};
        /* Only the declared bytes belong to the command. */
        lib_memory_copy(line.text, "exit!", 5u);
        line.length = 4u;
        lib_test_assert(emulator_session_queue_push_monitor_line(&emulator_session_test_active->queue, &line, 0));
    }
    return emulator_session_test_fail_request ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
kvm_session *emulator_session_presentation_kvm(const emulator_session_presentation *presentation)
{ return (kvm_session *)presentation; }

const kvm_types_session_selection *kvm_session_get_selection(const kvm_session *presentation)
{
    static kvm_types_session_selection selection;
    (void)presentation;
    return &selection;
}

lib_status kvm_session_handle_hotkey(kvm_session *presentation,
    const kvm_types_input_event *event, lib_bool *out_handled)
{
    (void)presentation;
    (void)event;
    *out_handled = LIB_FALSE;
    return LIB_STATUS_OK;
}

void emulator_session_presentation_set_run_generation(emulator_session_presentation *presentation, lib_u32 generation)
{ (void)presentation; lib_test_assert(generation == 1); }
lib_status emulator_session_presentation_apply_action(emulator_session_presentation *presentation, kvm_session_surface_action a, emulator_session_machine_state s)
{
    (void)s;
    if (a != KVM_SESSION_SURFACE_DESTROY_WINDOW) return LIB_STATUS_OK;
    emulator_session_presentation_event completion = { .kind = EMULATOR_SESSION_PRESENTATION_EVENT_COMPONENT_COMPLETED };
    return emulator_session_enqueue_presentation_event(presentation, &completion) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}
lib_status emulator_session_presentation_set_state(emulator_session_presentation *presentation, emulator_session_machine_state s)
{ (void)presentation; (void)s; return LIB_STATUS_OK; }
lib_bool kvm_session_take_viewport(kvm_session *presentation, lib_u64 source_identity,
    kvm_types_window_viewport *out_viewport)
{ (void)presentation; (void)source_identity; (void)out_viewport; return LIB_FALSE; }
lib_status emulator_session_presentation_publish_frame(emulator_session_presentation *presentation, lib_bool graphics, lib_u32 sequence,
    lib_bool w, lib_bool c)
{ (void)graphics; (void)sequence; (void)presentation; (void)w; (void)c; return LIB_STATUS_OK; }
static void emulator_session_test_opened(void *p, emulator_session_command_result *out_result)
{
    (void)p;
    out_result->request = emulator_session_test_opened_request;
    out_result->arm_prompt = emulator_session_test_opened_request == EMULATOR_SESSION_REQUEST_NONE;
    lib_memory_copy(out_result->prompt, "> ", 3u);
}
static void emulator_session_test_rejected(void *p, emulator_session_command_result *out_result)
{
    (void)p;
    lib_test_assert(!emulator_session_test_active->pending_line);
    lib_memory_copy(out_result->text, "rejected", 9);
    out_result->arm_prompt = LIB_TRUE;
    lib_memory_copy(out_result->prompt, "> ", 3u);
    emulator_session_test_exit_on_request = LIB_TRUE;
}
static void emulator_session_test_submitted(void *p, emulator_session_machine_state state, const char *line,
    emulator_session_command_result *out_result)
{
    (void)p; (void)state;
    lib_test_assert(!emulator_session_test_active->pending_line && lib_text_compare(line, "exit") == 0);
    out_result->exit_requested = LIB_TRUE;
}
static void emulator_session_test_runtime(void *p, emulator_session_machine_state a,
    emulator_session_machine_state b, emulator_session_command_result *out_result)
{
    (void)a;
    ++emulator_session_test_runtime_notices;
    out_result->exit_requested = p != LIB_NULL && b == *(emulator_session_machine_state *)p;
    lib_memory_copy(out_result->text, "notice", 7);
    out_result->arm_prompt = LIB_TRUE;
    lib_memory_copy(out_result->prompt, "> ", 3u);
}

static void emulator_session_test_exit_at_open(void *context, emulator_session_command_result *out_result)
{
    (void)context;
    out_result->exit_requested = LIB_TRUE;
}

static lib_bool emulator_session_test_product_hotkey(void *context, emulator_session_machine_state state,
    const lib_u8 *identifier, emulator_session_command_result *out_result)
{
    (void)state;
    lib_test_assert(lib_text_compare((const char *)identifier, "product") == 0);
    out_result->exit_requested = context != LIB_NULL;
    return out_result->exit_requested;
}

static void emulator_session_test_expect_create_failure(const emulator_session_options *options, lib_status status)
{
    emulator_session *session = LIB_NULL;
    lib_test_assert(emulator_session_create(options, &session) == status);
    lib_test_assert(!session && emulator_session_test_session_allocations == emulator_session_test_session_releases);
}

static void emulator_session_test_check_required_callbacks(const emulator_session_options *options)
{
    lib_test_assert(emulator_session_create(options, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    emulator_session_test_expect_create_failure(LIB_NULL, LIB_STATUS_INVALID_ARGUMENT);
    for (lib_u32 missing = 0u; missing < 5u; ++missing) {
        emulator_session_options invalid = *options;
        switch (missing) {
        case 0u: invalid.machine = LIB_NULL; break;
        case 1u: invalid.command.open = LIB_NULL; break;
        case 2u: invalid.command.submit_line = LIB_NULL; break;
        case 3u: invalid.command.reject_line = LIB_NULL; break;
        default: invalid.command.note_runtime = LIB_NULL; break;
        }
        emulator_session_test_expect_create_failure(&invalid, LIB_STATUS_INVALID_ARGUMENT);
    }
}

static void emulator_session_test_expect_event(emulator_session *session, emulator_session_event_kind kind, emulator_session_event *out_event)
{
    lib_test_assert(emulator_session_queue_take(&session->queue, LIB_FALSE, out_event));
    lib_test_assert(out_event->kind == kind);
}

static void emulator_session_test_check_session_events(emulator_session *session, emulator_session_machine_state initial_state)
{
    emulator_session_presentation_event input = { .run_generation = 1u };
    emulator_session_event taken;
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED, &taken);
    lib_test_assert(taken.value.runtime_state == initial_state && taken.run_generation == 1u);
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_BROKER_COMPLETED, &taken);
    lib_test_assert(!emulator_session_enqueue_presentation_event(LIB_NULL, &input));
    lib_test_assert(!emulator_session_enqueue_presentation_event(session, LIB_NULL));
    input.kind = (emulator_session_presentation_event_kind)99;
    lib_test_assert(!emulator_session_enqueue_presentation_event(session, &input) && session->queue.count == 0u);
    input.kind = EMULATOR_SESSION_PRESENTATION_EVENT_KVM_INPUT;
    input.value.kvm.type = KVM_TYPES_EVENT_KEY;
    input.value.kvm.data.key.pressed = LIB_TRUE;
    input.value.kvm.data.key.scalar = 'X';
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    input.value.kvm.data.key.scalar = 'Y';
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_KVM_INPUT, &taken);
    lib_test_assert(taken.run_generation == 1u && taken.value.kvm.data.key.scalar == 'X');
    input = (emulator_session_presentation_event){ .kind = EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE,
        .monitor_line_rejected = LIB_TRUE };
    lib_memory_copy(input.value.line.text, "abc", 4u);
    input.value.line.length = 3u;
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    input.value.line.text[0] = 'z';
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_MONITOR_LINE, &taken);
    lib_test_assert(taken.monitor_line_rejected &&
        taken.value.line.length == 3u && lib_text_compare(taken.value.line.text, "abc") == 0);
    for (lib_u32 component = 0u; component < 2u; ++component) {
        input = (emulator_session_presentation_event){ .kind = EMULATOR_SESSION_PRESENTATION_EVENT_COMPONENT_COMPLETED,
            .run_generation = 7u };
        input.value.component.component = component == 0u ?
            EMULATOR_SESSION_PRESENTATION_COMPONENT_WINDOW : EMULATOR_SESSION_PRESENTATION_COMPONENT_VM_CONSOLE;
        input.value.component.exists = LIB_TRUE;
        lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
        emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_COMPONENT_COMPLETED, &taken);
        lib_test_assert(taken.run_generation == 0u && taken.value.component.exists &&
            taken.value.component.component == input.value.component.component);
    }
    input = (emulator_session_presentation_event){ .kind = EMULATOR_SESSION_PRESENTATION_EVENT_BROKER_COMPLETED, .run_generation = 8u };
    input.value.broker_vm_console_current = LIB_TRUE;
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_BROKER_COMPLETED, &taken);
    lib_test_assert(taken.run_generation == 0u && taken.value.broker_vm_console_current);
    input = (emulator_session_presentation_event){ .kind = EMULATOR_SESSION_PRESENTATION_EVENT_KVM_DELIVERY_FAILED, .run_generation = 9u };
    input.value.delivery_failure.source_identity = 12u;
    input.value.delivery_failure.status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED, &taken);
    lib_test_assert(taken.run_generation == 9u && taken.value.delivery_failure.source_identity == 12u &&
        taken.value.delivery_failure.status == LIB_STATUS_IO_ERROR);
    input = (emulator_session_presentation_event){ .kind = EMULATOR_SESSION_PRESENTATION_EVENT_CONSOLE_FAILED };
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_CONSOLE_FAILED, &taken);
    lib_test_assert(!emulator_session_enqueue_runtime_completed(LIB_NULL, EMULATOR_SESSION_MACHINE_PAUSED, 1u));
    lib_test_assert(!emulator_session_enqueue_frame_completed(LIB_NULL, 1u));
    lib_test_assert(emulator_session_enqueue_runtime_completed(session, EMULATOR_SESSION_MACHINE_PAUSED, 10u));
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED, &taken);
    lib_test_assert(taken.run_generation == 10u && taken.value.runtime_state == EMULATOR_SESSION_MACHINE_PAUSED);
    lib_test_assert(emulator_session_enqueue_frame_completed(session, 11u));
    emulator_session_test_expect_event(session, EMULATOR_SESSION_EVENT_FRAME_COMPLETED, &taken);
    lib_test_assert(taken.run_generation == 11u);
}

static void emulator_session_test_public_session_contract(void)
{
    emulator_session_options options = {
        .initial_state = EMULATOR_SESSION_MACHINE_STOPPED,
        .console_control = LIB_TRUE,
        .machine = (emulator_machine *)&options,
        .command = { .open = emulator_session_test_opened, .reject_line = emulator_session_test_rejected, .submit_line = emulator_session_test_submitted, .note_runtime = emulator_session_test_runtime }
    };
    emulator_session *session = LIB_NULL;
    emulator_session_test_check_required_callbacks(&options);
    const kvm_base_hotkey_registration binding = { .key = 'P', .identifier = "product" };
    kvm_base_hotkey_registry *console = &options.presentation.kvm.console.hotkeys;
    kvm_base_hotkey_registry *window = &options.presentation.kvm.window.component.hotkeys;
    console->count = KVM_BASE_HOTKEY_CAPACITY + 1u;
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_INVALID_ARGUMENT);
    *console = (kvm_base_hotkey_registry){ .entries = { binding }, .count = 1u };
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_INVALID_ARGUMENT);
    *window = *console;
    *console = (kvm_base_hotkey_registry){ .entries = {
        { .key = 'I', .identifier = KVM_TYPES_TOGGLE_INTERFACE },
        { .key = 'F', .identifier = KVM_TYPES_TOGGLE_FULLSCREEN },
        { .key = 'M', .identifier = KVM_TYPES_RELEASE_MOUSE } }, .count = 3u };
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_INVALID_ARGUMENT);
    *window = *console;
    emulator_session_test_fail_session_allocation = LIB_TRUE;
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_NO_MEMORY);
    emulator_session_test_fail_session_allocation = LIB_FALSE;
    emulator_session_test_fail_session_queue = LIB_TRUE;
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_NO_MEMORY);
    emulator_session_test_fail_session_queue = LIB_FALSE;
    emulator_session_test_fail_initial_event = LIB_TRUE;
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_INTERNAL_ERROR);
    lib_test_assert(!emulator_session_test_presentation_creates);
    emulator_session_test_fail_initial_event = LIB_FALSE;
    emulator_session_test_presentation_create_status = LIB_STATUS_IO_ERROR;
    emulator_session_test_expect_create_failure(&options, LIB_STATUS_IO_ERROR);
    lib_test_assert(!emulator_session_test_presentation_destroys);
    emulator_session_test_presentation_create_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_session_allocations == emulator_session_test_session_releases + 1u && session->machine == options.machine &&
        session->presentation == (emulator_session_presentation *)session);
    lib_test_assert(session->state.selection == kvm_session_get_selection(emulator_session_presentation_kvm(session->presentation)));
    const kvm_types_input_event hotkey = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = "product" };
    emulator_session_command_result input_result = {0};
    lib_test_assert(emulator_session_handle_kvm_input(session, &hotkey, &input_result));
    lib_test_assert(!emulator_session_run(LIB_NULL));

    emulator_session_test_check_session_events(session, options.initial_state);
    emulator_session_test_active = session;
    emulator_session_presentation_event input = { .kind = EMULATOR_SESSION_PRESENTATION_EVENT_MONITOR_LINE };
    input.value.line.length = sizeof(input.value.line.text);
    lib_test_assert(emulator_session_enqueue_presentation_event(session, &input));
    lib_test_assert(!emulator_session_run(session) && emulator_session_test_waits == 1u);
    emulator_session_test_waits = 0u;
    emulator_session_test_exit_on_request = LIB_TRUE;
    emulator_session_test_opened_request = EMULATOR_SESSION_REQUEST_NONE;
    lib_test_assert(emulator_session_run(session) && emulator_session_test_commands == 0u && emulator_session_test_waits == 1u);
    /* Session alone dispatches every accepted product request. A request stays
     * in flight until a terminal runtime completion; a second request is not
     * sent merely because its provider parses another line. */
    for (lib_u32 request = EMULATOR_SESSION_REQUEST_START;
            request <= EMULATOR_SESSION_REQUEST_RESET; ++request) {
        lib_u32 before_calls[EMULATOR_SESSION_REQUEST_RESET + 1u];
        lib_memory_copy(before_calls, emulator_session_test_lifecycle_calls, sizeof(before_calls));
        emulator_session_command_result request_result = {
            .request = (emulator_session_request)request};
        lib_test_assert(emulator_session_apply_result(session, &request_result));
        lib_test_assert(session->pending_request == (emulator_session_request)request);
        lib_test_assert(emulator_session_apply_result(session, &request_result));
        session->pending_request = EMULATOR_SESSION_REQUEST_NONE;
        for (lib_u32 kind = EMULATOR_SESSION_REQUEST_START;
                kind <= EMULATOR_SESSION_REQUEST_RESET; ++kind)
            lib_test_assert(emulator_session_test_lifecycle_calls[kind] == before_calls[kind] +
                (kind == request ? 1u : 0u));
    }
    lib_test_assert(emulator_session_destroy(session) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_test_presentation_destroys == 1u);
    window->entries[0] = binding;
    options.command.handle_hotkey = emulator_session_test_product_hotkey;
    lib_test_assert(emulator_session_create(&options, &session) == LIB_STATUS_OK);
    lib_test_assert(!emulator_session_handle_kvm_input(session, &hotkey, &input_result));
    emulator_session_test_presentation_destroy_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_session_destroy(session) == LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_session_test_presentation_destroys == 2u && emulator_session_test_presentation_creates == 3u);
    lib_test_assert(emulator_session_destroy(LIB_NULL) == LIB_STATUS_OK && emulator_session_test_session_releases == emulator_session_test_session_allocations);
    emulator_session_test_requests = emulator_session_test_prompts = emulator_session_test_notices = emulator_session_test_cancellations = emulator_session_test_commands = emulator_session_test_waits = 0u;
    emulator_session_test_exit_on_request = LIB_FALSE;
    emulator_session_test_active = LIB_NULL;
}

static emulator_session_request emulator_session_test_close_request(void *context)
{
    lib_u32 *calls = context;
    return ++*calls == 1u ? EMULATOR_SESSION_REQUEST_NONE : EMULATOR_SESSION_REQUEST_PAUSE;
}

static void emulator_session_test_check_window_close(emulator_session *session)
{
    emulator_session_command_result input_result = {0};
    const kvm_types_input_event close = { .type = KVM_TYPES_EVENT_WINDOW_CLOSE };
    lib_u32 calls = 0;
    const lib_u32 pauses = emulator_session_test_lifecycle_calls[EMULATOR_SESSION_REQUEST_PAUSE];
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(!session->state.window_suppressed);
    session->command.context = &calls;
    session->command.handle_window_close = emulator_session_test_close_request;
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(session->state.window_suppressed && !calls);
    emulator_session_state_note_runtime(&session->state, EMULATOR_SESSION_MACHINE_RUNNING);
    session->command.handle_window_close = LIB_NULL;
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(!session->state.window_suppressed && !session->pending_request);
    session->command.handle_window_close = emulator_session_test_close_request;
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(calls == 1 && !session->state.window_suppressed && !session->pending_request);
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(session->state.window_suppressed && session->pending_request == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(calls == 2 && emulator_session_test_lifecycle_calls[EMULATOR_SESSION_REQUEST_PAUSE] == pauses + 1u);
    session->command.context = LIB_NULL;
    session->command.handle_window_close = LIB_NULL;
    emulator_session_command_result result = {0};
    emulator_session_complete_runtime(session, EMULATOR_SESSION_MACHINE_PAUSED, &result);
    session->command.context = &calls;
    session->command.handle_window_close = emulator_session_test_close_request;
    session->state.window_suppressed = LIB_FALSE;
    lib_test_assert(emulator_session_handle_kvm_input(session, &close, &input_result));
    lib_test_assert(session->state.window_suppressed && calls == 2 && !session->pending_request);
    session->command.context = LIB_NULL;
    session->command.handle_window_close = LIB_NULL;
    emulator_session_state_note_runtime(&session->state, EMULATOR_SESSION_MACHINE_RUNNING);
    lib_test_assert(!session->state.window_suppressed && !session->pending_request);
}

int main(void)
{
    emulator_session_test_input_status = LIB_STATUS_OK;
    lib_test_assert(emulator_session_deliver_machine_input(LIB_NULL, LIB_NULL));
    emulator_session_test_input_status = LIB_STATUS_INVALID_STATE;
    lib_test_assert(emulator_session_deliver_machine_input(LIB_NULL, LIB_NULL));
    emulator_session_test_input_status = LIB_STATUS_LIMIT_EXCEEDED;
    lib_test_assert(!emulator_session_deliver_machine_input(LIB_NULL, LIB_NULL));
    emulator_session_test_input_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(!emulator_session_deliver_machine_input(LIB_NULL, LIB_NULL));
    emulator_session_request toggle_request;

    lib_test_assert(emulator_session_request_pause_toggle(
        EMULATOR_SESSION_MACHINE_RUNNING, &toggle_request) &&
        toggle_request == EMULATOR_SESSION_REQUEST_PAUSE);
    lib_test_assert(emulator_session_request_pause_toggle(
        EMULATOR_SESSION_MACHINE_PAUSED, &toggle_request) &&
        toggle_request == EMULATOR_SESSION_REQUEST_RESUME);
    lib_test_assert(!emulator_session_request_pause_toggle(
        EMULATOR_SESSION_MACHINE_STOPPED, &toggle_request) &&
        toggle_request == EMULATOR_SESSION_REQUEST_NONE);
    emulator_session_test_public_session_contract();
    emulator_session_machine_state exits[] = {
        EMULATOR_SESSION_MACHINE_STOPPED, EMULATOR_SESSION_MACHINE_PAUSED
    };
    for (lib_size i = 0; i < sizeof(exits) / sizeof(exits[0]); ++i) {
        static emulator_session initial;
        initial = (emulator_session){0};
        emulator_session_test_active = &initial;
        initial.command.context = &exits[i];
        initial.machine = (emulator_machine *)&initial;
        initial.presentation = (emulator_session_presentation *)&initial;
        initial.command.note_runtime = emulator_session_test_runtime;
        initial.command.open = emulator_session_test_opened;
        initial.command.reject_line = emulator_session_test_rejected;
        initial.command.submit_line = emulator_session_test_submitted;
        lib_test_assert(emulator_session_queue_initialize(&initial.queue));
        emulator_session_state_initialize(&initial.state, &(kvm_types_session_selection){ KVM_TYPES_SESSION_CONSOLE }, 1);
        emulator_session_test_runtime_notices = 0u;
        emulator_session_command_result result = {0};
        emulator_session_complete_runtime(&initial, EMULATOR_SESSION_MACHINE_STOPPED, &result);
        lib_test_assert(initial.state.monitor_actual == EMULATOR_SESSION_MACHINE_STOPPED &&
            emulator_session_test_runtime_notices == 0u);
        emulator_session_state_note_runtime(&initial.state, EMULATOR_SESSION_MACHINE_RUNNING);
        emulator_session_test_opened_request = EMULATOR_SESSION_REQUEST_NONE;
        emulator_session_test_waits = 0u;
        lib_test_assert(emulator_session_enqueue_runtime_completed(&initial,
            EMULATOR_SESSION_MACHINE_STOPPED, 2u));
        lib_test_assert(emulator_session_enqueue_runtime_completed(&initial, exits[i], 1u));
        lib_test_assert(emulator_session_run(&initial) && emulator_session_test_runtime_notices == 1u && emulator_session_test_waits == 2u);
        lib_test_assert(initial.state.monitor_actual == exits[i] && emulator_session_test_commands == 0u);
        initial.command.open = emulator_session_test_exit_at_open;
        emulator_session_test_waits = 0u;
        lib_test_assert(emulator_session_run(&initial) && !emulator_session_test_waits);
        initial.command.open = emulator_session_test_opened;
        initial.command.handle_hotkey = emulator_session_test_product_hotkey;
        emulator_session_state_note_runtime(&initial.state, EMULATOR_SESSION_MACHINE_RUNNING);
        kvm_types_input_event quit = { .type = KVM_TYPES_EVENT_HOTKEY, .data.hotkey.identifier = "product" };
        lib_test_assert(emulator_session_queue_push_kvm_for_run(&initial.queue, &quit, 1u));
        lib_test_assert(emulator_session_enqueue_runtime_completed(&initial, exits[i], 1u));
        lib_test_assert(emulator_session_run(&initial) && emulator_session_test_waits == 1u && !emulator_session_test_commands);
        emulator_session_queue_dispose(&initial.queue);
    }
    emulator_session_test_requests = emulator_session_test_prompts = emulator_session_test_notices = emulator_session_test_cancellations = emulator_session_test_commands = emulator_session_test_writes = emulator_session_test_waits = 0u;
    emulator_session_test_output_used = 0u;
    static emulator_session s;
    emulator_session_event event = {0};
    emulator_session_command_result notice = {0};
    emulator_session_test_active = &s;
    emulator_session_test_runtime_notices = 0u;
    s.machine = (emulator_machine *)&s; s.presentation = (emulator_session_presentation *)&s;
    s.command.note_runtime = emulator_session_test_runtime;
    s.command.open = emulator_session_test_opened; s.command.reject_line = emulator_session_test_rejected;
    s.command.submit_line = emulator_session_test_submitted;
    lib_test_assert(emulator_session_queue_initialize(&s.queue));
    emulator_session_state_initialize(&s.state, &(kvm_types_session_selection){ KVM_TYPES_SESSION_WINDOW }, 1);
    emulator_session_state_note_runtime(&s.state, EMULATOR_SESSION_MACHINE_RUNNING);
    emulator_session_state_note_window(&s.state, 1);
    s.prompt_due = LIB_TRUE;
    lib_memory_copy(s.pending_prompt, "> ", 3u);
    lib_test_assert(emulator_session_arm_if_ready(&s) && emulator_session_test_requests == 1 && emulator_session_test_prompts == 1);
    for (lib_i32 i = 0; i < 10; ++i) lib_test_assert(emulator_session_arm_if_ready(&s));
    lib_test_assert(emulator_session_test_requests == 1 && emulator_session_test_prompts == 1);

    /* A visible result cancels the one reader, then Session (not Product)
     * owns re-arming exactly one successor. */
    lib_memory_copy(notice.text, "notice", 7);
    notice.arm_prompt = LIB_TRUE;
    lib_memory_copy(notice.prompt, "> ", 3u);
    emulator_session_test_collect = LIB_TRUE;
    lib_test_assert(emulator_session_apply_result(&s, &notice));
    lib_test_assert(emulator_session_test_cancellations == 1 && emulator_session_test_notices == 1 && !s.pending_line);
    lib_test_assert(emulator_session_arm_if_ready(&s) && emulator_session_test_requests == 2 && emulator_session_test_prompts == 2);
    lib_test_assert(lib_text_find_substring(emulator_session_test_output, "notice\r\n> ") != LIB_NULL);
    emulator_session_test_collect = LIB_FALSE;

    /* A completed reader still owns its queued line. Cancellation failure
     * must leave both the pending reader and delayed output intact. */
    lib_memory_copy(s.pending_monitor_text, "pending", 8u);
    emulator_session_test_fail_cancel = LIB_TRUE;
    lib_test_assert(!emulator_session_arm_if_ready(&s) && s.pending_line && s.pending_monitor_text[0]);
    emulator_session_test_fail_cancel = LIB_FALSE;
    emulator_session_test_completed = LIB_TRUE;
    lib_test_assert(emulator_session_arm_if_ready(&s) && s.pending_line && !s.pending_monitor_text[0]);
    lib_test_assert(emulator_session_test_cancellations == 3u && emulator_session_test_requests == 2u);
    emulator_session_test_completed = LIB_FALSE;

    /* Raw Console receives no monitor text. Session keeps the copied text and
     * releases it only after the broker confirms Monitor ownership again. */
    s.state.current_console_actual = EMULATOR_SESSION_CONSOLE_VM;
    lib_test_assert(emulator_session_apply_result(&s, &notice));
    lib_test_assert(emulator_session_test_notices == 1 && s.pending_monitor_text[0] != '\0');
    event.kind = EMULATOR_SESSION_EVENT_BROKER_COMPLETED;
    event.value.broker_vm_console_current = LIB_FALSE;
    lib_test_assert(emulator_session_process_completed(&s, &event));
    lib_test_assert(emulator_session_test_notices == 1 && s.pending_monitor_text[0] == '\0');

    /* A lifecycle request is dispatched once, remains owned by Session over
     * INIT, and clears only on its terminal runtime completion. */
    lib_u32 pause_calls = emulator_session_test_lifecycle_calls[EMULATOR_SESSION_REQUEST_PAUSE];
    notice = (emulator_session_command_result){.request = EMULATOR_SESSION_REQUEST_PAUSE};
    lib_test_assert(emulator_session_apply_result(&s, &notice));
    lib_test_assert(s.pending_request == EMULATOR_SESSION_REQUEST_PAUSE &&
        emulator_session_test_lifecycle_calls[EMULATOR_SESSION_REQUEST_PAUSE] == pause_calls + 1u);
    emulator_session_command_result result = {0};
    emulator_session_complete_runtime(&s, EMULATOR_SESSION_MACHINE_INIT, &result);
    lib_test_assert(s.pending_request == EMULATOR_SESSION_REQUEST_PAUSE);
    result = (emulator_session_command_result){
        .text = "old", .detail = "borrowed", .prompt = "-", .arm_prompt = LIB_TRUE,
        .request = EMULATOR_SESSION_REQUEST_STOP, .exit_requested = LIB_TRUE};
    emulator_session_clear_result(&result);
    lib_test_assert(!result.text[0]);
    lib_test_assert(result.detail == LIB_NULL);
    lib_test_assert(!result.prompt[0]);
    lib_test_assert(result.request == EMULATOR_SESSION_REQUEST_NONE);
    lib_test_assert(!result.exit_requested);
    lib_test_assert(!result.arm_prompt);
    emulator_session_complete_runtime(&s, EMULATOR_SESSION_MACHINE_PAUSED, &result);
    lib_test_assert(s.pending_request == EMULATOR_SESSION_REQUEST_NONE);
    emulator_session_test_check_window_close(&s);
    /* Failed synchronous completion must report the earlier KVM fault. */
    emulator_session_state_note_runtime(&s.state, EMULATOR_SESSION_MACHINE_STOPPED);
    lib_test_assert(!s.queue.count);
    s.queue.capacity = 0u;
    lib_test_assert(!emulator_session_queue_push_kvm_for_run(&s.queue, &(kvm_types_input_event){0}, 1u));
    emulator_session_test_collect = LIB_TRUE;
    lib_test_assert(!emulator_session_drive(&s));
    lib_test_assert(lib_text_find_substring(emulator_session_test_output, "KVM input delivery failed.") != LIB_NULL);
    emulator_session_queue_dispose(&s.queue);
    return 0;
}
